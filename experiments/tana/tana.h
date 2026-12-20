#pragma once
// Pont QML de Tana : catalogue, fiche, installées, mises à jour, sources, opérations en file.
#include "catalog.h"
#include "debian.h"
#include <QObject>
#include <QPointer>
#include <QSettings>
#include <QVariantList>
#include <atomic>
#include <functional>
#include <memory>

class Tana : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool loading MEMBER loading NOTIFY catalogChanged)
    Q_PROPERTY(QString loadError MEMBER loadError NOTIFY catalogChanged)
    Q_PROPERTY(QVariantList featured READ featured NOTIFY catalogChanged)
    Q_PROPERTY(QVariantList recent READ recent NOTIFY catalogChanged)
    Q_PROPERTY(QVariantList categories READ categories CONSTANT)
    Q_PROPERTY(QVariantList origins READ origins NOTIFY catalogChanged)   // pages par source, mêmes champs que categories
    Q_PROPERTY(QVariantMap current MEMBER current NOTIFY currentChanged)
    Q_PROPERTY(QVariantList permissions MEMBER permissions NOTIFY currentChanged)
    Q_PROPERTY(bool permissionsLoading MEMBER permissionsLoading NOTIFY currentChanged)
    Q_PROPERTY(QVariantList installed MEMBER installedList NOTIFY installedChanged)
    Q_PROPERTY(QString installedSummary MEMBER installedSummary NOTIFY installedChanged)
    Q_PROPERTY(QVariantList updates MEMBER updateRows NOTIFY updatesChanged)
    Q_PROPERTY(int updateCount MEMBER updateCount NOTIFY updatesChanged)
    Q_PROPERTY(int securityCount MEMBER securityCount NOTIFY updatesChanged)
    Q_PROPERTY(QString updateSummary MEMBER updateSummary NOTIFY updatesChanged)
    Q_PROPERTY(bool checking MEMBER checking NOTIFY updatesChanged)
    Q_PROPERTY(bool restartNeeded MEMBER restartNeeded NOTIFY updatesChanged)
    Q_PROPERTY(QVariantList jobs READ jobList NOTIFY jobsChanged)
    Q_PROPERTY(QVariantMap sources MEMBER sourceState NOTIFY sourcesChanged)
    Q_PROPERTY(bool sourcesBusy MEMBER sourcesBusy NOTIFY sourcesChanged)
    Q_PROPERTY(QVariantMap debFile MEMBER debFile NOTIFY debFileChanged)
    Q_PROPERTY(bool flathub MEMBER flathubEnabled NOTIFY sourcesChanged)
    Q_PROPERTY(QVariantList allRepos MEMBER allRepos NOTIFY sourcesChanged)
public:
    explicit Tana(QObject *parent = nullptr);
    void start();                      // chargement du catalogue et de l'état
    void openDeb(const QString &path); // fichier .deb téléchargé

    QVariantList featured() const;
    QVariantList recent() const;
    QVariantList categories() const;
    QVariantList origins() const;
    QVariantList jobList() const;

    Q_INVOKABLE QVariantList category(const QString &key, const QString &filter) const;
    Q_INVOKABLE QVariantList search(const QString &text) const;
    Q_INVOKABLE void openApp(const QString &id);
    Q_INVOKABLE void install(const QString &id, const QString &origin);
    Q_INVOKABLE void remove(const QString &id, const QString &origin);
    Q_INVOKABLE bool launch(const QString &id);
    Q_INVOKABLE void cancel(int job);
    Q_INVOKABLE bool busy(const QString &appId) const;

    Q_INVOKABLE void checkUpdates(bool refresh = true);
    Q_INVOKABLE void updateAll();

    Q_INVOKABLE void setPermission(const QString &key, bool granted);

    Q_INVOKABLE void setFlathub(bool on);
    Q_INVOKABLE void setBackports(bool on);
    Q_INVOKABLE void setRepo(const QString &name, bool on);
    Q_INVOKABLE void installRepoSoftware(const QString &name);
    Q_INVOKABLE void addSource(const QString &line, const QString &url, const QString &fingerprint);
    Q_INVOKABLE void removeSource(const QString &file);
    Q_INVOKABLE bool validSource(const QString &line) const;
    Q_INVOKABLE void setSecurityAuto(bool on);
    Q_INVOKABLE void setSetting(const QString &key, bool on);
    Q_INVOKABLE void loadAllRepos();

    Q_INVOKABLE void installDeb();
    Q_INVOKABLE QString flathubAlternative() const;   // identifiant d'une application Flathub équivalente au .deb

    // Vérification quotidienne (tana --check) : mises à jour à signaler, Flathub en automatique.
    void backgroundCheck(std::function<void(int count, int security)> done);
Q_SIGNALS:
    void catalogChanged();
    void currentChanged();
    void installedChanged();
    void updatesChanged();
    void jobsChanged();
    void sourcesChanged();
    void debFileChanged();
    void notice(QString text, bool error);
    void ready();
private:
    struct Job {
        int id = 0;
        QString appId, title, detail;
        int percent = -1;
        bool running = false;
        std::shared_ptr<std::atomic_bool> cancel = std::make_shared<std::atomic_bool>(false);
        QPointer<Debian::Job> debian;
        std::function<void(Job &)> run;
    };
    int enqueue(const QString &appId, const QString &title, std::function<void(Job &)> run);
    void progress(int id, int percent, const QString &detail);
    void finish(int id, const QString &error, const QString &success = {});
    void next();
    void refreshState(std::function<void()> then = {});
    void rebuildInstalled();
    void reloadSources();
    void sourceChange(std::function<QString()> change, bool refreshApt);
    void loadPermissions();
    const Catalog::App *app(const QString &id) const;

    Catalog::Data data;
    Debian debian;
    QSettings settings{"Sora", "Tana"};
    bool loading = true, permissionsLoading = false, checking = false, restartNeeded = false, sourcesBusy = false;
    bool flathubEnabled = false;
    QString loadError, installedSummary, updateSummary;
    QVariantMap current, sourceState, debFile;
    QVariantList permissions, installedList, updateRows, allRepos;
    QHash<QString, QString> debianInstalled;
    QHash<QString, qint64> debianSizes;
    QStringList debianUpdateIds;
    int updateCount = 0, securityCount = 0, lastJob = 0;
    QList<Job> queue;
};
