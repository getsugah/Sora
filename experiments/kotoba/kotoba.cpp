#include "../common/soratheme.h"
#include "kotoba.h"
#include <qtermwidget.h>
#include <QAction>
#include <QApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFontDatabase>
#include <QMenu>
#include <QProcess>
#include <QProcessEnvironment>
#include <QSettings>
#include <QShortcut>
#include <QSplitter>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTabBar>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

namespace {
// Thème partagé de Sora : ~/.config/sora/theme.conf, [Theme] dark=true|false.
bool soraDark() { return SoraTheme::read(); }

QFont terminalFont() {
    QFont font("JetBrains Mono");
    if (!QFontDatabase::families().contains("JetBrains Mono")) font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setStyleHint(QFont::Monospace);
    font.setPointSize(11);
    return font;
}

// Menus, onglets et barre de recherche aux couleurs de Sora UI (Theme.qml).
QString soraStyleSheet(bool dark) {
    const QString bg = dark ? "#2a2f37" : "#ffffff", menu = dark ? "#363c47" : "#ffffff",
                  text = dark ? "#e7eaef" : "#202a38", muted = dark ? "#8b94a1" : "#6b7685",
                  line = dark ? "rgba(255,255,255,26)" : "rgba(0,0,0,30)",
                  sel = dark ? "rgba(96,155,197,77)" : "rgba(96,155,197,64)";
    return QString(R"(
QWidget#kotoba { background: %1; }
QTabBar { background: %1; }
QTabBar::tab { color: %5; background: transparent; padding: 6px 14px; margin: 6px 2px 4px 2px;
               border-radius: 8px; font-family: Inter; font-size: 12px; min-width: 90px; }
QTabBar::tab:selected { color: %3; background: %6; }
QTabBar::tab:hover:!selected { background: %4; }
QMenu { background: %2; color: %3; border: 1px solid %4; border-radius: 10px; padding: 6px;
        font-family: Inter; font-size: 13px; }
QMenu::item { padding: 7px 28px 7px 12px; border-radius: 7px; }
QMenu::item:selected { background: %6; }
QMenu::item:disabled { color: %5; }
QMenu::separator { height: 1px; background: %4; margin: 4px 8px; }
QSplitter::handle { background: %4; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: %4; border-radius: 3px; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: %5; }
QScrollBar::add-line, QScrollBar::sub-line, QScrollBar::add-page, QScrollBar::sub-page { background: none; height: 0; }
QLineEdit { background: %2; color: %3; border: 1px solid %4; border-radius: 7px; padding: 3px 8px; }
)").arg(bg, menu, text, line, muted, sel);
}
}

Kotoba::Kotoba(const Launch &first, QWidget *parent) : QWidget(parent), dark(soraDark()) {
    setObjectName("kotoba");
    scheme = dark ? "Sora-sombre" : "Sora-clair";
    setStyleSheet(soraStyleSheet(dark));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    tabs = new QTabBar(this);
    tabs->setTabsClosable(true);
    tabs->setMovable(true);
    tabs->setExpanding(false);
    tabs->setDocumentMode(true);
    tabs->hide();  // onglets visibles à partir de deux, comme Hako
    stack = new QStackedWidget(this);
    layout->addWidget(tabs);
    layout->addWidget(stack, 1);
    connect(tabs, &QTabBar::currentChanged, stack, [this](int i) {
        stack->setCurrentIndex(i);
        refreshTitles();
        if (auto *t = current()) t->setFocus();
    });
    connect(tabs, &QTabBar::tabMoved, this, [this](int from, int to) {
        auto *w = stack->widget(from);
        stack->removeWidget(w);
        stack->insertWidget(to, w);
        stack->setCurrentIndex(tabs->currentIndex());
    });
    connect(tabs, &QTabBar::tabCloseRequested, this, &Kotoba::closeTab);

    auto shortcut = [this](const QKeySequence &keys, auto slot) {
        auto *s = new QShortcut(keys, this);
        s->setContext(Qt::WindowShortcut);
        connect(s, &QShortcut::activated, this, slot);
    };
    shortcut(QKeySequence("Ctrl+Shift+T"), [this] { addTab(currentDirectory()); });
    shortcut(QKeySequence("Ctrl+Shift+W"), [this] { if (auto *t = current()) removeTerminal(t); });
    shortcut(QKeySequence("Ctrl+Shift+N"), [this] {
        QProcess::startDetached(QCoreApplication::applicationFilePath(), {"--working-directory", currentDirectory()});
    });
    shortcut(QKeySequence("Ctrl+Shift+C"), [this] { if (auto *t = current()) t->copyClipboard(); });
    shortcut(QKeySequence("Ctrl+Shift+V"), [this] { if (auto *t = current()) t->pasteClipboard(); });
    shortcut(QKeySequence("Ctrl+Shift+F"), [this] { if (auto *t = current()) t->toggleShowSearchBar(); });
    shortcut(QKeySequence("Ctrl+Shift+K"), [this] { if (auto *t = current()) t->clear(); });
    shortcut(QKeySequence("Ctrl+Shift+D"), [this] { toggleSplit(); });
    shortcut(QKeySequence("Ctrl+PgDown"), [this] { tabs->setCurrentIndex((tabs->currentIndex() + 1) % tabs->count()); });
    shortcut(QKeySequence("Ctrl+PgUp"), [this] { tabs->setCurrentIndex((tabs->currentIndex() + tabs->count() - 1) % tabs->count()); });
    shortcut(QKeySequence("Ctrl++"), [this] { if (auto *t = current()) t->zoomIn(); });
    shortcut(QKeySequence("Ctrl+="), [this] { if (auto *t = current()) t->zoomIn(); });
    shortcut(QKeySequence("Ctrl+-"), [this] { if (auto *t = current()) t->zoomOut(); });
    shortcut(QKeySequence("Ctrl+0"), [this] { if (auto *t = current()) t->setTerminalFont(terminalFont()); });

    addTab(first.workdir, first.command);
    resize(900, 560);
}

QSplitter *Kotoba::pane(int index) const {
    return qobject_cast<QSplitter *>(stack->widget(index));
}

void Kotoba::setDark(bool value) {
    if (value == dark) return;
    dark = value;
    scheme = dark ? "Sora-sombre" : "Sora-clair";
    setStyleSheet(soraStyleSheet(dark));
    for (auto *t : findChildren<QTermWidget *>()) t->setColorScheme(scheme);
}

QTermWidget *Kotoba::current() const {
    auto *split = pane(stack->currentIndex());
    if (!split) return nullptr;
    for (int i = 0; i < split->count(); ++i)
        if (auto *t = qobject_cast<QTermWidget *>(split->widget(i)); t && t->hasFocus()) return t;
    // Le dernier terminal qui a eu le focus, sinon le premier.
    for (auto *t : split->findChildren<QTermWidget *>())
        if (t->property("lastFocus").toBool()) return t;
    return qobject_cast<QTermWidget *>(split->widget(0));
}

QString Kotoba::currentDirectory() const {
    auto *t = current();
    const QString dir = t ? t->workingDirectory() : QString();
    return QFileInfo(dir).isDir() ? dir : QDir::homePath();
}

QTermWidget *Kotoba::createTerminal(const QString &workdir, const QStringList &command) {
    auto *term = new QTermWidget(0);
    term->setColorScheme(scheme);
    term->setTerminalFont(terminalFont());
    term->setScrollBarPosition(QTermWidget::ScrollBarRight);
    term->setHistorySize(10000);
    term->setMargin(8);
    term->setBlinkingCursor(true);
    term->setKeyboardCursorShape(QTermWidget::KeyboardCursorShape::IBeamCursor);
    term->setConfirmMultilinePaste(true);
    term->setFlowControlEnabled(false);
    term->setWorkingDirectory(QFileInfo(workdir).isDir() ? workdir : QDir::homePath());
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert("TERM", "xterm-256color");
    env.insert("COLORTERM", "truecolor");
    env.insert("TERM_PROGRAM", "Kotoba");
    env.remove("QT_WAYLAND_SHELL_INTEGRATION");
    if (!env.contains("EDITOR")) env.insert("EDITOR", "nano");
    if (!env.contains("VISUAL")) env.insert("VISUAL", "nano");
    term->setEnvironment(env.toStringList());
    if (!command.isEmpty()) {
        term->setShellProgram(command.first());
        term->setArgs(command.mid(1));
    } else {
        term->setShellProgram(qEnvironmentVariable("SHELL", "/bin/bash"));
    }
    term->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(term, &QWidget::customContextMenuRequested, this, [this, term](const QPoint &pos) { showMenu(term, pos); });
    connect(term, &QTermWidget::titleChanged, this, &Kotoba::refreshTitles);
    connect(term, &QTermWidget::termGetFocus, this, [this, term] {
        for (auto *t : findChildren<QTermWidget *>()) t->setProperty("lastFocus", t == term);
        refreshTitles();
    });
    connect(term, &QTermWidget::urlActivated, this, [](const QUrl &url, bool) { QDesktopServices::openUrl(url); });
    // Fin du shell ou de la commande : le panneau se ferme.
    connect(term, &QTermWidget::finished, this, [this, term] { QTimer::singleShot(0, this, [this, term] { removeTerminal(term); }); });
    return term;
}

void Kotoba::addTab(const QString &workdir, const QStringList &command) {
    auto *split = new QSplitter(Qt::Horizontal);
    split->setHandleWidth(1);
    split->setChildrenCollapsible(false);
    auto *term = createTerminal(workdir, command);
    split->addWidget(term);
    const int index = stack->addWidget(split);
    tabs->insertTab(index, "Terminal");
    tabs->setCurrentIndex(index);
    tabs->setVisible(tabs->count() > 1);
    term->startShellProgram();
    term->setFocus();
    refreshTitles();
}

void Kotoba::toggleSplit() {
    auto *split = pane(stack->currentIndex());
    if (!split) return;
    if (split->count() > 1) {
        if (auto *t = current()) removeTerminal(t);
        return;
    }
    auto *term = createTerminal(currentDirectory(), {});
    split->addWidget(term);
    split->setSizes({1, 1});
    term->startShellProgram();
    term->setFocus();
}

void Kotoba::removeTerminal(QTermWidget *term) {
    if (!term) return;
    auto *split = qobject_cast<QSplitter *>(term->parentWidget());
    term->hide();
    term->deleteLater();
    term->setParent(nullptr);
    if (split && split->count() > 0) {
        if (auto *other = qobject_cast<QTermWidget *>(split->widget(0))) other->setFocus();
        refreshTitles();
        return;
    }
    closeTab(stack->indexOf(split));
}

void Kotoba::closeTab(int index) {
    if (index < 0) return;
    auto *split = pane(index);
    tabs->removeTab(index);
    stack->removeWidget(split);
    if (split) split->deleteLater();
    if (tabs->count() == 0) { close(); return; }
    tabs->setVisible(tabs->count() > 1);
    refreshTitles();
}

void Kotoba::refreshTitles() {
    for (int i = 0; i < stack->count(); ++i) {
        auto *split = pane(i);
        auto *t = split ? qobject_cast<QTermWidget *>(split->widget(0)) : nullptr;
        QString title = t ? t->title().trimmed() : QString();
        if (title == "QTermWidget") title.clear();
        if (title.isEmpty() && t) title = QDir(t->workingDirectory()).dirName();
        if (title.isEmpty()) title = "Terminal";
        tabs->setTabText(i, title);
        tabs->setTabToolTip(i, title);
    }
    const auto title = tabs->tabText(tabs->currentIndex());
    setWindowTitle(title == "Terminal" ? "Kotoba" : title + " — Kotoba");
}

void Kotoba::showMenu(QTermWidget *term, const QPoint &pos) {
    QMenu menu(this);
    menu.setAttribute(Qt::WA_TranslucentBackground);
    menu.setWindowFlag(Qt::FramelessWindowHint);
    auto *copy = menu.addAction("Copier", QKeySequence("Ctrl+Shift+C"), term, &QTermWidget::copyClipboard);
    copy->setEnabled(!term->selectedText().isEmpty());
    menu.addAction("Coller", QKeySequence("Ctrl+Shift+V"), term, &QTermWidget::pasteClipboard);
    // Liens et adresses détectés sous le pointeur (fournis par QTermWidget).
    const auto links = term->filterActions(pos);
    if (!links.isEmpty()) {
        menu.addSeparator();
        for (auto *a : links) menu.addAction(a);
    }
    menu.addSeparator();
    menu.addAction("Rechercher…", QKeySequence("Ctrl+Shift+F"), term, &QTermWidget::toggleShowSearchBar);
    menu.addAction("Effacer l’écran", QKeySequence("Ctrl+Shift+K"), term, &QTermWidget::clear);
    menu.addSeparator();
    menu.addAction("Nouvel onglet", QKeySequence("Ctrl+Shift+T"), this, [this] { addTab(currentDirectory()); });
    auto *split = qobject_cast<QSplitter *>(term->parentWidget());
    menu.addAction(split && split->count() > 1 ? "Fermer ce panneau" : "Diviser", QKeySequence("Ctrl+Shift+D"),
                   this, [this, term, split] {
        if (split && split->count() > 1) removeTerminal(term);
        else toggleSplit();
    });
    menu.addAction("Nouvelle fenêtre", QKeySequence("Ctrl+Shift+N"), this, [this] {
        QProcess::startDetached(QCoreApplication::applicationFilePath(), {"--working-directory", currentDirectory()});
    });
    menu.addSeparator();
    menu.addAction("Ouvrir le dossier dans Hako", this, [term] {
        QDesktopServices::openUrl(QUrl::fromLocalFile(term->workingDirectory()));
    });
    menu.exec(term->mapToGlobal(pos));
}

void Kotoba::popupMenuForTest() {
    if (auto *t = current()) {
        const QPoint pos(t->width() / 3, t->height() / 3);
        QTimer::singleShot(0, this, [this, t, pos] { showMenu(t, pos); });
    }
}
