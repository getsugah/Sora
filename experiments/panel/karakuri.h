// Karakuri (絡繰) : dossiers automatisés, dans le shell (aucun démon). Objet /Karakuri du service
// org.sora.Probe, interface org.sora.Karakuri ; réglé depuis Hako (« Action automatique… »).
// Seuls les fichiers arrivés après la mise en place de la règle sont traités, un à la fois, une
// fois leur copie terminée (taille et date stables). Les originaux sont gardés par défaut.
#pragma once
#include "karakuricore.h"
#include <QFileSystemWatcher>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QProcess>
#include <QSet>
#include <QTimer>
#include <QVariantMap>
#include <functional>
#include <optional>

class KarakuriFolders : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.Karakuri")
public:
    // progress(champs Mado, vides pour retirer) : activité affichée dans l'îlot du haut.
    explicit KarakuriFolders(std::function<void(const QVariantMap &)> progress = {});
    ~KarakuriFolders() override;

public slots:
    // [{id, label, description, subfolder, output}]
    QString Actions() const;
    // [{folder, action, same, destination, keep, notify}]
    QString Rules() const;
    // Règle (JSON) ; erreur affichable, vide si enregistrée. Remplace la règle du même dossier.
    QString SetRule(const QString &json);
    void RemoveRule(const QString &folder);
    // Essais : file, en cours, faits.
    QString Describe() const;

private:
    struct Pending { qint64 size; qint64 modified; int stable; };
    struct Job { Karakuri::Rule rule; QString input; };
    void load();
    void store();
    void rewatch();
    void scan(const QString &folder, bool initial);
    void poll();
    void next();
    void finish(bool ok, const QString &result, const QString &error);
    void runVideo(Karakuri::Video mode);
    void runProcess(const QString &program, const QStringList &args, std::function<void(bool)> done);
    void notify(const Karakuri::Rule &rule, const QString &body);
    void showProgress(double fraction);
    QString temporary(const QString &dir, const QString &ext) const;
    std::function<void(const QVariantMap &)> progress;
    QList<Karakuri::Rule> rules;
    QFileSystemWatcher watcher;
    QHash<QString, QSet<QString>> seen;       // dossier → noms déjà vus (présents ou produits)
    QHash<QString, Pending> pending;          // chemin → mesures de stabilité
    QList<Job> queue;
    std::optional<Job> current;
    QString currentTemp;
    double duration = 0;
    QPointer<QProcess> process;
    QTimer stability;
    QStringList done, failed;                 // essais
    uint lastNotice = 0;
};
