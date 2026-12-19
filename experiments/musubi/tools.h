#pragma once
#include "modulesettings.h"
#include <QRegularExpression>

// Outils de Musubi : modules, historique, profils et versions, lus par musubictl.
// Une action n'est lancée que si le dernier relevé l'autorise.
class Tools : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList modules READ modules NOTIFY changed)
    Q_PROPERTY(QVariantList history READ history NOTIFY changed)
    Q_PROPERTY(QVariantList profiles READ profiles NOTIFY changed)
    Q_PROPERTY(QString version READ version NOTIFY changed)
    Q_PROPERTY(QStringList hidden READ hidden NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool loaded READ loaded NOTIFY changed)
public:
    Tools() {
        timeout.setSingleShot(true);
        connect(&timeout, &QTimer::timeout, &process, &QProcess::kill);
        connect(&process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
            if (e != QProcess::FailedToStart) return;
            timeout.stop();
            pending.clear();
            current.clear();
            feedback = "Commande musubictl indisponible.";
            emit changed();
        });
        connect(&process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
            timeout.stop();
            finish(!code && status == QProcess::NormalExit, process.readAllStandardOutput(),
                   QString::fromUtf8(process.readAllStandardError()).trimmed());
        });
    }
    ~Tools() override {
        // Ne pas interrompre une modification en cours à la fermeture.
        process.disconnect(this);
        if (process.state() != QProcess::NotRunning && writing()) process.waitForFinished(-1);
    }
    QVariantList modules() const { return moduleList; }
    QVariantList history() const { return entries; }
    QVariantList profiles() const { return profileList; }
    QString version() const { return versions; }
    QString message() const { return feedback; }
    bool busy() const { return !current.isEmpty(); }
    bool loaded() const { return ready; }
    // Modules masqués ou désinstallés : leurs pages quittent le menu et la recherche.
    QStringList hidden() const {
        QStringList out;
        for (const auto &m : moduleList)
            if (m.toMap().value("status") != "installed") out << identifier(m);
        return out;
    }

    // Mêmes conditions que HistoryEntry::undoable (musubi-core/src/journal.rs).
    Q_INVOKABLE static bool undoable(const QVariantMap &e) {
        const auto previous = e.value("previous");
        return e.value("ok").toBool() && !e.value("undone").toBool() && e.value("operation") != "run"
            && previous.isValid() && !previous.isNull() && previous != e.value("value");
    }
    static QStringList undoCommand(const QVariantList &history, const QString &id) {
        for (const auto &e : history)
            if (!id.isEmpty() && e.toMap().value("id") == id && undoable(e.toMap())) return {"undo", id};
        return {};
    }
    static QStringList moduleCommand(const QVariantList &modules, const QString &op, const QString &id) {
        for (const auto &v : modules) {
            if (identifier(v) != id) continue;
            const auto m = v.toMap();
            const auto status = m.value("status").toString();
            if ((op == "install" && status == "available") || (op == "enable" && status == "disabled")
                || (op == "disable" && status == "installed")
                || (op == "remove" && status == "installed" && m.value("reinstallable").toBool()))
                return {"module", op, id};
        }
        return {};
    }
    static QStringList profileCommand(const QVariantList &profiles, const QString &id) {
        for (const auto &p : profiles)
            if (!id.isEmpty() && p.toMap().value("id") == id) return {"profile", id, "-y"};
        return {};
    }
    // « musubictl profiles » n'a pas de sortie JSON : nom sans retrait, résumé, puis réglages.
    static QVariantList parseProfiles(const QString &text) {
        static const QRegularExpression head("^(\\S+)\\s+(.+)$"), setting("^\\s+• (\\S+?)\\.(\\S+) = (.*?)  (.*)$");
        QVariantList out;
        QVariantMap profile;
        QVariantList settings;
        auto flush = [&] {
            if (profile.isEmpty()) return;
            profile["settings"] = settings;
            out << profile;
            settings.clear();
        };
        for (const auto &line : text.split('\n', Qt::SkipEmptyParts)) {
            if (!line.startsWith(' ')) {
                flush();
                const auto m = head.match(line);
                profile = m.hasMatch() ? QVariantMap{{"id", m.captured(1)}, {"name", m.captured(2).trimmed()}} : QVariantMap{};
            } else if (profile.isEmpty()) {
                continue;
            } else if (const auto m = setting.match(line); m.hasMatch()) {
                settings << QVariantMap{{"module", m.captured(1)}, {"item", m.captured(2)},
                                        {"value", m.captured(3)}, {"why", m.captured(4).trimmed()}};
            } else if (!line.contains("•")) {
                profile["summary"] = line.trimmed();
            }
        }
        flush();
        return out;
    }

    Q_INVOKABLE void refresh() {
        if (busy()) return;
        feedback.clear();
        read();
    }
    Q_INVOKABLE void undo(const QString &id) { act(undoCommand(entries, id), "Annulation en cours…"); }
    Q_INVOKABLE void applyProfile(const QString &id) { act(profileCommand(profileList, id), "Application du profil…"); }
    Q_INVOKABLE void module(const QString &op, const QString &id) { act(moduleCommand(moduleList, op, id), "Opération en cours…"); }
signals:
    void changed();
private:
    static QString identifier(const QVariant &module) { return module.toMap().value("manifest").toMap().value("id").toString(); }
    bool writing() const { return !current.isEmpty() && !reads().contains(current); }
    static QList<QStringList> reads() {
        return {{"modules", "--json"}, {"history", "100", "--json"}, {"profiles"}, {"version"}};
    }
    void read() { pending = reads(); next(); }
    void next() {
        if (pending.isEmpty()) { current.clear(); ready = true; emit changed(); return; }
        current = pending.takeFirst();
        if (!writing()) timeout.start(20000);
        process.start("/usr/bin/musubictl", current);
        emit changed();
    }
    void act(const QStringList &args, const QString &progress) {
        if (busy()) return;
        if (args.isEmpty()) { feedback = "Action indisponible. Actualisez la page."; emit changed(); return; }
        feedback = progress;
        pending = {args};
        next();
    }
    void finish(bool ok, const QByteArray &output, const QString &error) {
        const auto text = QString::fromUtf8(output).trimmed();
        if (writing()) {
            feedback = outcomeText(text.isEmpty() ? error : text);
            if (current.first() == "profile" && !ok) feedback += "\nCertains réglages n’ont pas été appliqués.";
            if (feedback.isEmpty()) feedback = ok ? "Opération terminée." : "Opération impossible.";
            read();
            return;
        }
        const auto what = current.first();
        if (!ok) feedback = error.isEmpty() ? "Lecture impossible." : error;
        if (what == "modules") moduleList = ok ? QJsonDocument::fromJson(output).toVariant().toList() : QVariantList{};
        else if (what == "history") entries = ok ? QJsonDocument::fromJson(output).toVariant().toList() : QVariantList{};
        else if (what == "profiles") profileList = ok ? parseProfiles(QString::fromUtf8(output)) : QVariantList{};
        else versions = ok ? text : QString();
        next();
    }
    QProcess process;
    QTimer timeout;
    QList<QStringList> pending;
    QStringList current;
    QVariantList moduleList, entries, profileList;
    QString versions, feedback;
    bool ready = false;
};
