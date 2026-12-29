// Karakuri (絡繰) : dossiers automatisés, dans le shell (aucun démon). Objet /Karakuri du service
// org.sora.Probe, interface org.sora.Karakuri ; réglé depuis Hako (« Action automatique… »).
// Seuls les fichiers arrivés après la mise en place de la règle sont traités, un à la fois, une
// fois leur copie terminée. Chaque traitement tourne dans des processus à part (outils externes ou
// sora-karakuri-task), limités en mémoire et sans réseau quand le système le permet. Les
// originaux sont gardés par défaut.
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
    // {categories: [{id, label}], actions: [{id, category, label, description, subfolder, output,
    //  defaults, available, reason}], hq: {available, reason}}
    QString Actions() const;
    // [{folder, action, same, destination, keep, notify, params, conditions, any}]
    QString Rules() const;
    // Règle (JSON) ; erreur affichable, vide si enregistrée. Remplace la règle du même dossier.
    QString SetRule(const QString &json);
    void RemoveRule(const QString &folder);
    // Traitement en cours : {folder, file, action, queue} (vide si rien).
    QString Status() const;
    // Arrête le traitement en cours et vide la file de son dossier.
    void Cancel();
    // Exemple de nom pour « Renommer » (règle JSON).
    QString Example(const QString &json) const;
    // Essais : file, en cours, faits.
    QString Describe() const;

private:
    struct Pending { qint64 size; qint64 modified; int stable; bool folder; };
    struct Job {
        Karakuri::Rule rule;
        QString input;
        bool folder = false;
        Karakuri::Facts facts;
        Karakuri::Streams streams;
    };
    // Étape : une commande, avec ses variantes essayées dans l'ordre (vidéo : copie, matériel,
    // logiciel). verdict(code, sortie, erreurs) : erreur affichable, « skip:message » pour finir
    // sans erreur, vide si réussie.
    struct Step {
        QString program;
        QList<QStringList> attempts;
        int timeout = 30 * 60;  // secondes
        bool isolate = true;    // sans réseau
        std::function<QString(int, const QByteArray &, const QByteArray &)> verdict;
    };
    void load();
    void store();
    void rewatch();
    void scan(const QString &folder, bool initial);
    void poll();
    void next();
    void probe();
    void start();
    void runStep();
    void finalize();
    void finish(bool ok, const QString &final, const QString &error, const QString &message = {});
    void launch(const Step &step, const QStringList &args);
    void notify(const Karakuri::Rule &rule, const QString &body);
    void showProgress(double fraction);
    void detect();
    QString hqReason() const;
    QString temporary(const QString &dir, const QString &ext) const;
    void cleanup();
    std::function<void(const QVariantMap &)> progress;
    QList<Karakuri::Rule> rules;
    QFileSystemWatcher watcher;
    QHash<QString, QSet<QString>> seen;       // dossier → noms déjà vus (présents ou produits)
    QHash<QString, Pending> pending;          // chemin → mesures de stabilité
    QList<Job> queue;
    std::optional<Job> current;
    QList<Step> steps;                        // étapes restantes du travail en cours
    int attempt = 0;
    QString work;                             // dossier de travail caché (dans le dossier du résultat)
    QString result;                           // produit à renommer à la fin
    QString skipMessage;
    double duration = 0;
    QPointer<QProcess> process;
    QTimer stability, watchdog;
    bool cancelled = false;
    quint64 serial = 0;                       // travail en cours (résultats tardifs ignorés)
    bool scopes = false, unshare = false;     // systemd-run --scope, unshare --net disponibles
    QString vulkan;                           // carte Vulkan ; vide : aucune (voir hqReason)
    bool vulkanKnown = false;
    QStringList done, failed, skipped;        // essais
    uint lastNotice = 0;
};
