#include "fude.h"
#include "page.h"
#include "textio.h"
#include <KSyntaxHighlighting/Definition>
#include <KSyntaxHighlighting/Repository>
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPainter>
#include <QPushButton>
#include <QScrollBar>
#include <QSettings>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QSvgRenderer>
#include <QTabBar>
#include <QTextBlock>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>
#include <QWindow>

namespace {
// Tracés des icônes de ligne de Sora (experiments/desktop/render-icons.py), grille 24.
QString symbolPath(const QString &name) {
    static const QHash<QString, QString> paths{
        {"open", "M2 18V5h7l3 3h8v3 M2 19l4-8h16l-4 8Z"},
        {"new", "M12 5v14 M5 12h14"},
        {"save", "M12 3v11 M7 9l5 5 5-5 M4 16v4h16v-4"},
        {"menu", "M4 6h16 M4 12h16 M4 18h16"},
        {"up", "M6 15l6-6 6 6"},
        {"down", "M6 9l6 6 6-6"},
        {"close", "M6 6l12 12 M6 18L18 6"},
        {"case", "M3 18l4.5-12L12 18 M4.6 14h5.8 M20 11.5a3 3 0 1 0 0 4.9 M20 10v8"},
    };
    return paths.value(name);
}

QIcon symbol(const QString &name, const QColor &color) {
    const QString svg = QStringLiteral(
        "<svg xmlns='http://www.w3.org/2000/svg' width='24' height='24' viewBox='0 0 24 24'>"
        "<path d='%1' fill='none' stroke='%2' stroke-width='1.85' stroke-linecap='round' stroke-linejoin='round'/></svg>")
        .arg(symbolPath(name), color.name());
    QSvgRenderer renderer(svg.toUtf8());
    QIcon icon;
    for (int size : {16, 32, 48}) {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        renderer.render(&painter);
        icon.addPixmap(pixmap);
    }
    return icon;
}

QToolButton *tool(QWidget *parent, const QString &tip) {
    auto *b = new QToolButton(parent);
    b->setAutoRaise(true);
    b->setToolTip(tip);
    b->setIconSize(QSize(16, 16));
    b->setFocusPolicy(Qt::NoFocus);
    return b;
}

QToolButton *textButton(QWidget *parent, const QString &text) {
    auto *b = new QToolButton(parent);
    b->setAutoRaise(true);
    b->setText(text);
    b->setFocusPolicy(Qt::NoFocus);
    b->setProperty("flat", true);
    return b;
}

QString fudeStyle(bool dark) {
    const QString window = dark ? "#2a2f37" : "#ffffff", menu = dark ? "#363c47" : "#ffffff",
                  text = dark ? "#e7eaef" : "#202a38", muted = dark ? "#8b94a1" : "#6b7685",
                  line = dark ? "rgba(255,255,255,26)" : "rgba(0,0,0,30)",
                  hover = dark ? "rgba(255,255,255,18)" : "rgba(0,0,0,14)",
                  sel = dark ? "rgba(96,155,197,77)" : "rgba(96,155,197,64)",
                  field = dark ? "#1f232a" : "#f5f7fb", warn = dark ? "#3a3529" : "#fbf3e1";
    return QString(R"(
QWidget#fude, QWidget#header, QWidget#findBar, QWidget#statusBar { background: %1; }
QWidget#notice { background: %9; }
QLabel { color: %3; font-family: Inter; font-size: 12px; }
QLabel#muted { color: %5; }
QTabBar { background: transparent; font-family: Inter; font-size: 12px; }
QTabBar::tab { color: %5; background: transparent; padding: 6px 10px; margin: 0 2px; border-radius: 8px; }
QTabBar::tab:selected { color: %3; background: %7; }
QTabBar::tab:hover:!selected { background: %6; }
QToolButton#tabClose { padding: 2px; border-radius: 5px; margin-left: 4px; }
QToolButton { color: %3; background: transparent; border: none; border-radius: 7px; padding: 5px;
              font-family: Inter; font-size: 12px; }
QToolButton:hover { background: %6; }
QToolButton:checked { background: %7; }
QToolButton[flat="true"] { color: %5; padding: 3px 8px; }
QToolButton[flat="true"]:hover { color: %3; }
QToolButton::menu-indicator { image: none; width: 0; }
QPushButton { color: %3; background: %6; border: none; border-radius: 7px; padding: 5px 12px;
              font-family: Inter; font-size: 12px; }
QPushButton:hover { background: %7; }
QPushButton:default { background: rgba(96,155,197,150); color: #ffffff; }
QMenu { background: %2; color: %3; border: 1px solid %4; border-radius: 10px; padding: 6px;
        font-family: Inter; font-size: 13px; }
QMenu::item { padding: 6px 26px 6px 12px; border-radius: 7px; }
QMenu::item:selected { background: %7; }
QMenu::item:disabled { color: %5; }
QMenu::separator { height: 1px; background: %4; margin: 4px 8px; }
QMenu::indicator { width: 14px; left: 6px; }
QLineEdit { background: %8; color: %3; border: 1px solid %4; border-radius: 7px; padding: 4px 8px;
            font-family: Inter; font-size: 13px; selection-background-color: %7; }
QLineEdit:focus { border-color: rgba(96,155,197,180); }
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: %4; border-radius: 3px; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: %5; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:horizontal { background: %4; border-radius: 3px; min-width: 30px; }
QScrollBar::add-line, QScrollBar::sub-line, QScrollBar::add-page, QScrollBar::sub-page { background: none; height: 0; width: 0; }
QMessageBox, QInputDialog, QFileDialog { background: %1; }
QMessageBox QLabel { font-size: 13px; }
QSpinBox { background: %8; color: %3; border: 1px solid %4; border-radius: 7px; padding: 4px 8px; }
)").arg(window, menu, text, line, muted, hover, sel, field, warn)
        // Éditeur : décrit ici, car sous une feuille de style Qt ignore la palette posée sur la page.
        + QString("QPlainTextEdit { background: %1; color: %2; border: none; selection-background-color: %3; selection-color: %4; }")
              .arg(dark ? "#1f232a" : "#fbfcfe", text, dark ? "rgba(96,155,197,110)" : "rgba(96,155,197,90)",
                   dark ? "#ffffff" : "#101820");
}

// Encodages proposés : courants en France d'abord, puis Unicode et quelques autres.
const QList<QPair<QByteArray, QString>> &encodings() {
    static const QList<QPair<QByteArray, QString>> list{
        {"UTF-8", "UTF-8"},
        {"windows-1252", "Occidental (Windows-1252)"},
        {"ISO-8859-15", "Occidental (ISO-8859-15)"},
        {"ISO-8859-1", "Occidental (ISO-8859-1)"},
        {"UTF-16LE", "UTF-16 LE"},
        {"UTF-16BE", "UTF-16 BE"},
        {"windows-1251", "Cyrillique (Windows-1251)"},
        {"Shift_JIS", "Japonais (Shift_JIS)"},
        {"GB18030", "Chinois (GB18030)"},
    };
    return list;
}
}

Fude::Fude(KSyntaxHighlighting::Repository *repository, QWidget *parent) : QWidget(parent), repository(repository) {
    setObjectName("fude");
    setAcceptDrops(true);
    QSettings settings(configPath(), QSettings::IniFormat);
    wrap = settings.value("Settings/wrap", true).toBool();
    zoomPoints = settings.value("Settings/zoom", 11).toInt();

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // En-tête : Ouvrir, Nouveau, onglets, Enregistrer, menu.
    auto *header = new QWidget(this);
    header->setObjectName("header");
    auto *top = new QHBoxLayout(header);
    top->setContentsMargins(8, 6, 8, 6);
    top->setSpacing(2);
    openButton = tool(header, "Ouvrir (Ctrl+O)");
    newButton = tool(header, "Nouveau document (Ctrl+N)");
    tabs = new QTabBar(header);
    tabs->setTabsClosable(false);  // boutons de fermeture posés par addPage
    tabs->setMovable(true);
    tabs->setExpanding(false);
    tabs->setDocumentMode(true);
    tabs->setUsesScrollButtons(true);
    tabs->setElideMode(Qt::ElideMiddle);
    tabs->setDrawBase(false);
    // Largeur des onglets calculée avec la police de la barre (pas celle de ::tab).
    QFont tabFont(QStringLiteral("Inter"));
    tabFont.setPixelSize(12);
    tabs->setFont(tabFont);
    tabs->setFocusPolicy(Qt::NoFocus);
    saveButton = tool(header, "Enregistrer (Ctrl+S)");
    menuButton = tool(header, "Menu");
    menuButton->setPopupMode(QToolButton::InstantPopup);
    top->addWidget(openButton);
    top->addWidget(newButton);
    top->addSpacing(6);
    top->addWidget(tabs, 1);
    top->addSpacing(6);
    top->addWidget(saveButton);
    top->addWidget(menuButton);
    root->addWidget(header);

    // Bandeau : fichier modifié ou supprimé par un autre programme.
    notice = new QWidget(this);
    notice->setObjectName("notice");
    auto *noticeLayout = new QHBoxLayout(notice);
    noticeLayout->setContentsMargins(14, 6, 10, 6);
    noticeText = new QLabel(notice);
    noticeReload = textButton(notice, "Recharger");
    noticeKeep = textButton(notice, "Ignorer");
    noticeLayout->addWidget(noticeText, 1);
    noticeLayout->addWidget(noticeReload);
    noticeLayout->addWidget(noticeKeep);
    notice->hide();
    root->addWidget(notice);

    stack = new QStackedWidget(this);
    root->addWidget(stack, 1);

    // Recherche et remplacement.
    findBar = new QWidget(this);
    findBar->setObjectName("findBar");
    auto *findLayout = new QVBoxLayout(findBar);
    findLayout->setContentsMargins(10, 8, 10, 4);
    findLayout->setSpacing(6);
    auto *findRow = new QHBoxLayout;
    findRow->setSpacing(4);
    find = new QLineEdit(findBar);
    find->setPlaceholderText("Rechercher");
    find->setClearButtonEnabled(false);
    findCount = new QLabel(findBar);
    findCount->setObjectName("muted");
    findCount->setMinimumWidth(90);
    findCount->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    findCase = tool(findBar, "Respecter la casse");
    findCase->setCheckable(true);
    findPrev = tool(findBar, "Précédent (Maj+Entrée)");
    findNext = tool(findBar, "Suivant (Entrée)");
    findClose = tool(findBar, "Fermer (Échap)");
    findRow->addWidget(find, 1);
    findRow->addWidget(findCount);
    findRow->addSpacing(4);
    findRow->addWidget(findCase);
    findRow->addWidget(findPrev);
    findRow->addWidget(findNext);
    findRow->addWidget(findClose);
    findLayout->addLayout(findRow);
    replaceRow = new QWidget(findBar);
    auto *replaceLayout = new QHBoxLayout(replaceRow);
    replaceLayout->setContentsMargins(0, 0, 0, 0);
    replaceLayout->setSpacing(4);
    replace = new QLineEdit(replaceRow);
    replace->setPlaceholderText("Remplacer par");
    replaceOne = textButton(replaceRow, "Remplacer");
    replaceEvery = textButton(replaceRow, "Tout remplacer");
    replaceLayout->addWidget(replace, 1);
    replaceLayout->addWidget(replaceOne);
    replaceLayout->addWidget(replaceEvery);
    findLayout->addWidget(replaceRow);
    findBar->hide();
    root->addWidget(findBar);

    // Barre d'état : position, message, langage, fins de ligne, encodage.
    auto *statusBar = new QWidget(this);
    statusBar->setObjectName("statusBar");
    auto *bottom = new QHBoxLayout(statusBar);
    bottom->setContentsMargins(14, 3, 8, 5);
    bottom->setSpacing(2);
    position = new QLabel(statusBar);
    position->setObjectName("muted");
    message = new QLabel(statusBar);
    message->setObjectName("muted");
    languageButton = textButton(statusBar, {});
    eolButton = textButton(statusBar, {});
    encodingButton = textButton(statusBar, {});
    languageMenu = new QMenu(this);
    eolMenu = new QMenu(this);
    encodingMenu = new QMenu(this);
    for (auto [button, menu] : {std::pair{languageButton, languageMenu}, {eolButton, eolMenu}, {encodingButton, encodingMenu}}) {
        menu->setAttribute(Qt::WA_TranslucentBackground);
        menu->setWindowFlag(Qt::FramelessWindowHint);
        button->setMenu(menu);
        button->setPopupMode(QToolButton::InstantPopup);
    }
    languageButton->setToolTip("Langage (coloration)");
    eolButton->setToolTip("Fins de ligne");
    encodingButton->setToolTip("Encodage");
    connect(languageMenu, &QMenu::aboutToShow, this, &Fude::fillLanguageMenu);
    connect(eolMenu, &QMenu::aboutToShow, this, &Fude::fillEolMenu);
    connect(encodingMenu, &QMenu::aboutToShow, this, &Fude::fillEncodingMenu);
    bottom->addWidget(position);
    bottom->addSpacing(12);
    bottom->addWidget(message, 1);
    bottom->addWidget(languageButton);
    bottom->addWidget(eolButton);
    bottom->addWidget(encodingButton);
    root->addWidget(statusBar);

    // Actions : menu principal et raccourcis de la fenêtre.
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_TranslucentBackground);
    menu->setWindowFlag(Qt::FramelessWindowHint);
    auto action = [this, menu](const QString &text, const QKeySequence &keys, auto slot) {
        auto *a = menu->addAction(text);
        a->setShortcut(keys);
        a->setShortcutContext(Qt::WindowShortcut);
        addAction(a);
        connect(a, &QAction::triggered, this, slot);
        return a;
    };
    action("Nouveau document", QKeySequence::New, [this] { newPage(); });
    action("Ouvrir…", QKeySequence::Open, [this] { openDialog(); });
    action("Enregistrer", QKeySequence::Save, [this] { if (auto *p = current()) save(p); });
    action("Enregistrer sous…", QKeySequence("Ctrl+Shift+S"), [this] { if (auto *p = current()) saveAs(p); });
    menu->addSeparator();
    action("Rechercher", QKeySequence::Find, [this] { showFind(false); });
    action("Remplacer", QKeySequence("Ctrl+H"), [this] { showFind(true); });
    action("Aller à la ligne…", QKeySequence("Ctrl+G"), [this] { goToLine(); });
    menu->addSeparator();
    auto *wrapAction = action("Retour à la ligne automatique", QKeySequence(), [this](bool on) { setWrap(on); });
    wrapAction->setCheckable(true);
    wrapAction->setChecked(wrap);
    action("Agrandir le texte", QKeySequence("Ctrl++"), [this] { zoom(1); });
    action("Réduire le texte", QKeySequence("Ctrl+-"), [this] { zoom(-1); });
    action("Taille normale", QKeySequence("Ctrl+0"), [this] { zoom(0); });
    menu->addSeparator();
    auto *folder = action("Ouvrir le dossier", QKeySequence(), [this] {
        if (auto *p = current(); p && !p->path.isEmpty())
            QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(p->path).absolutePath()));
    });
    action("Fermer l'onglet", QKeySequence::Close, [this] { closePage(tabs->currentIndex()); });
    action("Quitter", QKeySequence::Quit, [this] { close(); });
    connect(menu, &QMenu::aboutToShow, this, [this, folder] {
        auto *p = current();
        folder->setEnabled(p && !p->path.isEmpty());
    });
    menuButton->setMenu(menu);
    // Raccourcis sans entrée de menu.
    auto shortcut = [this](const QKeySequence &keys, auto slot) {
        auto *a = new QAction(this);
        a->setShortcut(keys);
        a->setShortcutContext(Qt::WindowShortcut);
        addAction(a);
        connect(a, &QAction::triggered, this, slot);
    };
    shortcut(QKeySequence("Ctrl+="), [this] { zoom(1); });
    shortcut(QKeySequence("Ctrl+PgDown"), [this] { tabs->setCurrentIndex((tabs->currentIndex() + 1) % tabs->count()); });
    shortcut(QKeySequence("Ctrl+PgUp"), [this] { tabs->setCurrentIndex((tabs->currentIndex() + tabs->count() - 1) % tabs->count()); });
    shortcut(QKeySequence("Ctrl+Tab"), [this] { tabs->setCurrentIndex((tabs->currentIndex() + 1) % tabs->count()); });
    shortcut(QKeySequence("Ctrl+Shift+Tab"), [this] { tabs->setCurrentIndex((tabs->currentIndex() + tabs->count() - 1) % tabs->count()); });
    shortcut(QKeySequence("F3"), [this] { if (auto *p = current()) p->find(false); });
    shortcut(QKeySequence("Shift+F3"), [this] { if (auto *p = current()) p->find(true); });

    connect(openButton, &QToolButton::clicked, this, &Fude::openDialog);
    connect(newButton, &QToolButton::clicked, this, [this] { newPage(); });
    connect(saveButton, &QToolButton::clicked, this, [this] { if (auto *p = current()) save(p); });
    connect(tabs, &QTabBar::currentChanged, this, [this](int i) {
        if (i < 0) return;
        stack->setCurrentIndex(i);
        for (int k = 0; k < count(); ++k)
            page(k)->setSearch(k == i && findBar->isVisible() ? find->text() : QString(), findCase->isChecked());
        if (auto *p = current()) p->setFocus();
        refresh();
    });
    connect(tabs, &QTabBar::tabMoved, this, [this](int from, int to) {
        auto *w = stack->widget(from);
        stack->removeWidget(w);
        stack->insertWidget(to, w);
        stack->setCurrentIndex(tabs->currentIndex());
    });
    connect(tabs, &QTabBar::tabCloseRequested, this, [this](int i) { closePage(i); });
    connect(tabs, &QTabBar::tabBarClicked, this, [this](int i) { if (i >= 0) stack->widget(i)->setFocus(); });

    connect(find, &QLineEdit::textChanged, this, [this](const QString &text) {
        if (auto *p = current()) {
            p->setSearch(text, findCase->isChecked());
            // Recherche au fil de la frappe depuis le début de la sélection courante.
            QTextCursor c = p->textCursor();
            c.setPosition(c.selectionStart());
            p->setTextCursor(c);
            if (!text.isEmpty()) p->find(false);
        }
    });
    connect(find, &QLineEdit::returnPressed, this, [this] {
        if (auto *p = current()) p->find(QApplication::keyboardModifiers() & Qt::ShiftModifier);
    });
    connect(replace, &QLineEdit::returnPressed, this, [this] { if (auto *p = current()) p->replaceCurrent(replace->text()); });
    connect(findCase, &QToolButton::toggled, this, [this](bool on) { if (auto *p = current()) p->setSearch(find->text(), on); });
    connect(findPrev, &QToolButton::clicked, this, [this] { if (auto *p = current()) p->find(true); });
    connect(findNext, &QToolButton::clicked, this, [this] { if (auto *p = current()) p->find(false); });
    connect(replaceOne, &QToolButton::clicked, this, [this] { if (auto *p = current()) p->replaceCurrent(replace->text()); });
    connect(replaceEvery, &QToolButton::clicked, this, &Fude::replaceAllForTest);
    connect(findClose, &QToolButton::clicked, this, [this] {
        findBar->hide();
        for (int k = 0; k < count(); ++k) page(k)->setSearch({}, false);
        if (auto *p = current()) p->setFocus();
    });
    auto *escape = new QAction(findBar);
    escape->setShortcut(Qt::Key_Escape);
    escape->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    findBar->addAction(escape);
    connect(escape, &QAction::triggered, findClose, &QToolButton::click);

    connect(noticeReload, &QToolButton::clicked, this, [this] {
        auto *p = current();
        if (!p) return;
        if (p->conflict == Page::Deleted) save(p);
        else reload(p);
    });
    connect(noticeKeep, &QToolButton::clicked, this, [this] {
        if (auto *p = current()) { p->conflict = Page::None; refreshNotice(); }
    });
    connect(&watcher, &QFileSystemWatcher::fileChanged, this, &Fude::onDiskChange);

    // Session enregistrée au fil de l'eau : une fermeture brutale (déconnexion, SIGTERM) ne la perd pas.
    sessionTimer.setSingleShot(true);
    sessionTimer.setInterval(1500);
    connect(&sessionTimer, &QTimer::timeout, this, &Fude::storeSession);

    // Fonds des zones décrits par la feuille de style (sinon la palette de départ reste).
    for (QWidget *w : {static_cast<QWidget *>(this), header, notice, findBar, statusBar})
        w->setAttribute(Qt::WA_StyledBackground);
    restyle();
    resize(900, 640);
}

QString Fude::configPath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/sora/fude.conf";
}

Page *Fude::page(int index) const { return qobject_cast<Page *>(stack->widget(index)); }
int Fude::count() const { return stack->count(); }
Page *Fude::current() const { return page(stack->currentIndex()); }

int Fude::nextUntitled() const {
    int n = 1;
    for (bool used = true; used; ) {
        used = false;
        for (int k = 0; k < count(); ++k)
            if (page(k)->path.isEmpty() && page(k)->untitled == n) { used = true; ++n; break; }
    }
    return n;
}

Page *Fude::createPage() {
    auto *p = new Page(repository);
    p->setDark(dark);
    p->setZoom(zoomPoints);
    p->setLineWrapMode(wrap ? QPlainTextEdit::WidgetWidth : QPlainTextEdit::NoWrap);
    connect(p, &QPlainTextEdit::modificationChanged, this, &Fude::refresh);
    connect(p, &QPlainTextEdit::cursorPositionChanged, this, [this, p] { if (p == current()) refresh(); });
    connect(p, &QPlainTextEdit::selectionChanged, this, [this, p] { if (p == current()) refresh(); });
    connect(p, &Page::searchUpdated, this, [this, p] { if (p == current()) refreshFind(); });
    connect(p, &Page::filesDropped, this, &Fude::Open);
    return p;
}

void Fude::addPage(Page *p) {
    // Un « Sans titre » vide laisse sa place au document ouvert.
    auto *previous = current();
    const bool replacePristine = previous && previous->pristine() && !p->path.isEmpty();
    const int index = stack->addWidget(p);
    tabs->addTab(p->name());
    // Bouton de fermeture au tracé Sora (celui de Fusion détonne).
    auto *closer = tool(tabs, "Fermer l'onglet (Ctrl+W)");
    closer->setObjectName("tabClose");
    closer->setIconSize(QSize(12, 12));
    closer->setFixedSize(20, 20);
    closer->setIcon(symbol("close", QColor(dark ? "#8b94a1" : "#6b7685")));
    connect(closer, &QToolButton::clicked, this, [this, p] { closePage(stack->indexOf(p)); });
    tabs->setTabButton(index, QTabBar::RightSide, closer);
    tabs->setCurrentIndex(index);
    if (replacePristine) {
        const int old = stack->indexOf(previous);
        tabs->removeTab(old);
        stack->removeWidget(previous);
        previous->deleteLater();
    }
    watch(p);
    p->setFocus();
    refresh();
}

Page *Fude::newPage() {
    auto *p = createPage();
    p->untitled = nextUntitled();
    addPage(p);
    return p;
}

Page *Fude::open(const QString &file) {
    const QString absolute = QFileInfo(file).absoluteFilePath();
    const QString canonical = QFileInfo(file).canonicalFilePath();
    for (int k = 0; k < count(); ++k) {
        const QString path = page(k)->path;
        if (!path.isEmpty() && (path == absolute || (!canonical.isEmpty() && QFileInfo(path).canonicalFilePath() == canonical))) {
            tabs->setCurrentIndex(k);
            return page(k);
        }
    }
    auto *p = createPage();
    QString error;
    if (!QFileInfo::exists(absolute)) {
        // Fichier à créer (fude nouveau.txt) : document vide déjà nommé.
        p->path = absolute;
    } else if (!p->load(absolute, &error)) {
        delete p;
        QMessageBox box(QMessageBox::Warning, "Fude", QString("Impossible d'ouvrir « %1 ».").arg(QFileInfo(file).fileName()),
                        QMessageBox::Ok, this);
        box.setInformativeText(error);
        box.exec();
        return nullptr;
    }
    addPage(p);
    return p;
}

void Fude::Open(const QStringList &paths) {
    for (const QString &path : paths) open(path);
    if (count() == 0) newPage();
    if (windowHandle()) windowHandle()->requestActivate();
    raise();
    activateWindow();
}

void Fude::openDialog() {
    auto *p = current();
    QString dir = p && !p->path.isEmpty() ? QFileInfo(p->path).absolutePath()
                                         : QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (!QFileInfo(dir).isDir()) dir = QDir::homePath();
    const QStringList files = QFileDialog::getOpenFileNames(this, "Ouvrir", dir);
    for (const QString &file : files) open(file);
}

void Fude::watch(Page *p) {
    if (p->path.isEmpty() || !QFileInfo::exists(p->path)) return;
    if (!watcher.files().contains(p->path)) watcher.addPath(p->path);
}

void Fude::onDiskChange(const QString &path) {
    // Laisser l'autre programme finir d'écrire (remplacement par renommage, écritures successives).
    QTimer::singleShot(250, this, [this, path] {
        for (int k = 0; k < count(); ++k) {
            auto *p = page(k);
            if (p->path != path) continue;
            watch(p);  // un fichier remplacé sort de la surveillance
            if (!p->changedOnDisk()) continue;  // notre propre enregistrement
            if (!QFileInfo::exists(path)) {
                p->conflict = Page::Deleted;
                p->document()->setModified(true);
            } else if (!p->document()->isModified()) {
                reload(p);
            } else {
                p->conflict = Page::Changed;
            }
        }
        refresh();
    });
}

void Fude::reload(Page *p, const QByteArray &encoding) {
    const QTextCursor c = p->textCursor();
    const int line = c.blockNumber() + 1, column = c.positionInBlock() + 1;
    const int scroll = p->verticalScrollBar()->value();
    QString error;
    const QString name = p->definitionName();
    if (!p->load(p->path, &error, encoding)) {
        report(error);
        return;
    }
    if (!encoding.isEmpty() && !name.isEmpty()) p->setLanguage(name);
    p->goToLine(line, column);
    p->verticalScrollBar()->setValue(scroll);
    watch(p);
    refresh();
}

bool Fude::save(Page *p) {
    if (p->path.isEmpty()) return saveAs(p);
    const QFileInfo info(p->path);
    if (info.exists() && !info.isWritable()) return saveAs(p);
    if (info.exists() && p->changedOnDisk() && p->conflict != Page::Deleted) {
        QMessageBox box(QMessageBox::Question, "Fude",
                        QString("« %1 » a été modifié par un autre programme.").arg(p->name()), QMessageBox::NoButton, this);
        box.setInformativeText("Enregistrer remplacera ces modifications.");
        auto *overwrite = box.addButton("Remplacer", QMessageBox::AcceptRole);
        box.addButton("Annuler", QMessageBox::RejectRole);
        box.exec();
        if (box.clickedButton() != overwrite) return false;
    }
    return saveAs(p, p->path);
}

bool Fude::saveAs(Page *p, const QString &forcedPath) {
    QString target = forcedPath;
    if (target.isEmpty()) {
        QString dir = !p->path.isEmpty() ? QFileInfo(p->path).absolutePath()
                                         : QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        if (!QFileInfo(dir).isDir()) dir = QDir::homePath();
        target = QFileDialog::getSaveFileName(this, "Enregistrer sous", dir + "/" + (p->path.isEmpty() ? p->name() + ".txt" : p->name()));
        if (target.isEmpty()) return false;
    }
    QString error;
    bool lossless = true;
    if (!p->save(target, &error, &lossless)) {
        if (!lossless) {
            QMessageBox box(QMessageBox::Question, "Fude",
                            QString("Certains caractères n'existent pas en %1.").arg(TextIO::label(p->encoding)),
                            QMessageBox::NoButton, this);
            auto *utf8 = box.addButton("Enregistrer en UTF-8", QMessageBox::AcceptRole);
            box.addButton("Annuler", QMessageBox::RejectRole);
            box.exec();
            if (box.clickedButton() != utf8) return false;
            p->encoding = "UTF-8";
            p->bom = false;
            if (p->save(target, &error)) { watch(p); refresh(); return true; }
        }
        QMessageBox box(QMessageBox::Warning, "Fude", QString("Impossible d'enregistrer « %1 ».").arg(QFileInfo(target).fileName()),
                        QMessageBox::Ok, this);
        box.setInformativeText(error);
        box.exec();
        return false;
    }
    watch(p);
    refresh();
    return true;
}

bool Fude::confirmClose(Page *p) {
    if (!p->document()->isModified()) return true;
    tabs->setCurrentIndex(stack->indexOf(p));
    QMessageBox box(QMessageBox::Question, "Fude", QString("Enregistrer les modifications de « %1 » ?").arg(p->name()),
                    QMessageBox::NoButton, this);
    auto *keep = box.addButton("Enregistrer", QMessageBox::AcceptRole);
    auto *drop = box.addButton("Ne pas enregistrer", QMessageBox::DestructiveRole);
    box.addButton("Annuler", QMessageBox::RejectRole);
    box.setDefaultButton(qobject_cast<QPushButton *>(keep));
    box.exec();
    if (box.clickedButton() == keep) return save(p);
    return box.clickedButton() == drop;
}

bool Fude::closePage(int index) {
    auto *p = page(index);
    if (!p || !confirmClose(p)) return false;
    if (!p->path.isEmpty()) {
        bool shared = false;
        for (int k = 0; k < count(); ++k) shared |= k != index && page(k)->path == p->path;
        if (!shared) watcher.removePath(p->path);
    }
    tabs->removeTab(index);
    stack->removeWidget(p);
    p->deleteLater();
    if (count() == 0) newPage();
    refresh();
    return true;
}

void Fude::closeEvent(QCloseEvent *event) {
    for (int k = 0; k < count(); ++k)
        if (!confirmClose(page(k))) { event->ignore(); return; }
    if (restored) storeSession();
    event->accept();
}

void Fude::storeSession() {
    QStringList files;
    QVariantList lines, columns;
    int currentIndex = 0;
    for (int k = 0; k < count(); ++k) {
        auto *p = page(k);
        if (p->path.isEmpty() || !QFileInfo::exists(p->path)) continue;
        if (k == tabs->currentIndex()) currentIndex = files.size();
        files << p->path;
        lines << p->textCursor().blockNumber() + 1;
        columns << p->textCursor().positionInBlock() + 1;
    }
    QDir().mkpath(QFileInfo(configPath()).absolutePath());
    QSettings settings(configPath(), QSettings::IniFormat);
    settings.setValue("Session/files", files);
    settings.setValue("Session/lines", lines);
    settings.setValue("Session/columns", columns);
    settings.setValue("Session/current", currentIndex);
    settings.sync();
}

void Fude::restoreSession() {
    QSettings settings(configPath(), QSettings::IniFormat);
    const QStringList files = settings.value("Session/files").toStringList();
    const QVariantList lines = settings.value("Session/lines").toList(), columns = settings.value("Session/columns").toList();
    for (int k = 0; k < files.size(); ++k) {
        if (!QFileInfo(files[k]).isFile()) continue;
        auto *p = createPage();
        QString error;
        if (!p->load(files[k], &error)) { delete p; continue; }
        addPage(p);
        p->goToLine(lines.value(k, 1).toInt(), columns.value(k, 1).toInt());
    }
    const int wanted = settings.value("Session/current", 0).toInt();
    if (wanted >= 0 && wanted < count()) tabs->setCurrentIndex(wanted);
    if (count() == 0) newPage();
    restored = true;
}

void Fude::showFind(bool withReplace) {
    auto *p = current();
    if (!p) return;
    const QString selected = p->textCursor().selectedText();
    findBar->show();
    replaceRow->setVisible(withReplace);
    if (!selected.isEmpty() && !selected.contains(QChar::ParagraphSeparator)) {
        find->blockSignals(true);
        find->setText(selected);
        find->blockSignals(false);
    }
    p->setSearch(find->text(), findCase->isChecked());
    if (withReplace && !find->text().isEmpty()) replace->setFocus(), replace->selectAll();
    else find->setFocus(), find->selectAll();
    refreshFind();
}

void Fude::replaceAllForTest() {
    auto *p = current();
    if (!p) return;
    const int n = p->replaceAll(replace->text());
    report(n == 0 ? QStringLiteral("Aucun remplacement") : n == 1 ? QStringLiteral("1 remplacement")
                                                                  : QStringLiteral("%1 remplacements").arg(n));
}

void Fude::goToLine() {
    auto *p = current();
    if (!p) return;
    bool ok = false;
    const int line = QInputDialog::getInt(this, "Aller à la ligne", QString("Ligne (1 à %1)").arg(p->blockCount()),
                                          p->textCursor().blockNumber() + 1, 1, p->blockCount(), 1, &ok);
    if (ok) p->goToLine(line);
    p->setFocus();
}

void Fude::zoom(int delta) {
    zoomPoints = delta == 0 ? 11 : qBound(6, zoomPoints + delta, 48);
    for (int k = 0; k < count(); ++k) page(k)->setZoom(zoomPoints);
    QSettings(configPath(), QSettings::IniFormat).setValue("Settings/zoom", zoomPoints);
}

void Fude::setWrap(bool on) {
    wrap = on;
    for (int k = 0; k < count(); ++k) page(k)->setLineWrapMode(on ? QPlainTextEdit::WidgetWidth : QPlainTextEdit::NoWrap);
    QSettings(configPath(), QSettings::IniFormat).setValue("Settings/wrap", wrap);
}

void Fude::fillLanguageMenu() {
    languageMenu->clear();
    auto *p = current();
    if (!p) return;
    const QString active = p->definitionName();
    auto *plain = languageMenu->addAction("Texte brut", this, [this] { if (auto *q = current()) { q->setLanguage({}); refresh(); } });
    plain->setCheckable(true);
    plain->setChecked(active.isEmpty());
    languageMenu->addSeparator();
    QMap<QString, QMenu *> sections;
    QList<KSyntaxHighlighting::Definition> definitions = repository->definitions();
    std::sort(definitions.begin(), definitions.end(), [](const auto &a, const auto &b) {
        return QString::localeAwareCompare(a.translatedName(), b.translatedName()) < 0;
    });
    for (const auto &definition : definitions) {
        if (definition.isHidden() || definition.name() == QLatin1String("None")) continue;
        const QString section = definition.translatedSection();
        if (!sections.contains(section)) {
            sections[section] = new QMenu(section, languageMenu);
            sections[section]->setAttribute(Qt::WA_TranslucentBackground);
            sections[section]->setWindowFlag(Qt::FramelessWindowHint);
        }
        const QString name = definition.name();
        auto *a = sections[section]->addAction(definition.translatedName(), this, [this, name] {
            if (auto *q = current()) { q->setLanguage(name); refresh(); }
        });
        a->setCheckable(true);
        a->setChecked(name == active);
    }
    for (auto *sub : sections) languageMenu->addMenu(sub);
}

void Fude::fillEolMenu() {
    eolMenu->clear();
    auto *p = current();
    if (!p) return;
    for (auto [eol, text] : {std::pair{QStringLiteral("\n"), QStringLiteral("LF (Linux, macOS)")},
                             {QStringLiteral("\r\n"), QStringLiteral("CRLF (Windows)")}}) {
        auto *a = eolMenu->addAction(text, this, [this, eol] {
            auto *q = current();
            if (!q || q->eol == eol) return;
            q->eol = eol;
            q->document()->setModified(true);  // à enregistrer pour prendre effet
            refresh();
        });
        a->setCheckable(true);
        a->setChecked(p->eol == eol);
    }
}

void Fude::fillEncodingMenu() {
    encodingMenu->clear();
    auto *p = current();
    if (!p) return;
    // En-tête (addSection n'affiche pas de texte avec Fusion).
    encodingMenu->addAction("Enregistrer en")->setEnabled(false);
    auto add = [this, p](QMenu *menu, const QByteArray &encoding, const QString &text, bool bom, bool reopen) {
        auto *a = menu->addAction(text, this, [this, encoding, bom, reopen] {
            auto *q = current();
            if (!q) return;
            if (reopen) {
                if (q->document()->isModified()) {
                    QMessageBox box(QMessageBox::Question, "Fude", "Abandonner les modifications pour rouvrir le fichier ?",
                                    QMessageBox::NoButton, this);
                    auto *yes = box.addButton("Rouvrir", QMessageBox::DestructiveRole);
                    box.addButton("Annuler", QMessageBox::RejectRole);
                    box.exec();
                    if (box.clickedButton() != yes) return;
                }
                reload(q, encoding);
                return;
            }
            if (q->encoding == encoding && q->bom == bom) return;
            q->encoding = encoding;
            q->bom = bom;
            q->document()->setModified(true);
            refresh();
        });
        if (!reopen) {
            a->setCheckable(true);
            a->setChecked(p->encoding.compare(encoding, Qt::CaseInsensitive) == 0 && p->bom == bom);
        }
    };
    add(encodingMenu, "UTF-8", "UTF-8", false, false);
    add(encodingMenu, "UTF-8", "UTF-8 avec BOM", true, false);
    for (const auto &[encoding, text] : encodings())
        if (encoding != "UTF-8") add(encodingMenu, encoding, text, encoding.startsWith("UTF-16"), false);
    if (!p->path.isEmpty() && QFileInfo(p->path).isFile()) {
        encodingMenu->addSeparator();
        auto *again = encodingMenu->addMenu("Rouvrir en");
        again->setAttribute(Qt::WA_TranslucentBackground);
        again->setWindowFlag(Qt::FramelessWindowHint);
        for (const auto &[encoding, text] : encodings()) add(again, encoding, text, false, true);
    }
}

void Fude::refreshTabs() {
    for (int k = 0; k < count(); ++k) {
        auto *p = page(k);
        tabs->setTabText(k, (p->document()->isModified() ? QStringLiteral("• ") : QString()) + p->name());
        tabs->setTabToolTip(k, p->path.isEmpty() ? p->name() : QDir::toNativeSeparators(p->path));
    }
}

void Fude::refreshFind() {
    auto *p = current();
    if (!p || find->text().isEmpty()) { findCount->clear(); return; }
    const int n = p->matchCount(), at = p->matchIndex();
    findCount->setText(n == 0 ? QStringLiteral("Aucun résultat")
                       : at ? QStringLiteral("%1 sur %2").arg(at).arg(n)
                            : n == 1 ? QStringLiteral("1 résultat") : QStringLiteral("%1 résultats").arg(n));
    replaceOne->setEnabled(n > 0);
    replaceEvery->setEnabled(n > 0);
}

void Fude::refreshNotice() {
    auto *p = current();
    if (!p || p->conflict == Page::None) { notice->hide(); return; }
    if (p->conflict == Page::Deleted) {
        noticeText->setText("Ce fichier a été supprimé ou déplacé.");
        noticeReload->setText("Enregistrer");
    } else {
        noticeText->setText("Ce fichier a été modifié par un autre programme.");
        noticeReload->setText("Recharger");
    }
    notice->show();
}

void Fude::refresh() {
    if (restored) sessionTimer.start();
    refreshTabs();
    refreshNotice();
    auto *p = current();
    if (!p) return;
    setWindowTitle((p->document()->isModified() ? QStringLiteral("• ") : QString()) + p->name() + QStringLiteral(" — Fude"));
    const QTextCursor c = p->textCursor();
    QString where = QStringLiteral("Ligne %1, colonne %2").arg(c.blockNumber() + 1).arg(c.positionInBlock() + 1);
    if (c.hasSelection()) {
        const int n = c.selectionEnd() - c.selectionStart();
        where += n == 1 ? QStringLiteral(" · 1 caractère sélectionné") : QStringLiteral(" · %1 caractères sélectionnés").arg(n);
    }
    position->setText(where);
    const QFileInfo info(p->path);
    message->setText(!transient.isEmpty() ? transient
                     : !p->path.isEmpty() && info.exists() && !info.isWritable() ? QStringLiteral("Lecture seule") : QString());
    languageButton->setText(p->language());
    eolButton->setText(p->eol == QLatin1String("\r\n") ? QStringLiteral("CRLF") : QStringLiteral("LF"));
    encodingButton->setText(TextIO::label(p->encoding) + (p->bom && p->encoding == "UTF-8" ? QStringLiteral(" (BOM)") : QString()));
    refreshFind();
}

QString Fude::status() const {
    return position->text() + " | " + message->text() + " | " + languageButton->text() + " | " + eolButton->text() + " | " +
           encodingButton->text() + " | " + findCount->text();
}

void Fude::report(const QString &text) {
    transient = text;
    refresh();
    QTimer::singleShot(4000, message, [this, text] { if (transient == text) { transient.clear(); refresh(); } });
}

void Fude::setDark(bool value) {
    dark = value;
    restyle();
    for (int k = 0; k < count(); ++k) page(k)->setDark(dark);
}

void Fude::restyle() {
    // La feuille de style précédente a figé la palette des zones : repartir de celle de l'application.
    setStyleSheet(QString());
    // Les pages (et leur zone d'affichage) gardent la palette posée par Page::setDark.
    auto insidePage = [](QWidget *w) {
        for (; w; w = w->parentWidget()) if (qobject_cast<Page *>(w)) return true;
        return false;
    };
    for (QWidget *w : findChildren<QWidget *>()) if (!insidePage(w)) w->setPalette(QPalette());
    setPalette(QApplication::palette());
    setStyleSheet(fudeStyle(dark));
    const QColor ink(dark ? "#e7eaef" : "#202a38");
    openButton->setIcon(symbol("open", ink));
    newButton->setIcon(symbol("new", ink));
    saveButton->setIcon(symbol("save", ink));
    menuButton->setIcon(symbol("menu", ink));
    findCase->setIcon(symbol("case", ink));
    findPrev->setIcon(symbol("up", ink));
    findNext->setIcon(symbol("down", ink));
    findClose->setIcon(symbol("close", ink));
    for (auto *closer : tabs->findChildren<QToolButton *>("tabClose"))
        closer->setIcon(symbol("close", QColor(dark ? "#8b94a1" : "#6b7685")));
}

void Fude::dragEnterEvent(QDragEnterEvent *event) {
    if (event->mimeData()->hasUrls()) event->acceptProposedAction();
}

void Fude::dropEvent(QDropEvent *event) {
    QStringList files;
    for (const QUrl &url : event->mimeData()->urls())
        if (url.isLocalFile()) files << url.toLocalFile();
    Open(files);
}
