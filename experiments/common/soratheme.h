#pragma once
// Thème partagé de Sora : ~/.config/sora/theme.conf, [Theme] dark=true|false.
// Source unique lue par le shell, Hako, Kotoba, la décoration et Musubi.
// SoraTheme surveille le fichier (et son dossier, car QSettings le remplace
// à chaque écriture) et signale chaque changement.
#include <QDir>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QObject>
#include <QSettings>
#include <QStandardPaths>

class SoraTheme : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool dark READ dark WRITE setDark NOTIFY darkChanged)
public:
    explicit SoraTheme(QObject *parent = nullptr) : QObject(parent), m_dark(read()) {
        QDir().mkpath(folder());
        watcher.addPath(folder());
        if (QFileInfo::exists(path())) watcher.addPath(path());
        auto reload = [this] {
            if (QFileInfo::exists(path()) && !watcher.files().contains(path())) watcher.addPath(path());
            const bool now = read();
            if (now == m_dark) return;
            m_dark = now;
            emit darkChanged();
        };
        connect(&watcher, &QFileSystemWatcher::directoryChanged, this, reload);
        connect(&watcher, &QFileSystemWatcher::fileChanged, this, reload);
    }
    static QString folder() {
        return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/sora";
    }
    static QString path() { return folder() + "/theme.conf"; }
    static bool read() {
        return QSettings(path(), QSettings::IniFormat).value("Theme/dark", true).toBool();
    }
    bool dark() const { return m_dark; }
    void setDark(bool dark) {
        if (dark == m_dark && QFileInfo::exists(path())) return;
        QDir().mkpath(folder());
        QSettings settings(path(), QSettings::IniFormat);
        settings.setValue("Theme/dark", dark);
        settings.sync();
        if (dark != m_dark) { m_dark = dark; emit darkChanged(); }
    }
signals:
    void darkChanged();
private:
    QFileSystemWatcher watcher;
    bool m_dark;
};
