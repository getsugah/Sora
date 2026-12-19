#pragma once
#include "modulesettings.h"
#include <QFileInfo>
#include <QJsonArray>
#include <QRegularExpression>
#include <QUrl>

class Sharing : public ModuleSettings {
    Q_OBJECT
public:
    Sharing() : ModuleSettings("tsunagu") {}
    Q_INVOKABLE QString folder(const QUrl &url) const {
        if (!url.isLocalFile() || !url.host().isEmpty()) return {};
        const QFileInfo dir(url.toLocalFile());
        return dir.isDir() ? dir.canonicalFilePath() : QString();
    }
    static QStringList command(const QVariantMap &items, QString key, QString value) {
        const auto state = items.value(key).toMap();
        const bool available = state.value("available").toBool();
        if (value.contains('\n') || value.contains('\r') || value.contains(QChar::Null)) return {};
        if (key == "unshare" || key == "forget_network") {
            const auto group = items.value(key == "unshare" ? "my_shares" : "network_bookmarks").toMap();
            if (!group.value("available").toBool() || value.isEmpty() || value.startsWith('-')) return {};
            for (const auto &row : group.value("rows").toList()) {
                auto actions = row.toMap().value("more").toList();
                actions << row.toMap().value("action");
                for (const auto &a : actions)
                    if (a.toMap().value("item") == key && a.toMap().value("value") == value)
                        return {"run","tsunagu",key,value};
            }
            return {};
        }
        if (key == "open_network") {
            value = value.trimmed();
            if (value.startsWith("\\\\")) value = "smb:" + value.replace('\\','/');
            const QUrl url(value);
            if (!url.isValid() || url.host().isEmpty() || !url.password().isEmpty() ||
                !QStringList{"smb","sftp","dav","davs","ftp","nfs","ftps","ssh","afp"}.contains(url.scheme())) return {};
            return {"run","tsunagu",key,url.toString(QUrl::FullyEncoded)};
        }
        if (!available) return {};
        if (key == "scan") return {"run","tsunagu",key};
        if (key == "share_folder") {
            const QFileInfo dir(value);
            if (!dir.isDir() || value == "/" || value != dir.canonicalFilePath()) return {};
            return {"run","tsunagu",key,value};
        }
        if (key == "hostname" || key == "ssh_root") {
            if (key == "hostname" && !value.contains(QRegularExpression("^[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?$"))) return {};
            if (key == "ssh_root" && !QStringList{"yes","no","prohibit-password"}.contains(value)) return {};
            // musubictl convertit yes/no et les nombres sans guillemets.
            auto json = QJsonDocument(QJsonArray{value}).toJson(QJsonDocument::Compact);
            return {"set","tsunagu",key,QString::fromUtf8(json.mid(1,json.size()-2))};
        }
        static const QStringList toggles{"ssh","ssh_password","samba","usershares","nfs","avahi","wsdd"};
        if (!toggles.contains(key) || value != (state.value("value").toBool() ? "off" : "on")) return {};
        return {"set","tsunagu",key,value};
    }
    Q_INVOKABLE void apply(QString key, QString value) {
        if (running) return;
        const auto args = command(snapshot,key,value);
        if (args.isEmpty()) {
            feedback = key == "open_network" ? "Indiquez une adresse réseau sans mot de passe, par exemple smb://salon/Photos."
                : key == "hostname" ? "Utilisez 1 à 63 lettres sans accent, chiffres ou tirets, sans tiret au début ni à la fin."
                : "Choix invalide ou indisponible. Actualisez la page.";
            emit changed();
            return;
        }
        feedback = key == "scan" ? "Recherche des appareils annoncés sur le réseau local…" : "Opération en cours…";
        start(args,true);
    }
};
