#pragma once
#include <QJsonDocument>
#include <QProcess>
#include <QTimer>
#include <QVariantMap>

// Compte rendu de musubictl sans ses marques ni ses conseils destinés au terminal.
inline QString outcomeText(QString text) {
    text = text.trimmed();
    if (text.contains("Autorisation refusée")) return "Autorisation refusée ou annulée.";
    if (text.startsWith("✔") || text.startsWith("✖")) text = text.mid(1).trimmed();
    return text.replace("\n✔ ", "\n").replace("\n✖ ", "\nÉchec : ");
}

class ModuleSettings : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap items READ items NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
protected:
    const QString module;
    QVariantMap snapshot;
    QVariantList sections;
    QString feedback;
    QProcess process;
    QTimer timeout;
    bool running = false, writing = false;

    void start(const QStringList &args, bool change) {
        running = true;
        writing = change;
        process.start("/usr/bin/musubictl", args);
        if (!change) timeout.start(45000);
        emit changed();
    }
public:
    explicit ModuleSettings(QString name) : module(name) {
        timeout.setSingleShot(true);
        connect(&timeout, &QTimer::timeout, &process, &QProcess::kill);
        connect(&process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
            if (e != QProcess::FailedToStart) return;
            timeout.stop();
            running = false;
            snapshot.clear();
            feedback = "Commande musubictl indisponible.";
            emit changed();
        });
        connect(&process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
            timeout.stop();
            const auto output = process.readAllStandardOutput();
            const auto error = QString::fromUtf8(process.readAllStandardError()).trimmed();
            const bool ok = !code && status == QProcess::NormalExit;
            if (writing) {
                feedback = QString::fromUtf8(output).trimmed();
                if (!ok && !error.isEmpty()) feedback = error;
                feedback = outcomeText(feedback);
                if (feedback.isEmpty()) feedback = ok ? "Opération terminée." : "Opération impossible.";
                start({"show", module, "--json"}, false);
                return;
            }
            const auto report = QJsonDocument::fromJson(output).toVariant().toMap();
            const auto state = report.value("state").toMap();
            snapshot = ok && state.value("module") == module ? state.value("items").toMap() : QVariantMap{};
            sections = snapshot.isEmpty() ? QVariantList{} : report.value("schema").toMap().value("sections").toList();
            if (snapshot.isEmpty()) feedback = error.isEmpty() ? "Lecture du module impossible." : error;
            running = false;
            emit changed();
        });
    }
    QVariantMap items() const { return snapshot; }
    QString message() const { return feedback; }
    bool busy() const { return running; }
    Q_INVOKABLE void refresh() {
        if (running) return;
        feedback.clear();
        start({"show", module, "--json"}, false);
    }
signals:
    void changed();
};
