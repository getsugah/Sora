// Kotoba 言葉 — terminal de Sora.
// Le cœur d'émulation est QTermWidget (moteur de QTerminal, issu de Konsole) ;
// Kotoba apporte la fenêtre, les onglets, la division, la palette Sora,
// le menu contextuel et l'intégration au bureau.
#pragma once
#include <QWidget>
#include <QStringList>

class QTabBar;
class QStackedWidget;
class QSplitter;
class QTermWidget;

struct Launch {
    QString workdir;        // dossier de départ
    QStringList command;    // vide : shell de l'utilisateur
};

class Kotoba : public QWidget {
    Q_OBJECT
public:
    explicit Kotoba(const Launch &first, QWidget *parent = nullptr);
    // Fin de la commande initiale (-e) : utile pour les tests.
    QTermWidget *current() const;
    void popupMenuForTest();
    // Thème de Sora changé pendant l'exécution : palette du terminal et habillage.
    void setDark(bool value);

private:
    QTermWidget *createTerminal(const QString &workdir, const QStringList &command);
    void addTab(const QString &workdir, const QStringList &command = {});
    void closeTab(int index);
    void toggleSplit();
    void showMenu(QTermWidget *term, const QPoint &pos);
    void refreshTitles();
    void removeTerminal(QTermWidget *term);
    QSplitter *pane(int index) const;
    QString currentDirectory() const;

    QTabBar *tabs;
    QStackedWidget *stack;
    bool dark;
    QString scheme;
};
