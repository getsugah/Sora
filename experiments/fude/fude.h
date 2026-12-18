// Fude 筆 — éditeur de texte de Sora.
// Une fenêtre par session (instance unique via D-Bus org.sora.Fude) ; onglets dans
// l'en-tête, recherche et remplacement en bas, barre d'état (position, langage,
// fins de ligne, encodage). Fichiers ouverts restaurés au démarrage.
#pragma once
#include <QFileSystemWatcher>
#include <QTimer>
#include <QWidget>

class Page;
class QLabel;
class QLineEdit;
class QMenu;
class QStackedWidget;
class QTabBar;
class QToolButton;
namespace KSyntaxHighlighting { class Repository; }

class Fude : public QWidget {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sora.Fude")
public:
    explicit Fude(KSyntaxHighlighting::Repository *repository, QWidget *parent = nullptr);

    void restoreSession();
    Page *current() const;
    Page *page(int index) const;
    int count() const;
    Page *open(const QString &path);       // onglet existant si le fichier est déjà ouvert
    Page *newPage();
    bool save(Page *page);
    bool saveAs(Page *page, const QString &forcedPath = {});
    void showFind(bool replace);
    void setDark(bool dark);
    // Contrôles hors écran.
    QLineEdit *findField() const { return find; }
    QLineEdit *replaceField() const { return replace; }
    QString status() const;
    void replaceAllForTest();
    void storeSession();
    static QString configPath();

public slots:
    // D-Bus : second lancement de fude avec des fichiers (chemins absolus).
    Q_SCRIPTABLE void Open(const QStringList &paths);

protected:
    void closeEvent(QCloseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    Page *createPage();
    void addPage(Page *page);
    bool closePage(int index);
    bool confirmClose(Page *page);
    void refresh();
    void refreshTabs();
    void refreshFind();
    void refreshNotice();
    void watch(Page *page);
    void onDiskChange(const QString &path);
    void reload(Page *page, const QByteArray &encoding = {});
    void openDialog();
    void goToLine();
    void zoom(int delta);
    void setWrap(bool wrap);
    void fillLanguageMenu();
    void fillEncodingMenu();
    void fillEolMenu();
    void restyle();
    void report(const QString &message);
    int nextUntitled() const;

    KSyntaxHighlighting::Repository *repository;
    bool dark = true;
    bool wrap = true;
    int zoomPoints = 11;
    QTabBar *tabs;
    QStackedWidget *stack;
    QToolButton *openButton, *newButton, *saveButton, *menuButton;
    QWidget *notice;
    QLabel *noticeText;
    QToolButton *noticeReload, *noticeKeep;
    QWidget *findBar;
    QLineEdit *find, *replace;
    QLabel *findCount;
    QToolButton *findCase, *findPrev, *findNext, *replaceOne, *replaceEvery, *findClose;
    QWidget *replaceRow;
    QLabel *position, *message;
    QToolButton *languageButton, *eolButton, *encodingButton;
    QMenu *languageMenu, *encodingMenu, *eolMenu;
    QFileSystemWatcher watcher;
    QString transient;  // message passager de la barre d'état
    QTimer sessionTimer;
    bool restored = false;  // pas d'écriture de session avant sa lecture
};
