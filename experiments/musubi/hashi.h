#pragma once
#include <QFileInfo>
#include <QJsonDocument>
#include <QProcess>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>

class Hashi : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap items READ items NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QStringList pending READ pending NOTIFY changed)
    QProcess process;
    QTimer timeout;
    QVariantMap snapshot;
    QString feedback, operation;
    QStringList selection;
    bool reading = false;
    const QString program = "/usr/libexec/musubi/modules/musubi-module-hashi";

    void read() {
        reading = true;
        process.start(program,{"state","--json"});
        timeout.start(15000);
    }
public:
    explicit Hashi(QStringList files = {}) : selection(files) {
        timeout.setSingleShot(true);
        connect(&timeout,&QTimer::timeout,&process,&QProcess::kill);
        connect(&process,&QProcess::errorOccurred,this,[this](QProcess::ProcessError e){
            if (e != QProcess::FailedToStart) return;
            timeout.stop();
            reading = false;
            operation.clear();
            snapshot.clear();
            feedback = "Module Hashi introuvable.";
            emit changed();
        });
        connect(&process,&QProcess::finished,this,[this](int code,QProcess::ExitStatus exit){
            timeout.stop();
            const auto output = process.readAllStandardOutput().trimmed();
            const auto error = QString::fromUtf8(process.readAllStandardError()).trimmed();
            const auto result = QJsonDocument::fromJson(output.mid(output.lastIndexOf('\n')+1)).toVariant().toMap();
            const bool ok = code == 0 && exit == QProcess::NormalExit;
            if (reading) {
                reading = false;
                const auto data = result.value("items").toMap();
                if (!ok || result.value("module") != "hashi" || data.isEmpty()) {
                    snapshot.clear();
                    feedback = "Lecture de Hashi impossible. Actualisez la page.";
                } else if (snapshot == data && operation.isEmpty()) return;
                else snapshot = data;
                operation.clear();
            } else {
                feedback = result.value("message").toString();
                if (ok && result.value("ok").toBool()) {
                    if (operation == "send") selection.clear();
                    if (operation == "diagnostic") {
                        for (const auto &v : result.value("rows").toList()) {
                            const auto row = v.toMap();
                            feedback += "\n" + row.value("title").toString() + " " + row.value("value").toString() + " " + row.value("subtitle").toString();
                        }
                    }
                } else if (feedback.isEmpty()) feedback = error.isEmpty() ? "Opération interrompue." : error;
                read();
            }
            emit changed();
        });
    }
    QVariantMap items() const { return snapshot; }
    QString message() const { return feedback; }
    QStringList pending() const { return selection; }
    bool busy() const { return !operation.isEmpty(); }
    Q_INVOKABLE void refresh() { if (!reading && !busy()) read(); }
    Q_INVOKABLE void clearFiles() { if (!busy()) { selection.clear(); emit changed(); } }
    Q_INVOKABLE QStringList paths(const QList<QUrl> &urls) const {
        QStringList files;
        for (const auto &url : urls) {
            if (!url.isLocalFile() || !url.host().isEmpty()) return {};
            const QFileInfo f(url.toLocalFile());
            if (!f.exists() || !f.isReadable() || (!f.isFile() && !f.isDir())) return {};
            files << f.canonicalFilePath();
        }
        return files;
    }
    static QByteArray payload(const QVariantMap &items, QString key, QString target, QStringList files) {
        const auto active = items.value("active").toMap();
        const bool on = active.value("value").toBool();
        if (key == "active" && active.value("available").toBool() && target == (on ? "off" : "on"))
            return on ? "false" : "true";
        if (!on) return {};
        if ((key == "inbox" || key == "diagnostic") && items.value(key).toMap().value("available").toBool()) return "null";
        if (key == "set_inbox" || key == "share_add") {
            if (!items.value(key == "set_inbox" ? "inbox" : key).toMap().value("available").toBool()) return {};
            const QFileInfo folder(target);
            if (!folder.isDir() || target == "/" || target.endsWith('\n') || target != folder.canonicalFilePath()) return {};
            return target.toUtf8();
        }
        static const QMap<QString,QString> group{{"pair","nearby"},{"pair_accept","requests"},{"pair_refuse","requests"},
            {"send","trusted"},{"revoke","trusted"},{"share_remove","shares"},{"cancel","transfers"}};
        if (!group.contains(key) || target.isEmpty()) return {};
        const auto list = items.value(group.value(key)).toMap();
        if (!list.value("available").toBool()) return {};
        for (const auto &v : list.value("rows").toList()) {
            auto actions = v.toMap().value("more").toList();
            actions << v.toMap().value("action");
            for (const auto &a : actions) {
                const auto action = a.toMap();
                if (action.value("item") != key) continue;
                const auto value = action.value("value");
                if (key == "pair_accept" || key == "pair_refuse") {
                    if (value.toMap().value("session").toString() != target) continue;
                    return QJsonDocument::fromVariant(value).toJson(QJsonDocument::Compact);
                }
                if (value.toString() != target) continue;
                if (key != "send") return target.toUtf8();
                if (files.isEmpty()) return {};
                for (const auto &path : files) {
                    QFileInfo f(path);
                    if (!f.isReadable() || (!f.isDir() && !f.isFile()) || path == "/" || path != f.canonicalFilePath()) return {};
                }
                return QJsonDocument::fromVariant(QVariantMap{{"target",target},{"input",files}}).toJson(QJsonDocument::Compact);
            }
        }
        return {};
    }
    Q_INVOKABLE void apply(QString key,QString target,QStringList files) {
        if (busy()) return;
        if (reading) { feedback = "Actualisation en cours. Réessayez."; emit changed(); return; }
        const auto input = payload(snapshot,key,target,files);
        if (input.isEmpty()) { feedback = "Sélection indisponible. Vérifiez les fichiers et l’ordinateur choisi."; emit changed(); return; }
        operation = key;
        feedback = "Opération en cours…";
        QStringList args{key == "active" ? "set" : "run",key};
        if (input != "null") args << "-";
        args << "--json";
        process.start(program,args);
        if (input != "null") process.write(input);
        process.closeWriteChannel();
        timeout.start(60000);
        emit changed();
    }
signals:
    void changed();
};
