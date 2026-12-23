// Historique du presse-papiers (Super+V). Suit la sélection par le protocole Wayland
// wlr-data-control de KWin, sans avoir le focus : textes, images PNG, fichiers (uri-list).
// En mémoire seulement, sauf les éléments épinglés (~/.local/share/sora/presse-papiers.json,
// lisible par l'utilisateur seul). Les contenus marqués secrets par les gestionnaires de
// mots de passe (x-kde-passwordManagerHint) ne sont jamais retenus. Pause : plus rien
// n'est enregistré. Si l'application qui possédait la sélection se ferme, le dernier
// élément est proposé de nouveau pour que le collage fonctionne encore.
#pragma once
#include <QDateTime>
#include <QHash>
#include <QImage>
#include <QMap>
#include <QMutex>
#include <QObject>
#include <QQuickImageProvider>
#include <QTimer>
#include <QVariant>
#include <memory>

class DataControlManager;
class DataControlDevice;
class DataControlSource;

class Clipboard : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.Clipboard")
    Q_PROPERTY(QVariantList entries READ entries NOTIFY entriesChanged)
    Q_PROPERTY(bool open READ isOpen NOTIFY openChanged)
    Q_PROPERTY(bool paused READ isPaused NOTIFY pausedChanged)
    Q_PROPERTY(bool available READ isAvailable NOTIFY availableChanged)
public:
    Clipboard();
    ~Clipboard() override;
    QVariantList entries() const;
    bool isOpen() const { return shown; }
    bool isPaused() const { return paused; }
    bool isAvailable() const;
    QQuickImageProvider *images();

public slots:
    void toggle();
    void close();
    // Remet l'élément dans le presse-papiers (Ctrl+V le colle ensuite) et ferme le panneau.
    void copy(int id);
    // Hoshi : met un texte (résultat de calcul) dans le presse-papiers.
    void copyText(const QString &text);
    void remove(int id);
    void pin(int id);
    // Efface tout sauf les éléments épinglés.
    void clear();
    void setPaused(bool value);
    // Essais : historique en JSON (sans les images).
    QString describe() const;

signals:
    void entriesChanged();
    void openChanged();
    void pausedChanged();
    void availableChanged();
    void copied();

private:
    struct Entry {
        int id = 0;
        QString kind;          // text, image, files
        QString text;          // texte, ou chemins des fichiers (un par ligne)
        QMap<QString, QByteArray> payload;  // type MIME -> contenu reproposé
        bool pinned = false;
        QDateTime time;
    };
    void selectionChanged();
    void restoreSelection();
    void add(Entry entry);
    void offer(const Entry &entry);
    void savePins() const;
    void loadPins();
    Entry *find(int id);
    std::unique_ptr<DataControlManager> manager;
    std::unique_ptr<DataControlDevice> device;
    std::unique_ptr<DataControlSource> source;
    QList<Entry> items;
    QHash<int, QImage> thumbs;
    mutable QMutex thumbLock;
    int nextId = 1;
    quint64 selectionRevision = 0;
    int retainedId = 0;
    QTimer restoreDelay;
    bool shown = false;
    bool paused = false;
    friend class ClipThumbs;
};
