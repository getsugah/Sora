#include "page.h"
#include "textio.h"
#include <KSyntaxHighlighting/Definition>
#include <KSyntaxHighlighting/Repository>
#include <KSyntaxHighlighting/SyntaxHighlighter>
#include <KSyntaxHighlighting/Theme>
#include <QFileInfo>
#include <QFontDatabase>
#include <QMimeData>
#include <QMimeDatabase>
#include <QPainter>
#include <QSaveFile>
#include <QTextBlock>
#include <QUrl>

namespace {
constexpr qint64 highlightLimit = 4 * 1024 * 1024;  // au-delà, coloration désactivée (fluidité)
constexpr int matchLimit = 10000;

class Gutter : public QWidget {
public:
    explicit Gutter(Page *page) : QWidget(page), page(page) {}
    QSize sizeHint() const override { return {page->gutterWidth(), 0}; }
protected:
    void paintEvent(QPaintEvent *event) override { page->paintGutter(event); }
private:
    Page *page;
};

QFont editorFont() {
    QFont font(QStringLiteral("JetBrains Mono"));
    if (!QFontDatabase::families().contains(QStringLiteral("JetBrains Mono")))
        font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setStyleHint(QFont::Monospace);
    font.setPointSize(11);
    // Pas de ligatures (« -> » reste deux caractères) : on voit exactement ce qui est tapé.
    font.setFeature(QFont::Tag("calt"), 0);
    font.setFeature(QFont::Tag("liga"), 0);
    return font;
}

QString leadingSpace(const QString &line) {
    int i = 0;
    while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
    return line.left(i);
}
}

Page::Page(KSyntaxHighlighting::Repository *repository, QWidget *parent)
    : QPlainTextEdit(parent), repository(repository),
      highlighter(new KSyntaxHighlighting::SyntaxHighlighter(document())), gutter(new Gutter(this)) {
    setFont(editorFont());
    setFrameShape(QFrame::NoFrame);
    setLineWrapMode(QPlainTextEdit::WidgetWidth);
    setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    setCenterOnScroll(false);
    setTabStopDistance(QFontMetricsF(font()).horizontalAdvance(QLatin1Char(' ')) * 4);
    document()->setDocumentMargin(6);
    research.setSingleShot(true);
    research.setInterval(120);
    connect(&research, &QTimer::timeout, this, [this] { computeMatches(); });
    connect(this, &QPlainTextEdit::blockCountChanged, this, [this] { setViewportMargins(gutterWidth(), 0, 0, 0); });
    connect(this, &QPlainTextEdit::updateRequest, this, [this](const QRect &rect, int dy) {
        if (dy) gutter->scroll(0, dy);
        else gutter->update(0, rect.y(), gutter->width(), rect.height());
    });
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, [this] {
        refreshSelections();
        gutter->update();
        emit searchUpdated();
    });
    connect(document(), &QTextDocument::contentsChanged, this, [this] {
        if (!term.isEmpty()) research.start();
    });
    setViewportMargins(gutterWidth(), 0, 0, 0);
    setDark(true);
    document()->setModified(false);  // la mise en forme initiale ne compte pas comme une modification
}

QString Page::name() const {
    if (!path.isEmpty()) return QFileInfo(path).fileName();
    return untitled > 1 ? QStringLiteral("Sans titre %1").arg(untitled) : QStringLiteral("Sans titre");
}

bool Page::pristine() const {
    return path.isEmpty() && !document()->isModified() && document()->isEmpty();
}

bool Page::load(const QString &file, QString *error, const QByteArray &forcedEncoding) {
    QFile in(file);
    const QFileInfo info(file);
    if (info.isDir()) { if (error) *error = QStringLiteral("C'est un dossier."); return false; }
    if (info.size() > 256LL * 1024 * 1024) {
        if (error) *error = QStringLiteral("Fichier trop volumineux (%1 Mo).").arg(info.size() / (1024 * 1024));
        return false;
    }
    if (!in.open(QIODevice::ReadOnly)) {
        if (error) *error = in.error() == QFileDevice::PermissionsError ? QStringLiteral("Lecture non autorisée.")
                                                                        : in.errorString();
        return false;
    }
    const QByteArray data = in.readAll();
    const TextIO::Loaded loaded = TextIO::decode(data, forcedEncoding);
    if (loaded.binary) { if (error) *error = QStringLiteral("Ce n'est pas un fichier texte."); return false; }
    path = info.absoluteFilePath();
    encoding = loaded.encoding;
    bom = loaded.bom;
    eol = loaded.eol;
    stamp = info.lastModified();
    size = info.size();
    conflict = None;
    // Indentation du fichier : tabulations si elles dominent en début de ligne.
    int tabs = 0, spaces = 0;
    for (const QStringView line : QStringView(loaded.text).split(QLatin1Char('\n'))) {
        if (line.startsWith(QLatin1Char('\t'))) ++tabs;
        else if (line.startsWith(QLatin1String("  "))) ++spaces;
    }
    usesTabs = tabs > spaces;
    // Coloration choisie avant le remplissage : un seul passage du surligneur.
    auto definition = repository->definitionForFileName(path);
    if (!definition.isValid())
        definition = repository->definitionForMimeType(QMimeDatabase().mimeTypeForFileNameAndData(path, data.left(4096)).name());
    highlighter->setDefinition(definition);
    applyHighlighterLimit();
    setPlainText(loaded.text);
    document()->setModified(false);
    return true;
}

bool Page::save(const QString &file, QString *error, bool *lossless, bool force) {
    bool exact = true;
    const QByteArray data = TextIO::encode(toPlainText(), encoding, bom, eol, &exact);
    if (lossless) *lossless = exact;
    if (!exact && !force) return false;
    QSaveFile out(file);
    out.setDirectWriteFallback(true);
    if (!out.open(QIODevice::WriteOnly) || out.write(data) != data.size() || !out.commit()) {
        if (error) *error = out.error() == QFileDevice::PermissionsError || out.errorString().isEmpty()
                                ? QStringLiteral("Écriture non autorisée.") : out.errorString();
        return false;
    }
    const bool renamed = QFileInfo(file).absoluteFilePath() != path;
    path = QFileInfo(file).absoluteFilePath();
    const QFileInfo info(path);
    stamp = info.lastModified();
    size = info.size();
    conflict = None;
    if (renamed && highlighter->definition().name() == QLatin1String("None")) {
        const auto definition = repository->definitionForFileName(path);
        if (definition.isValid()) { highlighter->setDefinition(definition); applyHighlighterLimit(); }
    }
    document()->setModified(false);
    return true;
}

bool Page::changedOnDisk() const {
    if (path.isEmpty()) return false;
    const QFileInfo info(path);
    if (!info.exists()) return true;
    return info.lastModified() != stamp || info.size() != size;
}

void Page::applyHighlighterLimit() {
    // Gros fichiers : pas de coloration, l'édition reste fluide.
    if (document()->characterCount() > highlightLimit || QFileInfo(path).size() > highlightLimit)
        highlighter->setDefinition(KSyntaxHighlighting::Definition());
}

void Page::setLanguage(const QString &definitionName) {
    highlighter->setDefinition(definitionName.isEmpty() ? KSyntaxHighlighting::Definition()
                                                        : repository->definitionForName(definitionName));
    highlighter->rehighlight();
}

QString Page::definitionName() const {
    const auto definition = highlighter->definition();
    return definition.isValid() && definition.name() != QLatin1String("None") ? definition.name() : QString();
}

QString Page::language() const {
    const auto definition = highlighter->definition();
    return definition.isValid() && definition.name() != QLatin1String("None") ? definition.translatedName()
                                                                             : QStringLiteral("Texte brut");
}

void Page::setDark(bool value) {
    dark = value;
    const auto theme = repository->defaultTheme(dark ? KSyntaxHighlighting::Repository::DarkTheme
                                                     : KSyntaxHighlighting::Repository::LightTheme);
    highlighter->setTheme(theme);
    QPalette p = palette();
    // Fond Sora (Kotoba), couleurs de texte du thème de coloration.
    p.setColor(QPalette::Base, QColor(dark ? "#1f232a" : "#fbfcfe"));
    p.setColor(QPalette::Text, QColor(dark ? "#e7eaef" : "#202a38"));
    p.setColor(QPalette::Highlight, QColor(96, 155, 197, dark ? 110 : 90));
    p.setColor(QPalette::HighlightedText, QColor(dark ? "#ffffff" : "#101820"));
    setPalette(p);
    highlighter->rehighlight();
    refreshSelections();
    gutter->update();
}

void Page::setZoom(int points) {
    QFont f = font();
    f.setPointSize(qBound(6, points, 48));
    setFont(f);
    setTabStopDistance(QFontMetricsF(f).horizontalAdvance(QLatin1Char(' ')) * 4);
    setViewportMargins(gutterWidth(), 0, 0, 0);
}

int Page::gutterWidth() const {
    const int digits = qMax(3, int(QString::number(blockCount()).size()));
    return 16 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
}

void Page::resizeEvent(QResizeEvent *event) {
    QPlainTextEdit::resizeEvent(event);
    const QRect r = contentsRect();
    gutter->setGeometry(r.left(), r.top(), gutterWidth(), r.height());
}

void Page::paintGutter(QPaintEvent *event) {
    QPainter painter(gutter);
    painter.fillRect(event->rect(), QColor(dark ? "#1f232a" : "#fbfcfe"));  // fond de l'éditeur (feuille de style de Fude)
    const QColor muted(dark ? "#5d6673" : "#a4adb9"), current(dark ? "#c3c9d2" : "#4a5566");
    QTextBlock block = firstVisibleBlock();
    const int currentBlock = textCursor().blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    painter.setFont(font());
    const int w = gutter->width() - 10;
    while (block.isValid() && top <= event->rect().bottom()) {
        const int height = qRound(blockBoundingRect(block).height());
        if (block.isVisible() && top + height >= event->rect().top()) {
            painter.setPen(block.blockNumber() == currentBlock ? current : muted);
            painter.drawText(0, top, w, fontMetrics().height(), Qt::AlignRight | Qt::AlignVCenter,
                             QString::number(block.blockNumber() + 1));
        }
        top += height;
        block = block.next();
    }
}

void Page::refreshSelections() {
    QList<QTextEdit::ExtraSelection> list;
    QTextEdit::ExtraSelection line;
    line.format.setBackground(QColor(dark ? QColor(255, 255, 255, 10) : QColor(32, 42, 56, 9)));
    line.format.setProperty(QTextFormat::FullWidthSelection, true);
    line.cursor = textCursor();
    line.cursor.clearSelection();
    list << line;
    const QColor found(dark ? QColor(229, 179, 88, 70) : QColor(229, 160, 40, 80));
    for (const QTextCursor &match : matches) {
        QTextEdit::ExtraSelection s;
        s.cursor = match;
        s.format.setBackground(found);
        list << s;
    }
    setExtraSelections(list);
}

void Page::setSearch(const QString &value, bool sensitive) {
    if (value == term && sensitive == caseSensitive) return;
    term = value;
    caseSensitive = sensitive;
    computeMatches();
}

void Page::computeMatches() {
    matches.clear();
    if (!term.isEmpty()) {
        const auto flags = caseSensitive ? QTextDocument::FindCaseSensitively : QTextDocument::FindFlags();
        QTextCursor c(document());
        while (matches.size() < matchLimit) {
            c = document()->find(term, c, flags);
            if (c.isNull()) break;
            matches << c;
        }
    }
    refreshSelections();
    emit searchUpdated();
}

int Page::matchIndex() const {
    const QTextCursor c = textCursor();
    for (int i = 0; i < matches.size(); ++i)
        if (matches[i].selectionStart() == c.selectionStart() && matches[i].selectionEnd() == c.selectionEnd())
            return i + 1;
    return 0;
}

bool Page::find(bool backward) {
    if (term.isEmpty()) return false;
    QTextDocument::FindFlags flags;
    if (caseSensitive) flags |= QTextDocument::FindCaseSensitively;
    if (backward) flags |= QTextDocument::FindBackward;
    QTextCursor from = textCursor();
    // Vers l'arrière depuis une occurrence sélectionnée : partir de son début.
    if (backward && from.hasSelection()) from.setPosition(from.selectionStart());
    QTextCursor hit = document()->find(term, from, flags);
    if (hit.isNull()) {
        QTextCursor wrap(document());
        if (backward) wrap.movePosition(QTextCursor::End);
        hit = document()->find(term, wrap, flags);  // reprise depuis l'autre extrémité
    }
    if (hit.isNull()) return false;
    setTextCursor(hit);
    centerCursor();
    return true;
}

bool Page::replaceCurrent(const QString &with) {
    if (term.isEmpty()) return false;
    if (matchIndex() == 0) return find(false);
    QTextCursor c = textCursor();
    c.insertText(with);
    setTextCursor(c);
    computeMatches();
    find(false);
    return true;
}

int Page::replaceAll(const QString &with) {
    if (term.isEmpty()) return 0;
    const auto flags = caseSensitive ? QTextDocument::FindCaseSensitively : QTextDocument::FindFlags();
    int count = 0;
    QTextCursor edit(document());
    edit.beginEditBlock();  // une seule annulation pour tout le remplacement
    QTextCursor c(document());
    while (true) {
        c = document()->find(term, c, flags);
        if (c.isNull()) break;
        c.insertText(with);
        ++count;
    }
    edit.endEditBlock();
    computeMatches();
    return count;
}

void Page::goToLine(int line, int column) {
    const QTextBlock block = document()->findBlockByNumber(qBound(0, line - 1, blockCount() - 1));
    QTextCursor c(block);
    c.movePosition(QTextCursor::Right, QTextCursor::MoveAnchor, qBound(0, column - 1, block.length() - 1));
    setTextCursor(c);
    centerCursor();
}

void Page::indentSelection(bool outdent) {
    QTextCursor c = textCursor();
    const int start = c.selectionStart(), end = c.selectionEnd();
    QTextBlock first = document()->findBlock(start);
    QTextBlock last = document()->findBlock(end);
    // Sélection qui se termine en début de ligne : cette ligne n'est pas concernée.
    if (last != first && end == last.position()) last = last.previous();
    const QString unit = usesTabs ? QStringLiteral("\t") : QStringLiteral("    ");
    c.beginEditBlock();
    for (QTextBlock b = first; b.isValid(); b = b.next()) {
        QTextCursor at(b);
        if (outdent) {
            const QString text = b.text();
            int remove = 0;
            if (text.startsWith(QLatin1Char('\t'))) remove = 1;
            else while (remove < 4 && remove < text.size() && text[remove] == ' ') ++remove;
            at.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, remove);
            at.removeSelectedText();
        } else if (!b.text().isEmpty()) {
            at.insertText(unit);
        }
        if (b == last) break;
    }
    c.endEditBlock();
    // Lignes entières sélectionnées après l'opération.
    QTextCursor sel(first);
    sel.setPosition(last.position() + last.length() - 1, QTextCursor::KeepAnchor);
    setTextCursor(sel);
}

void Page::keyPressEvent(QKeyEvent *event) {
    const auto mods = event->modifiers() & ~Qt::KeypadModifier;
    QTextCursor c = textCursor();
    if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) && !(mods & ~Qt::ShiftModifier)) {
        // Nouvelle ligne avec l'indentation de la ligne courante.
        const QString indent = leadingSpace(c.block().text().left(c.positionInBlock()));
        c.beginEditBlock();
        c.insertText(QStringLiteral("\n") + indent);
        c.endEditBlock();
        setTextCursor(c);
        ensureCursorVisible();
        return;
    }
    if (event->key() == Qt::Key_Tab && mods == Qt::NoModifier) {
        if (c.hasSelection() && document()->findBlock(c.selectionStart()) != document()->findBlock(c.selectionEnd())) {
            indentSelection(false);
        } else if (usesTabs) {
            c.insertText(QStringLiteral("\t"));
        } else {
            const int column = c.positionInBlock();
            c.insertText(QString(4 - column % 4, QLatin1Char(' ')));
        }
        return;
    }
    if (event->key() == Qt::Key_Backtab) { indentSelection(true); return; }
    if (event->key() == Qt::Key_Home && !(mods & ~Qt::ShiftModifier)) {
        // Début intelligent : premier caractère non blanc, puis colonne 0.
        const int first = leadingSpace(c.block().text()).size();
        const int target = c.positionInBlock() == first ? 0 : first;
        c.setPosition(c.block().position() + target, mods & Qt::ShiftModifier ? QTextCursor::KeepAnchor : QTextCursor::MoveAnchor);
        setTextCursor(c);
        return;
    }
    QPlainTextEdit::keyPressEvent(event);
}

void Page::dragEnterEvent(QDragEnterEvent *event) {
    if (event->mimeData()->hasUrls()) { event->acceptProposedAction(); return; }
    QPlainTextEdit::dragEnterEvent(event);
}

void Page::dropEvent(QDropEvent *event) {
    if (event->mimeData()->hasUrls()) {
        QStringList files;
        for (const QUrl &url : event->mimeData()->urls())
            if (url.isLocalFile()) files << url.toLocalFile();
        event->acceptProposedAction();
        if (!files.isEmpty()) emit filesDropped(files);
        return;
    }
    QPlainTextEdit::dropEvent(event);
}
