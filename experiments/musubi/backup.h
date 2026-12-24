#pragma once
#include "modulesettings.h"
#include <QDir>
#include <QFileInfo>
#include <QUrl>

class Backup : public ModuleSettings {
    Q_OBJECT
    Q_PROPERTY(QString progress READ progress NOTIFY changed)
    QString status;
public:
    Backup() : ModuleSettings("kaeru") {
        connect(&process,&QProcess::readyReadStandardError,this,[this] {
            if (!writing) return;
            // Laisser le flux intact pour le traitement des erreurs dans ModuleSettings.
            process.setReadChannel(QProcess::StandardError);
            const auto partial = process.peek(process.bytesAvailable());
            process.setReadChannel(QProcess::StandardOutput);
            const auto end = partial.lastIndexOf('\n');
            if (end < 0) return;
            status = QString::fromUtf8(partial.left(end)).trimmed().section('\n',-1);
            emit changed();
        });
    }
    QString progress() const { return writing && running ? status : QString(); }
    Q_INVOKABLE QString localFolder(const QUrl &url) const {
        if (!url.isLocalFile() || !url.host().isEmpty()) return {};
        return QFileInfo(url.toLocalFile()).canonicalFilePath();
    }
    static bool validFolder(QString path,QString home) {
        const QFileInfo dir(path);
        if (!dir.isDir() || path != dir.canonicalFilePath() || path == "/" || home.isEmpty()) return false;
        // La copie ne doit pas se retrouver dans l’arborescence à sauvegarder.
        return path != home && !path.startsWith(home + '/');
    }
    static QStringList command(const QVariantMap &items,QString id,QString value) {
        const auto info = items.value(id).toMap();
        if (id == "choose_folder") {
            if (!items.contains("destination") || !validFolder(value,QDir::home().canonicalPath())) return {};
            return {"run","kaeru",id,value};
        }
        if (id == "open_folder") {
            const auto list = items.value("snapshots").toMap();
            if (!list.value("available").toBool() || !QDir::isAbsolutePath(value)) return {};
            for (const auto &row : list.value("rows").toList()) {
                const auto action = row.toMap().value("action").toMap();
                if (action.value("item") == id && action.value("value") == value)
                    return {"run","kaeru",id,value};
            }
            return {};
        }
        if (id == "restore_snapshot" || id == "delete_snapshot" || id == "forget_system") {
            const auto list = items.value(id == "forget_system" ? "previous_systems" : "system_snapshots").toMap();
            if (!list.value("available").toBool() || value.isEmpty()) return {};
            for (const auto &entry : list.value("rows").toList()) {
                const auto row = entry.toMap();
                auto actions = row.value("more").toList();
                actions.prepend(row.value("action"));
                for (const auto &a : actions) {
                    const auto action = a.toMap();
                    if (action.value("item") == id && action.value("value") == value)
                        return {"run","kaeru",id,value};
                }
            }
            return {};
        }
        if (!info.value("available").toBool()) return {};
        if (id == "keep_snapshot") return value.isEmpty() ? QStringList{"run","kaeru",id} : QStringList{};
        if (id == "create_snapshot") {
            value = value.simplified();
            if (value.size() > 80 || value.startsWith('-')) return {};
            return {"run","kaeru",id,value};
        }
        if ((id == "snapshot_timeline" || id == "snapshot_apt" || id == "home_timeline")
            && value == (info.value("value").toBool() ? "off" : "on"))
            return {"set","kaeru",id,value};
        if (id == "destination") {
            for (const auto &v : info.value("options").toList())
                if (value.startsWith("uuid:") && v.toMap().value("value") == value)
                    return {"set","kaeru",id,value};
            return {};
        }
        if (id == "backup_now" || id == "restore_all") {
            const auto dest = items.value("destination").toMap().value("value").toString();
            if (dest.isEmpty() || value != dest) return {};
            return {"run","kaeru",id};
        }
        if (id == "keep") {
            bool ok = false;
            const int n = value.toInt(&ok);
            if (!ok || n < 3 || n > 60) return {};
            return {"set","kaeru",id,QString::number(n)};
        }
        if ((id == "skip_cache" || id == "auto") && value == (info.value("value").toBool() ? "off" : "on"))
            return {"set","kaeru",id,value};
        return {};
    }
    Q_INVOKABLE void apply(QString id,QString value) {
        if (running) return;
        const auto args = command(snapshot,id,value);
        if (args.isEmpty()) {
            feedback = id == "choose_folder" ? "Choisissez un dossier existant hors de votre dossier personnel pour éviter une copie récursive."
                : "Choix indisponible. Actualisez les sauvegardes.";
            emit changed();
            return;
        }
        status.clear();
        feedback = id == "backup_now" ? "Sauvegarde en cours…" : id == "restore_all" ? "Restauration en cours…"
            : id == "restore_snapshot" || id == "keep_snapshot" ? "Préparation du système restauré…" : id == "create_snapshot" ? "Création de l’instantané…" : "Opération en cours…";
        start(args,true);
    }
};
