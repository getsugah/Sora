#pragma once
#include <QObject>
#include "../common/hakopreferences.h"
#include <QDir>
#include <QVariant>
#include <QFileSystemWatcher>
#include <QSet>

class Volumes;

class HakoFavorites : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList paths READ paths NOTIFY changed)
public:
    QStringList paths() const;
    Q_INVOKABLE bool toggle(const QString &path);
signals:
    void changed();
};

class Hako : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject *favorites READ favorites CONSTANT)
    Q_PROPERTY(QString home READ home CONSTANT)
    Q_PROPERTY(QString path MEMBER path NOTIFY changed)
    Q_PROPERTY(QString message MEMBER message NOTIFY changed)
    Q_PROPERTY(QString space MEMBER space NOTIFY changed)
    Q_PROPERTY(double usage MEMBER usage NOTIFY changed)
    Q_PROPERTY(QVariantList items MEMBER items NOTIFY changed)
    Q_PROPERTY(QVariantList places MEMBER places NOTIFY placesChanged)
    Q_PROPERTY(bool back READ back NOTIFY changed)
    Q_PROPERTY(bool forward READ forward NOTIFY changed)
    Q_PROPERTY(bool busy MEMBER busy NOTIFY changed)
    Q_PROPERTY(QObject *transfers READ transfers CONSTANT)
    // Fichiers cachés affichés : réglage commun à toutes les fenêtres de Hako.
    Q_PROPERTY(bool showHidden READ showHidden WRITE setShowHidden NOTIFY changed)
    // Corbeille (freedesktop, ~/.local/share/Trash) : dossier affiché et état.
    Q_PROPERTY(QString trashPath READ trashPath CONSTANT)
    Q_PROPERTY(bool inTrash READ inTrash NOTIFY changed)
    // Dossiers automatisés (Karakuri, dans le shell Sora) : dossiers ayant une règle ;
    // automation faux hors de Sora (entrées masquées).
    Q_PROPERTY(QStringList automated READ automated NOTIFY automationChanged)
    Q_PROPERTY(bool automation MEMBER automationReady NOTIFY automationChanged)
public:
    explicit Hako(QObject *parent = nullptr);
    ~Hako() override;
    bool showHidden() const { return HakoPreferences::showHidden(); }
    void setShowHidden(bool show);
    static QString trashPath();
    bool inTrash() const { return path == trashPath(); }
    QObject *favorites() const;
    QObject *transfers() const;
    Q_INVOKABLE void wallpaper(QString target);
    Q_INVOKABLE void inspect(QString target, bool preview);
    Q_INVOKABLE void copyText(QString text);
    QString home() const { return QDir::homePath(); }
    bool back() const { return position > 0; }
    bool forward() const { return position + 1 < history.size(); }
    Q_INVOKABLE void open(QString target);
    Q_INVOKABLE void move(int delta);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE bool singleClick() const { return HakoPreferences::singleClick(); }
    Q_INVOKABLE void activate(QString target);
    Q_INVOKABLE void act(QString action, QStringList targets, QString name);
    Q_INVOKABLE void allowRun(QString target);
    Q_INVOKABLE void integrate(QString target);
    // Envoi avec Hashi : entrées relues à l'ouverture du menu.
    Q_INVOKABLE QVariantList sendTargets() const;
    Q_INVOKABLE void send(QString exec, QStringList targets);
    // Terminal ici : Kotoba, sinon le terminal par défaut Debian.
    Q_INVOKABLE bool terminalAvailable() const;
    Q_INVOKABLE void openTerminal(QString folder);
    // Glisser sorti de la fenêtre : vrai glisser-déposer du système (text/uri-list), reçu
    // par les autres applications (Kotoba, navigateur…). Fin signalée par dragOutDone.
    Q_INVOKABLE void dragOut(QStringList targets);
    // Disques et clés (UDisks2) : ouvrir monte au besoin ; éjecter démonte et éteint le support.
    Q_INVOKABLE void openVolume(QString id);
    // Archives (Tsutsumi) : extract-here, extract-folder, extract-to (dossier choisi), compress.
    Q_INVOKABLE void archive(QString action, QStringList targets);
    Q_INVOKABLE void ejectVolume(QString id);
    // Karakuri : actions proposées, règle d'un dossier (vide sans règle), enregistrement
    // (erreur affichable, vide si enregistrée), retrait.
    // {categories, actions, hq} (voir KarakuriFolders::Actions).
    Q_INVOKABLE QVariantMap automationActions() const;
    // Traitement en cours {folder, file, action, queue}, vide sinon ; arrêt ; exemple de nom.
    Q_INVOKABLE QVariantMap automationStatus() const;
    Q_INVOKABLE void automationCancel();
    Q_INVOKABLE QString automationExample(QVariantMap rule) const;
    Q_INVOKABLE QVariantMap automationFor(QString folder) const;
    Q_INVOKABLE QString setAutomation(QVariantMap rule);
    Q_INVOKABLE void removeAutomation(QString folder);
    QStringList automated() const;
    // Corbeille : restore, erase (suppression définitive), empty, seulement dans la corbeille ;
    // ailleurs : delete (Maj+Suppr, suppression définitive sans passer par la corbeille).
    Q_INVOKABLE void trashAction(QString action, QStringList targets);
signals:
    void dragOutDone();
    void changed();
    void placesChanged();
    void inspected(QVariantMap details);
    void failed(QString reason);
    void notice(QString text);
    void confirmRun(QString target);
    void automationChanged();
private:
    void load(QString target, int index);
    void updatePlaces();
    void refreshAutomation();
    QVariantList automationRules;
    bool automationReady = false;
    QString path, message, space;
    double usage = -1;
    QVariantList items, places;
    QStringList history;
    inline static QStringList cut;
    int position = -1;
    bool checkingPlaces = false, placesPending = false, busy = false, pending = false, dragging = false;
    QFileSystemWatcher watcher;
    Volumes *volumes;
    QSet<int> jobs;   // transferts demandés par ce panneau (erreurs affichées ici)
};
