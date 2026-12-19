#pragma once
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>
#include <algorithm>

class GameShift : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList paths READ paths NOTIFY changed)
    Q_PROPERTY(QString selected READ selected NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(bool ready READ ready NOTIFY changed)
    QSettings settings{"Sora","Musubi"};
    QStringList candidates;
    QString current, notice;
public:
    static QStringList discover(const QString &home, const QStringList &bins, const QString &downloads) {
        QStringList result;
        for (const auto &name : {"gameshift","gameshift-gui"}) {
            const auto file = QStandardPaths::findExecutable(name,bins);
            if (!file.isEmpty()) result << file;
        }
        QFileInfoList images;
        for (const auto &folder : {"Applications","AppImages","Apps",".local/bin","bin","Téléchargements","Downloads"})
            images << QDir(home + "/" + folder).entryInfoList({"GameShift*.AppImage"},QDir::Files);
        if (!downloads.isEmpty() && downloads != home)
            images << QDir(downloads).entryInfoList({"GameShift*.AppImage"},QDir::Files);
        std::stable_sort(images.begin(),images.end(),[](const auto &a,const auto &b){
            if (a.isExecutable() != b.isExecutable()) return a.isExecutable();
            return a.lastModified() > b.lastModified();
        });
        for (const auto &file : images) result << file.absoluteFilePath();
        result.removeDuplicates();
        return result;
    }
    QStringList paths() const { return candidates; }
    QString selected() const { return current; }
    QString message() const { return notice; }
    bool ready() const {
        const QFileInfo f(current);
        return f.isFile() && f.isExecutable();
    }
    Q_INVOKABLE void refresh() {
        notice.clear();
        candidates = discover(QDir::homePath(),{},QStandardPaths::writableLocation(QStandardPaths::DownloadLocation));
        const auto preferred = settings.value("GameShift/path").toString();
        if (!preferred.isEmpty() && QFileInfo(preferred).isFile() && !candidates.contains(preferred))
            candidates.prepend(preferred);
        current = candidates.contains(preferred) ? preferred : candidates.value(0);
        emit changed();
    }
    Q_INVOKABLE void select(int index) {
        if (index < 0 || index >= candidates.size()) return;
        settings.setValue("GameShift/path",candidates.at(index));
        refresh();
    }
    Q_INVOKABLE void choose(const QUrl &url) {
        const QFileInfo f(url.toLocalFile());
        if (!url.isLocalFile() || !url.host().isEmpty() || !f.isFile() || !QDir::match("GameShift*.AppImage",f.fileName())) {
            notice = "Choisissez une AppImage locale de GameShift.";
            emit changed();
            return;
        }
        settings.setValue("GameShift/path",f.absoluteFilePath());
        refresh();
    }
    Q_INVOKABLE void launch() {
        if (!ready()) notice = "Fichier absent ou non exécutable. Actualisez la liste.";
        else if (!QProcess::startDetached(current,QStringList{})) notice = "Impossible de lancer GameShift.";
        else notice = "Lancement de GameShift demandé.";
        emit changed();
    }
signals:
    void changed();
};
