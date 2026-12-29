#pragma once
#include <QObject>
#include <QSettings>
#include <QVariant>
#include <QQuickImageProvider>

// Range un processus lancé par le shell dans son propre groupe systemd
// (app-sora-ID-PID.scope, convention XDG), pour Myaku et la gestion des ressources.
void moveToAppScope(const QString &appId, qint64 pid);

class Applications : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.Applications")
    Q_PROPERTY(QVariantList results READ results NOTIFY resultsChanged)
    Q_PROPERTY(QVariantList pinned READ pinned NOTIFY pinsChanged)
    Q_PROPERTY(bool opened READ opened NOTIFY openedChanged)
    Q_PROPERTY(QString query READ query NOTIFY resultsChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    // Dernières applications lancées depuis le shell, la plus récente d'abord.
    Q_PROPERTY(QVariantList recent READ recent NOTIFY recentChanged)
    // Ordre des icônes du dock entre Applications et Session : icônes fixes (sora:hako,
    // sora:kagami, sora:fude, sora:musubi) et applications épinglées (identifiant .desktop).
    Q_PROPERTY(QStringList dockOrder READ dockOrder NOTIFY pinsChanged)
public:
    Applications();
    QVariantList results() const;
    QVariantList pinned() const;
    QVariantList recent() const;
    QStringList dockOrder() const;
    // Déplace une icône du dock à la position donnée (0 : juste après Applications).
    Q_INVOKABLE void moveInDock(QString token, int position);
    bool opened() const { return showing; }
    QString query() const { return filter; }
    QString error() const { return problem; }
    Q_INVOKABLE int matchCount() const { return results().size(); }
    Q_INVOKABLE void search(QString text);
    Q_INVOKABLE void pin(QString id);
    Q_INVOKABLE bool start(QString id);
    Q_INVOKABLE bool isPinned(QString id) const { return pins.contains(id); }
    // Actions rapides de la fiche (Desktop Actions) : [{id, name}], même application fermée.
    Q_INVOKABLE QVariantList actionsFor(QString id) const;
    Q_INVOKABLE bool startAction(QString id, QString action);
    Q_INVOKABLE void close();
    // Nom lisible d'une application à partir de l'identifiant Wayland d'une fenêtre.
    Q_INVOKABLE QString nameFor(QString appId) const;
    // Fiche (id, name, icon) d'une fenêtre d'après son identifiant d'application ; vide si inconnue.
    Q_INVOKABLE QVariantMap entryFor(QString appId) const;
    QQuickImageProvider *icons();
    // Hoshi : applications triées (nom qui commence par le texte, puis mot, puis le reste).
    QVariantList match(const QString &text, int limit) const;
    // Kioku : rouvre une application d'après l'identifiant de sa fenêtre, sans toucher au lanceur.
    // another : une fenêtre de plus d'une application déjà ouverte, par l'action « new-window »
    // de sa fiche seulement. Refusé sans fiche, pour une fiche cachée et pour les jeux.
    bool reopen(const QString &appId, bool another);
    // Ouvre un fichier ou un dossier avec l'application par défaut, hors du rôle Layer Shell.
    bool openUri(const QString &uri);
public slots:
    void toggle();
    // Vue des fenêtres : la frappe ouvre Hoshi avec le texte déjà saisi (findRequested).
    void find(QString text);
signals:
    void findRequested(const QString &text);
    void resultsChanged();
    void pinsChanged();
    void openedChanged();
    void errorChanged();
    void recentChanged();
    // Lancement réussi : le dock fait rebondir l'icône jusqu'à l'arrivée de la fenêtre.
    void started(const QString &id);
private:
    void reload();
    void report(QString text);
    QVariantMap lookup(const QString &id) const;
    QVariantList catalog;
    QStringList pins, recents, order;
    QSettings settings{"Sora", "Minato"};
    QString filter, problem;
    bool showing = false;
};
