// Hoshi, recherche universelle (Super+Espace, ou frappe dans la vue Super) : calculs,
// conversions, applications, actions système, réglages Musubi et fichiers du dossier personnel.
// Pas d'index permanent : la liste des fichiers est relue en arrière-plan à l'ouverture
// (au plus une fois par minute), dans les dossiers personnels usuels, profondeur et nombre bornés.
// Éteindre, redémarrer et se déconnecter demandent une seconde validation.
#pragma once
#include <QDateTime>
#include <QFutureWatcher>
#include <QObject>
#include <QVariantList>

class Applications;
class Desktop;
class SessionSettings;
class Clipboard;

class Hoshi : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.Hoshi")
    Q_PROPERTY(bool open READ isOpen NOTIFY openChanged)
    Q_PROPERTY(QString text READ text NOTIFY resultsChanged)
    // [{section, kind, title, detail, icon (image://), glyph (symbole), confirm}]
    Q_PROPERTY(QVariantList results READ results NOTIFY resultsChanged)
public:
    Hoshi(Applications &apps, Desktop &desktop, SessionSettings &settings, Clipboard &clipboard);
    ~Hoshi() override;
    bool isOpen() const { return shown; }
    QString text() const { return typed; }
    QVariantList results() const;

    struct File { QString path, name, key; qint64 modified; bool dir; };

public slots:
    void toggle();
    void show(const QString &text);
    void close();
    void query(const QString &text);
    void activate(int index);
    // Essais : texte, résultats (section, titre, détail) et dernière action système demandée.
    QString describe() const;

signals:
    void openChanged();
    void resultsChanged();
    void failed(const QString &message);

private:
    void rebuild();
    void scanFiles();
    Applications &apps;
    Desktop &desktop;
    SessionSettings &settings;
    Clipboard &clipboard;
    bool shown = false;
    QString typed, pending, last;
    QList<QVariantMap> rows;
    QList<File> files;
    QDateTime scanned;
    QFutureWatcher<QList<File>> *scanning = nullptr;
};
