#pragma once
// Fude : une page = un document ouvert (onglet). Éditeur QPlainTextEdit avec
// numéros de ligne, ligne courante, indentation automatique, coloration
// KSyntaxHighlighting et surlignage des résultats de recherche.
#include <QDateTime>
#include <QPlainTextEdit>
#include <QTimer>

namespace KSyntaxHighlighting { class Repository; class SyntaxHighlighter; class Definition; }

class Page : public QPlainTextEdit {
    Q_OBJECT
public:
    enum Conflict { None, Changed, Deleted };

    Page(KSyntaxHighlighting::Repository *repository, QWidget *parent = nullptr);

    // Fichier ; chemin vide = document « Sans titre ».
    QString path;
    QByteArray encoding = "UTF-8";
    bool bom = false;
    QString eol = QStringLiteral("\n");
    int untitled = 0;            // numéro de « Sans titre N »
    Conflict conflict = None;    // modifié ou supprimé hors de Fude

    bool load(const QString &file, QString *error, const QByteArray &forcedEncoding = {});
    // lossless : faux si l'encodage ne peut pas représenter tout le texte (rien n'est écrit).
    bool save(const QString &file, QString *error, bool *lossless = nullptr, bool force = false);
    // Le fichier sur le disque n'est plus celui que Fude a lu ou écrit.
    bool changedOnDisk() const;
    QString name() const;
    bool pristine() const;       // « Sans titre » vide et jamais modifié

    void setDark(bool dark);
    void setZoom(int points);
    void setLanguage(const QString &definitionName);
    QString language() const;     // nom affiché, « Texte brut » sans coloration
    QString definitionName() const;
    bool usesTabs = false;

    // Recherche : surlignage de toutes les occurrences, déplacement entre elles.
    void setSearch(const QString &term, bool caseSensitive);
    int matchCount() const { return matches.size(); }
    int matchIndex() const;       // 1-based, 0 si le curseur n'est pas sur une occurrence
    bool find(bool backward);
    bool replaceCurrent(const QString &with);
    int replaceAll(const QString &with);
    void goToLine(int line, int column = 1);

    int gutterWidth() const;
    void paintGutter(QPaintEvent *event);

signals:
    void searchUpdated();
    void filesDropped(const QStringList &paths);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    void refreshSelections();
    void computeMatches();
    void indentSelection(bool outdent);
    void applyHighlighterLimit();

    KSyntaxHighlighting::Repository *repository;
    KSyntaxHighlighting::SyntaxHighlighter *highlighter;
    QWidget *gutter;
    bool dark = true;
    QString term;
    bool caseSensitive = false;
    QList<QTextCursor> matches;
    QTimer research;
    QDateTime stamp;
    qint64 size = -1;
};
