#include "hoshi.h"
#include "applications.h"
#include "clipboard.h"
#include "desktop.h"
#include "hoshicalc.h"
#include "settings.h"
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMimeDatabase>
#include <QStandardPaths>
#include <QUrl>
#include <QtConcurrent>

namespace {
QString fold(QString text) {
    static const QRegularExpression accents("\\p{M}+");
    return text.normalized(QString::NormalizationForm_D).remove(accents).toCaseFolded();
}
// Chaque mot saisi commence un mot de la liste.
bool matches(const QStringList &typed, const QString &words) {
    const QStringList known = fold(words).split(QRegularExpression("[\\s'’-]+"), Qt::SkipEmptyParts);
    for (const auto &t : typed) {
        if (!std::any_of(known.begin(), known.end(), [&](const QString &w) { return w.startsWith(t); })) return false;
    }
    return !typed.isEmpty();
}
struct Page { const char *id, *title, *words; };
const Page pages[] = {
    {"desktop", "Bureau et dock", "bureau dock fond écran papier peint wallpaper apparence thème horloge îlots"},
    {"connections", "Connexions", "connexions réseau wifi wi-fi bluetooth internet ethernet sans fil"},
    {"screens", "Écrans", "écrans écran moniteur résolution échelle affichage"},
    {"input", "Clavier et souris", "clavier souris pavé tactile disposition azerty pointeur"},
    {"sound", "Son", "son audio volume haut-parleur micro casque sortie"},
    {"power", "Énergie", "énergie batterie veille extinction verrouillage performance économie"},
    {"datetime", "Date et heure", "date heure fuseau horloge"},
    {"notifications", "Notifications", "notifications ne pas déranger alertes"},
    {"apps", "Applications par défaut", "applications défaut navigateur courriel ouvrir avec"},
    {"autostart", "Démarrage", "démarrage autostart lancement automatique"},
};
struct Action { const char *id, *title, *words, *glyph; bool confirm; };
const Action actions[] = {
    {"lock", "Verrouiller l’écran", "verrouiller verrou lock écran", "system-lock-screen", false},
    {"suspend", "Mettre en veille", "veille suspendre sleep suspend", "weather-clear-night", false},
    {"logout", "Se déconnecter", "déconnecter déconnexion quitter session logout", "system-log-out", true},
    {"reboot", "Redémarrer", "redémarrer redémarrage reboot restart", "system-reboot", true},
    {"poweroff", "Éteindre", "éteindre arrêter arrêt shutdown poweroff", "system-shutdown", true},
    {"zen", "Zen", "zen paysage", "weather-clear-night", false},
    {"quiet", "Ne pas déranger", "ne pas déranger silence notifications", "notifications-disabled", false},
    {"theme", "Thème", "thème clair sombre dark light nuit jour mode", "preferences-desktop-wallpaper", false},
    {"clipboard", "Presse-papiers", "presse-papiers historique clipboard copier", "edit-paste", false},
    {"grid", "Toutes les applications", "toutes applications grille", "view-app-grid", false},
};
QString icon(const QString &name) {
    return "image://apps/" + QString::fromLatin1(QUrl::toPercentEncoding(name));
}
QList<Hoshi::File> listFiles() {
    QList<Hoshi::File> out;
    const QString home = QDir::homePath();
    QStringList roots;
    for (auto where : {QStandardPaths::DesktopLocation, QStandardPaths::DocumentsLocation, QStandardPaths::DownloadLocation,
                       QStandardPaths::PicturesLocation, QStandardPaths::MusicLocation, QStandardPaths::MoviesLocation}) {
        const QString dir = QStandardPaths::writableLocation(where);
        if (!dir.isEmpty() && dir != home && !roots.contains(dir) && QFileInfo(dir).isDir()) roots << dir;
    }
    constexpr int limit = 40000, deepest = 5;
    std::function<void(const QString &, int)> walk = [&](const QString &dir, int depth) {
        const auto entries = QDir(dir).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot, QDir::NoSort);
        for (const auto &e : entries) {
            if (out.size() >= limit) return;
            if (roots.contains(e.absoluteFilePath()) && depth == 0 && dir == home) continue;  // parcouru à part
            out.append({e.absoluteFilePath(), e.fileName(), fold(e.fileName()),
                        e.lastModified().toMSecsSinceEpoch(), e.isDir()});
            if (e.isDir() && !e.isSymLink() && depth + 1 < deepest && dir != home) walk(e.absoluteFilePath(), depth + 1);
        }
    };
    walk(home, 0);  // dossier personnel : premier niveau seulement (fichiers cachés exclus)
    for (const auto &root : roots) walk(root, 0);
    return out;
}
}

Hoshi::Hoshi(Applications &a, Desktop &d, SessionSettings &s, Clipboard &c)
    : apps(a), desktop(d), settings(s), clipboard(c) {}
Hoshi::~Hoshi() {
    if (scanning) scanning->waitForFinished();
}

QVariantList Hoshi::results() const {
    QVariantList list;
    for (const auto &r : rows) list << r;
    return list;
}

void Hoshi::toggle() { shown ? close() : show({}); }
void Hoshi::show(const QString &text) {
    if (!shown) {
        shown = true;
        emit openChanged();
        scanFiles();
    }
    query(text);
}
void Hoshi::close() {
    if (!shown) return;
    shown = false;
    pending.clear();
    emit openChanged();
}
void Hoshi::query(const QString &text) {
    if (text != typed) pending.clear();
    typed = text;
    rebuild();
}

void Hoshi::scanFiles() {
    if (scanning || (scanned.isValid() && scanned.secsTo(QDateTime::currentDateTime()) < 60)) return;
    scanning = new QFutureWatcher<QList<File>>(this);
    connect(scanning, &QFutureWatcherBase::finished, this, [this] {
        files = scanning->result();
        scanning->deleteLater();
        scanning = nullptr;
        scanned = QDateTime::currentDateTime();
        if (shown) rebuild();
    });
    scanning->setFuture(QtConcurrent::run(listFiles));
}

void Hoshi::rebuild() {
    rows.clear();
    const QString term = typed.trimmed();
    if (!term.isEmpty()) {
        const QStringList words = fold(term).split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (const auto v = hoshi::Calculator::evaluate(term))
            rows << QVariantMap{{"section", "Calcul"}, {"kind", "copy"}, {"title", "= " + hoshi::number(*v)},
                                {"detail", "Entrée pour copier le résultat"}, {"glyph", "edit-copy"}, {"data", hoshi::number(*v)}};
        if (const auto u = hoshi::Units::convert(term))
            rows << QVariantMap{{"section", "Conversion"}, {"kind", "copy"}, {"title", u->text},
                                {"detail", "Entrée pour copier " + hoshi::number(u->value)}, {"glyph", "edit-copy"},
                                {"data", hoshi::number(u->value)}};
        for (const auto &app : apps.match(term, 5)) {
            const auto map = app.toMap();
            rows << QVariantMap{{"section", "Applications"}, {"kind", "app"}, {"title", map["name"]},
                                {"icon", map["icon"]}, {"data", map["id"]}};
        }
        const auto state = QJsonDocument::fromJson(settings.Request(R"({"key":"read"})").toUtf8()).object();
        for (const auto &a : actions) {
            if (term.size() < 2) break;  // une seule lettre : applications seulement
            if (!matches(words, QString::fromUtf8(a.title) + " " + QString::fromUtf8(a.words))) continue;
            QString title = QString::fromUtf8(a.title), detail;
            if (QLatin1String(a.id) == "quiet")
                detail = state["notifications"].toObject()["doNotDisturb"].toBool() ? "Activé · Entrée pour désactiver" : "Entrée pour activer";
            if (QLatin1String(a.id) == "theme")
                title = state["dark"].toBool() ? "Passer au thème clair" : "Passer au thème sombre";
            if (a.confirm) detail = pending == a.id ? "Entrée de nouveau pour confirmer" : "Demande une confirmation";
            rows << QVariantMap{{"section", "Actions"}, {"kind", "action"}, {"title", title}, {"detail", detail},
                                {"glyph", a.glyph}, {"data", a.id}, {"confirm", a.confirm && pending == a.id}};
        }
        for (const auto &p : pages) {
            if (term.size() < 2) break;
            if (!matches(words, QString::fromUtf8(p.title) + " " + QString::fromUtf8(p.words))) continue;
            rows << QVariantMap{{"section", "Réglages"}, {"kind", "settings"}, {"title", QString::fromUtf8(p.title)},
                                {"detail", "Musubi"}, {"glyph", "preferences-system"}, {"data", p.id}};
        }
        if (term.size() >= 2) {
            const QString key = fold(term);
            QList<const File *> found;
            for (const auto &f : files) if (f.key.contains(key)) found << &f;
            std::sort(found.begin(), found.end(), [&](const File *a, const File *b) {
                const bool pa = a->key.startsWith(key), pb = b->key.startsWith(key);
                return pa != pb ? pa : a->modified > b->modified;
            });
            static const QMimeDatabase mimes;
            const QString home = QDir::homePath();
            for (const File *f : found.mid(0, 6)) {
                QString where = QFileInfo(f->path).absolutePath();
                if (where.startsWith(home)) where = "~" + where.mid(home.size());
                const auto type = f->dir ? QString("folder") : mimes.mimeTypeForFile(f->path, QMimeDatabase::MatchExtension).iconName();
                rows << QVariantMap{{"section", "Fichiers"}, {"kind", "file"}, {"title", f->name}, {"detail", where},
                                    {"icon", icon(type)}, {"data", f->path}};
            }
        }
    }
    emit resultsChanged();
}

void Hoshi::activate(int index) {
    if (index < 0 || index >= rows.size()) return;
    const auto row = rows[index];
    const QString kind = row["kind"].toString(), data = row["data"].toString();
    if (kind == "copy") { clipboard.copyText(data); last = "copy:" + data; close(); }
    else if (kind == "app") { close(); apps.start(data); last = "app:" + data; }
    else if (kind == "settings") { close(); settings.openMusubi(data); last = "settings:" + data; }
    else if (kind == "file") {
        last = "file:" + data;
        if (apps.openUri(QUrl::fromLocalFile(data).toString())) close();
        else emit failed("Aucune application pour ouvrir ce fichier");
    } else if (kind == "action") {
        const bool confirm = std::any_of(std::begin(actions), std::end(actions),
                                         [&](const Action &a) { return data == a.id && a.confirm; });
        if (confirm && pending != data) { pending = data; rebuild(); return; }
        pending.clear();
        last = "action:" + data;
        close();
        if (data == "zen") desktop.toggleZen();
        else if (data == "quiet") {
            const auto state = QJsonDocument::fromJson(settings.Request(R"({"key":"read"})").toUtf8()).object();
            const bool on = state["notifications"].toObject()["doNotDisturb"].toBool();
            settings.Request(QString(R"({"key":"doNotDisturb","value":%1})").arg(on ? "false" : "true"));
        } else if (data == "theme") {
            const bool dark = QJsonDocument::fromJson(settings.Request(R"({"key":"read"})").toUtf8()).object()["dark"].toBool();
            settings.Request(QString(R"({"key":"dark","value":%1})").arg(dark ? "false" : "true"));
        } else if (data == "clipboard") clipboard.toggle();
        else if (data == "grid") apps.toggle();
        else desktop.systemAction(data);
    }
}

QString Hoshi::describe() const {
    QJsonArray list;
    for (const auto &r : rows)
        list.append(QJsonObject{{"section", r["section"].toString()}, {"title", r["title"].toString()},
                                {"detail", r["detail"].toString()}});
    return QString::fromUtf8(QJsonDocument(QJsonObject{{"open", shown}, {"text", typed}, {"last", last},
                                                       {"files", int(files.size())}, {"results", list}})
                             .toJson(QJsonDocument::Compact));
}
