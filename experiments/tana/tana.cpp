#include <gio/gdesktopappinfo.h>
#include "tana.h"
#include "flatpakapps.h"
#include "sources.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QLocale>
#include <QProcess>
#include <QStandardPaths>
#include <QTime>
#include <QUrl>
#include <QtConcurrentRun>

namespace {
QString size(qint64 bytes) { return QLocale(QLocale::French).formattedDataSize(bytes, bytes >= 10'000'000'000 ? 0 : 1, QLocale::DataSizeSIFormat); }

template <typename T, typename F> void later(QObject *context, std::function<T()> work, F done) {
    auto *watcher = new QFutureWatcher<T>(context);
    QObject::connect(watcher, &QFutureWatcher<T>::finished, context, [watcher, done] {
        done(watcher->result());
        watcher->deleteLater();
    });
    watcher->setFuture(QtConcurrent::run(work));
}

struct AppImageEntry { QString file, name, icon, path; qint64 size = 0; };
QList<AppImageEntry> appImages() {
    QList<AppImageEntry> out;
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/applications";
    for (const auto &info : QDir(dir).entryInfoList({"*.desktop"}, QDir::Files)) {
        QFile f(info.filePath());
        if (!f.open(QIODevice::ReadOnly)) continue;
        AppImageEntry e;
        e.file = info.filePath();
        for (const auto &line : QString::fromUtf8(f.readAll()).split('\n')) {
            if (line.startsWith("Name=")) e.name = line.mid(5);
            else if (line.startsWith("Icon=")) e.icon = line.mid(5);
            else if (line.startsWith("X-AppImage-Path=")) e.path = line.mid(16);
        }
        if (e.path.isEmpty()) continue;
        e.size = QFileInfo(e.path).size();
        if (e.icon.startsWith('/')) e.icon = QUrl::fromLocalFile(e.icon).toString();
        else if (!e.icon.isEmpty()) e.icon = "image://theme/" + e.icon;
        out << e;
    }
    return out;
}

QString plural(int n, const QString &one, const QString &many) { return QString::number(n) + " " + (n > 1 ? many : one); }
} // namespace

Tana::Tana(QObject *parent) : QObject(parent) {}

const Catalog::App *Tana::app(const QString &id) const {
    const auto it = data.index.constFind(id);
    return it == data.index.cend() ? nullptr : &data.apps[*it];
}

void Tana::start() {
    bool enabled = false;
    flathubEnabled = Flatpak::hasRemote("flathub", &enabled) && enabled;
    reloadSources();
    later<Catalog::Data>(this, [] { return Catalog::load(); }, [this](Catalog::Data loaded) {
        data = std::move(loaded);
        loadError = data.apps.isEmpty() ? (data.error.isEmpty() ? QString("Catalogue vide : aucune source n'a de fiches d'applications.") : data.error) : QString();
        refreshState([this] {
            loading = false;
            reloadSources();   // « Installé » des dépôts d'éditeurs : paquets connus seulement maintenant
            Q_EMIT catalogChanged();
            Q_EMIT ready();
            const auto last = settings.value("lastCheck").toDateTime();
            checkUpdates(!last.isValid() || last.secsTo(QDateTime::currentDateTime()) > 3600);
        });
    });
}

// ----- État installé -----
void Tana::refreshState(std::function<void()> then) {
    struct State { QHash<QString, QString> debian; QHash<QString, qint64> sizes; QList<Flatpak::Installed> flatpak; };
    later<State>(this, [] {
        State s;
        s.debian = Debian::installedPackages();
        QProcess p;
        p.start("dpkg-query", {"-W", "-f=${Package}\t${Installed-Size}\n"});
        if (p.waitForFinished(20000))
            for (const auto &line : QString::fromUtf8(p.readAllStandardOutput()).split('\n'))
                if (const auto f = line.split('\t'); f.size() == 2) s.sizes.insert(f[0], f[1].toLongLong() * 1024);
        s.flatpak = Flatpak::installed();
        return s;
    }, [this, then](State s) {
        debianInstalled = s.debian;
        debianSizes = s.sizes;
        QSet<QString> refs;
        QHash<QString, qint64> flatpakSizes;
        for (const auto &f : s.flatpak) { refs.insert(f.ref); flatpakSizes.insert(f.ref, f.size); }
        Catalog::markInstalled(data, debianInstalled, refs);
        // Applications Flatpak installées absentes du catalogue (Flathub désactivé, autre dépôt).
        installedList.clear();
        qint64 total = 0;
        QSet<QString> listed;
        for (const auto &a : data.apps) {
            for (const auto &o : a.offers) {
                if (!o.installed) continue;
                qint64 bytes = 0;
                if (o.origin == "flathub") bytes = flatpakSizes.value(o.ref);
                else for (const auto &p : o.packages) bytes += debianSizes.value(p);
                total += bytes;
                if (o.origin == "flathub") listed.insert(o.ref);
                auto row = Catalog::summary(a, flathubEnabled);
                row.insert({{"origin", o.origin}, {"size", size(bytes)}, {"bytes", bytes}, {"key", a.id + "|" + o.origin}});
                installedList << row;
            }
        }
        for (const auto &f : s.flatpak) {
            if (listed.contains(f.ref)) continue;
            total += f.size;
            installedList << QVariantMap{{"id", "flatpak:" + f.ref}, {"name", f.name.isEmpty() ? f.id : f.name},
                                         {"summary", f.origin == "flathub" ? QString("Flathub") : "Dépôt « " + f.origin + " »"},
                                         {"icon", QString()}, {"installed", true}, {"origin", "flathub"}, {"size", size(f.size)},
                                         {"bytes", f.size}, {"key", f.ref}, {"ref", f.ref}};
        }
        for (const auto &e : appImages()) {
            total += e.size;
            installedList << QVariantMap{{"id", "appimage:" + e.file}, {"name", e.name}, {"summary", "Ajoutée depuis Hako · ~/Applications"},
                                         {"icon", e.icon}, {"installed", true}, {"origin", "appimage"}, {"size", size(e.size)},
                                         {"bytes", e.size}, {"key", e.file}};
        }
        std::sort(installedList.begin(), installedList.end(), [](const QVariant &a, const QVariant &b) {
            return a.toMap()["name"].toString().localeAwareCompare(b.toMap()["name"].toString()) < 0;
        });
        installedSummary = plural(int(installedList.size()), "application", "applications") + " · " + size(total);
        Q_EMIT installedChanged();
        if (!current.isEmpty() && !current["id"].toString().contains(':')) openApp(current["id"].toString());
        Q_EMIT catalogChanged();
        if (then) then();
    });
}

// ----- Listes -----
QVariantList Tana::featured() const {
    QList<const Catalog::App *> list;
    for (const auto &a : data.apps) if (a.rank && Catalog::recommended(a, flathubEnabled).size()) list << &a;
    std::sort(list.begin(), list.end(), [](auto x, auto y) { return x->rank < y->rank; });
    QVariantList out;
    for (const auto *a : list) { out << Catalog::summary(*a, flathubEnabled); if (out.size() == 9) break; }
    return out;
}

QVariantList Tana::recent() const {
    // Applications mises en avant ou vérifiées, classées par date de leur dernière version.
    QList<const Catalog::App *> list;
    const auto limit = QDateTime::currentDateTime().addDays(-120);
    for (const auto &a : data.apps)
        if (a.rank && a.released.isValid() && a.released > limit && a.released <= QDateTime::currentDateTime().addDays(1)
            && Catalog::recommended(a, flathubEnabled).size() && !a.screenshots.isEmpty())
            list << &a;
    std::sort(list.begin(), list.end(), [](auto x, auto y) { return x->released > y->released; });
    QVariantList out;
    for (const auto *a : list) {
        auto row = Catalog::summary(*a, flathubEnabled);
        const auto *o = a->offer("flathub");
        row.insert("version", o ? o->version : QString());
        out << row;
        if (out.size() == 8) break;
    }
    return out;
}

QVariantList Tana::categories() const {
    QVariantList out;
    for (const auto &c : Catalog::categories()) {
        QStringList filters;
        for (const auto &f : c.filters) filters << f.first;
        out << QVariantMap{{"key", c.key}, {"title", c.title}, {"glyph", c.glyph}, {"tint", c.tint}, {"subtitle", c.subtitle}, {"filters", filters}};
    }
    return out;
}

// Clé « origin:… » : même page que les rubriques, filtrée par rubrique.
QVariantList Tana::origins() const {
    struct Source { QString key, title, glyph, tint, subtitle; };
    static const QList<Source> known{
        {"sora", "Sora", "star", "#5f95c4", "Dépôt Sora, sur le réseau local"},
        {"flathub", "Flathub", "network", "#5578b8", "Applications isolées du système"},
        {"debian", "Debian", "tool", "#b04a6c", "Applications intégrées au système"}};
    QVariantList out;
    for (const auto &s : known) {
        if (s.key == "flathub" && !flathubEnabled) continue;
        if (std::none_of(data.apps.cbegin(), data.apps.cend(), [&](const auto &a) { return a.offer(s.key); })) continue;
        QStringList filters;
        for (const auto &c : Catalog::categories())
            if (std::any_of(data.apps.cbegin(), data.apps.cend(), [&](const auto &a) { return Catalog::inOrigin(a, s.key, c.title); }))
                filters << c.title;
        out << QVariantMap{{"key", "origin:" + s.key}, {"title", s.title}, {"glyph", s.glyph}, {"tint", s.tint},
                           {"subtitle", s.subtitle}, {"filters", filters}};
    }
    return out;
}

QVariantList Tana::category(const QString &key, const QString &filter) const {
    const QString origin = key.startsWith("origin:") ? key.mid(7) : QString();
    const Catalog::Category *category = nullptr;
    for (const auto &c : Catalog::categories()) if (c.key == key) category = &c;
    if (!category && origin.isEmpty()) return {};
    QList<const Catalog::App *> list;
    for (const auto &a : data.apps)
        if ((category ? Catalog::inCategory(a, *category, filter) : Catalog::inOrigin(a, origin, filter)) && Catalog::recommended(a, flathubEnabled).size()) list << &a;
    std::sort(list.begin(), list.end(), [](auto x, auto y) {
        if ((x->rank > 0) != (y->rank > 0)) return x->rank > 0;
        if (x->rank && y->rank) return x->rank < y->rank;
        if (x->verified != y->verified) return x->verified;
        if (x->screenshots.isEmpty() != y->screenshots.isEmpty()) return !x->screenshots.isEmpty();
        return x->name.localeAwareCompare(y->name) < 0;
    });
    QVariantList out;
    for (const auto *a : list) out << Catalog::summary(*a, flathubEnabled);
    return out;
}

QVariantList Tana::search(const QString &text) const {
    QVariantList out;
    for (int i : Catalog::search(data, text)) {
        if (!Catalog::recommended(data.apps[i], flathubEnabled).size()) continue;
        out << Catalog::summary(data.apps[i], flathubEnabled);
        if (out.size() == 120) break;
    }
    return out;
}

// ----- Fiche -----
void Tana::openApp(const QString &id) {
    if (id.startsWith("appimage:") || id.startsWith("flatpak:")) {
        for (const auto &row : installedList) if (row.toMap()["id"] == id) current = row.toMap();
        permissions.clear();
        Q_EMIT currentChanged();
        return;
    }
    const auto *a = app(id);
    if (!a) return;
    const bool same = current.value("id") == id;
    current = Catalog::details(*a, flathubEnabled);
    current.insert("recommended", Catalog::recommended(*a, flathubEnabled));
    if (!same) { permissions.clear(); permissionsLoading = false; }
    Q_EMIT currentChanged();
    // Versions Debian demandées à APT.
    if (const auto *o = a->packaged(); o && !o->installed) {
        debian.candidates(o->packages, [this, id, packages = o->packages, origin = o->origin](QHash<QString, QString> versions) {
            if (current.value("id") != id) return;
            auto offers = current["offers"].toList();
            for (auto &v : offers) {
                auto m = v.toMap();
                if (m["origin"] == origin) { m["version"] = versions.value(packages.first()); v = m; }
            }
            current["offers"] = offers;
            Q_EMIT currentChanged();
        });
    }
    if (!same) loadPermissions();
}

void Tana::loadPermissions() {
    const auto *a = app(current.value("id").toString());
    const auto *o = a ? a->offer("flathub") : nullptr;
    if (!o || (!flathubEnabled && !o->installed)) return;
    permissionsLoading = true;
    Q_EMIT currentChanged();
    const QString id = a->id, remote = o->remote, ref = o->ref;
    const bool installed = o->installed;
    later<QVariantList>(this, [remote, ref, installed] { return Flatpak::permissions(remote, ref, installed); },
                        [this, id](QVariantList list) {
        if (current.value("id") != id) return;
        permissions = list;
        permissionsLoading = false;
        Q_EMIT currentChanged();
    });
}

void Tana::setPermission(const QString &key, bool granted) {
    const QString id = current.value("id").toString();
    const QString error = Flatpak::setPermission(id, key, granted);
    if (!error.isEmpty()) Q_EMIT notice("Réglage impossible : " + error, true);
    loadPermissions();
}

// ----- Opérations en file -----
QVariantList Tana::jobList() const {
    QVariantList out;
    for (const auto &j : queue)
        out << QVariantMap{{"id", j.id}, {"appId", j.appId}, {"title", j.title}, {"detail", j.running ? j.detail : QString("En attente")},
                           {"progress", j.running && j.percent >= 0 ? j.percent / 100.0 : -1.0}, {"waiting", !j.running}};
    return out;
}

bool Tana::busy(const QString &appId) const {
    for (const auto &j : queue) if (j.appId == appId) return true;
    return false;
}

int Tana::enqueue(const QString &appId, const QString &title, std::function<void(Job &)> run) {
    Job job;
    job.id = ++lastJob;
    job.appId = appId;
    job.title = title;
    job.detail = "Préparation";
    job.run = std::move(run);
    queue << job;
    Q_EMIT jobsChanged();
    next();
    return job.id;
}

void Tana::next() {
    if (queue.isEmpty() || queue.first().running) return;
    Job &job = queue.first();
    job.running = true;
    Q_EMIT jobsChanged();
    job.run(job);
}

void Tana::progress(int id, int percent, const QString &detail) {
    for (auto &j : queue)
        if (j.id == id) {
            j.percent = percent;
            if (!detail.isEmpty()) j.detail = detail + (percent >= 0 ? QString(" · %1 %").arg(percent) : QString());
            Q_EMIT jobsChanged();
        }
}

void Tana::finish(int id, const QString &error, const QString &success) {
    for (int i = 0; i < queue.size(); ++i) {
        if (queue[i].id != id) continue;
        queue.removeAt(i);
        Q_EMIT jobsChanged();
        if (error == "Annulé.") Q_EMIT notice("Opération annulée.", false);
        else if (!error.isEmpty()) Q_EMIT notice(error, true);
        else if (!success.isEmpty()) Q_EMIT notice(success, false);
        refreshState();
        next();
        return;
    }
}

void Tana::cancel(int id) {
    for (int i = 0; i < queue.size(); ++i) {
        if (queue[i].id != id) continue;
        if (!queue[i].running) { queue.removeAt(i); Q_EMIT jobsChanged(); return; }
        queue[i].cancel->store(true);
        if (queue[i].debian) queue[i].debian->cancel();
        queue[i].detail = "Annulation…";
        Q_EMIT jobsChanged();
    }
}

void Tana::install(const QString &id, const QString &origin) {
    const auto *a = app(id);
    if (!a || busy(id)) return;
    const auto *o = a->offer(origin);
    if (!o) return;
    const QString name = a->name;
    const Catalog::Offer offer = *o;
    enqueue(id, "Installation de « " + name + " »" + (origin == "flathub" ? " (Flathub)" : origin == "sora" ? " (Sora)" : " (Debian)"), [this, offer, name](Job &job) {
        const int jid = job.id;
        const QString done = "« " + name + " » est installée.";
        if (offer.origin == "flathub") {
            auto cancel = job.cancel;
            later<QString>(this, [this, offer, jid, cancel] {
                return Flatpak::install(offer.remote, offer.ref, [this, jid](int p, const QString &s) {
                    QMetaObject::invokeMethod(this, [this, jid, p, s] { progress(jid, p, s); }, Qt::QueuedConnection);
                }, cancel.get());
            }, [this, jid, done](QString error) { finish(jid, error, done); });
        } else {
            job.debian = debian.install(offer.packages, [this, jid](int p, const QString &s) { progress(jid, p, s); },
                                        [this, jid, done](const QString &error) { finish(jid, error, done); });
        }
    });
}

void Tana::remove(const QString &id, const QString &origin) {
    if (busy(id)) return;
    if (id.startsWith("appimage:")) {
        const QString file = id.mid(9);
        for (const auto &e : appImages()) {
            if (e.file != file) continue;
            QFile::moveToTrash(e.path);
            if (e.icon.startsWith("file://")) QFile::remove(QUrl(e.icon).toLocalFile());
            QFile::remove(e.file);
            Q_EMIT notice("« " + e.name + " » est retirée (le fichier est dans la corbeille).", false);
        }
        refreshState();
        return;
    }
    QString name, ref;
    QStringList packages;
    if (id.startsWith("flatpak:")) { ref = id.mid(8); name = ref.section('/', 1, 1); }
    else {
        const auto *a = app(id);
        const auto *o = a ? a->offer(origin) : nullptr;
        if (!o) return;
        name = a->name; ref = o->ref; packages = o->packages;
    }
    enqueue(id, "Désinstallation de « " + name + " »", [this, ref, packages, name](Job &job) {
        const int jid = job.id;
        const QString done = "« " + name + " » est désinstallée.";
        if (!ref.isEmpty()) {
            auto cancel = job.cancel;
            later<QString>(this, [this, ref, jid, cancel] {
                return Flatpak::uninstall(ref, [this, jid](int p, const QString &s) {
                    QMetaObject::invokeMethod(this, [this, jid, p, s] { progress(jid, p, s); }, Qt::QueuedConnection);
                }, cancel.get());
            }, [this, jid, done](QString error) { finish(jid, error, done); });
        } else {
            job.debian = debian.remove(packages, [this, jid](int p, const QString &s) { progress(jid, p, s); },
                                       [this, jid, done](const QString &error) { finish(jid, error, done); });
        }
    });
}

bool Tana::launch(const QString &id) {
    QString desktop;
    if (id.startsWith("appimage:")) {
        desktop = QFileInfo(id.mid(9)).fileName();
    } else if (id.startsWith("flatpak:")) {
        desktop = id.mid(8).section('/', 1, 1) + ".desktop";
    } else if (const auto *a = app(id)) {
        const auto *f = a->offer("flathub");
        desktop = f && f->installed ? f->ref.section('/', 1, 1) + ".desktop" : a->desktop;
        if (desktop.isEmpty()) desktop = a->id + ".desktop";
    }
    GDesktopAppInfo *info = g_desktop_app_info_new(desktop.toUtf8().constData());
    if (!info) { Q_EMIT notice("Lancement impossible : application introuvable dans le menu.", true); return false; }
    GAppLaunchContext *context = g_app_launch_context_new();
    g_app_launch_context_unsetenv(context, "QT_WAYLAND_SHELL_INTEGRATION");
    GError *error = nullptr;
    const bool ok = g_app_info_launch(G_APP_INFO(info), nullptr, context, &error);
    if (!ok) Q_EMIT notice("Lancement impossible : " + QString::fromUtf8(error ? error->message : ""), true);
    g_clear_error(&error);
    g_object_unref(context);
    g_object_unref(info);
    return ok;
}

// ----- Mises à jour -----
void Tana::checkUpdates(bool refresh) {
    if (checking) return;
    checking = true;
    Q_EMIT updatesChanged();
    struct Result { QList<Debian::Update> debian; QList<Flatpak::Update> flatpak; QString error; int pending = 2; };
    auto result = std::make_shared<Result>();
    auto complete = [this, result] {
        if (--result->pending) return;
        checking = false;
        settings.setValue("lastCheck", QDateTime::currentDateTime());
        updateRows.clear();
        debianUpdateIds.clear();
        updateCount = securityCount = 0;
        qint64 total = 0;
        // Paquets Debian appartenant à une application installée : une ligne chacune.
        QHash<QString, const Catalog::App *> owner;
        for (const auto &a : data.apps)
            if (const auto *o = a.packaged(); o && o->installed) for (const auto &p : o->packages) owner.insert(p, &a);
        QList<Debian::Update> system;
        QSet<QString> appRows;
        for (const auto &u : result->debian) {
            debianUpdateIds << u.id;
            total += u.size;
            const auto *a = owner.value(u.name);
            if (!a) { system << u; continue; }
            if (appRows.contains(a->id)) continue;
            appRows.insert(a->id);
            updateRows << QVariantMap{{"name", a->name}, {"icon", a->icon}, {"detail", u.version}, {"origin", a->packaged()->origin},
                                      {"security", u.security}, {"size", u.size ? size(u.size) : QString()}};
            ++updateCount;
            securityCount += u.security;
        }
        if (!system.isEmpty()) {
            QStringList names;
            bool security = false;
            qint64 bytes = 0;
            bool kernel = false;
            for (const auto &u : system) {
                if (names.size() < 3) names << u.name;
                security = security || u.security;
                bytes += u.size;
                kernel = kernel || u.name.startsWith("linux-image");
            }
            QString detail = names.join(", ");
            if (system.size() > 3) detail += QString(" et %1").arg(plural(int(system.size()) - 3, "autre paquet", "autres paquets"));
            if (kernel) detail += " · Redémarrage conseillé après installation";
            updateRows.prepend(QVariantMap{{"name", "Système Debian"}, {"icon", QString()}, {"letter", "D"}, {"tint", "#a33f5c"},
                                           {"detail", detail}, {"origin", "debian"}, {"security", security},
                                           {"size", bytes ? size(bytes) : QString()}});
            ++updateCount;
            securityCount += security;
        }
        QList<Flatpak::Update> runtimes;
        for (const auto &u : result->flatpak) {
            total += u.download;
            if (u.runtime) { runtimes << u; continue; }
            const auto *a = app(u.id);
            updateRows << QVariantMap{{"name", a ? a->name : u.name}, {"icon", a ? a->icon : QString()}, {"detail", "Nouvelle version"},
                                      {"origin", "flathub"}, {"security", false}, {"size", u.download ? size(u.download) : QString()}};
            ++updateCount;
        }
        if (!runtimes.isEmpty()) {
            qint64 bytes = 0;
            for (const auto &u : runtimes) bytes += u.download;
            updateRows << QVariantMap{{"name", "Bibliothèques Flatpak"}, {"icon", QString()}, {"letter", "F"}, {"tint", "#5f7f6c"},
                                      {"detail", plural(int(runtimes.size()), "élément partagé", "éléments partagés") + " entre applications"},
                                      {"origin", "flathub"}, {"security", false}, {"size", bytes ? size(bytes) : QString()}};
            ++updateCount;
        }
        updateSummary = updateCount ? plural(updateCount, "mise à jour", "mises à jour") + (total ? " · " + size(total) + " à télécharger" : QString())
                                    : QString("Tout est à jour");
        updateSummary += " · vérifié à " + QTime::currentTime().toString("HH:mm");
        if (!result->error.isEmpty() && !updateCount) updateSummary = result->error;
        Q_EMIT updatesChanged();
    };
    debian.updates(refresh, [result, complete](QList<Debian::Update> list, QString error) {
        result->debian = list;
        if (!error.isEmpty()) result->error = error;
        complete();
    });
    later<QList<Flatpak::Update>>(this, [] { return Flatpak::updates(); }, [result, complete](QList<Flatpak::Update> list) {
        result->flatpak = list;
        complete();
    });
}

void Tana::updateAll() {
    if (busy("updates") || !updateCount) return;
    const QStringList ids = debianUpdateIds;
    enqueue("updates", "Mises à jour", [this, ids](Job &job) {
        const int jid = job.id;
        auto cancel = job.cancel;
        auto flatpakPart = [this, jid, cancel](QString debianError) {
            later<QString>(this, [this, jid, cancel] {
                return Flatpak::updateAll([this, jid](int p, const QString &s) {
                    QMetaObject::invokeMethod(this, [this, jid, p, s] { progress(jid, 50 + p / 2, s); }, Qt::QueuedConnection);
                }, cancel.get());
            }, [this, jid, debianError](QString error) {
                const QString message = !debianError.isEmpty() ? debianError : error;
                finish(jid, message, restartNeeded ? "Mises à jour installées. Redémarrez quand vous le souhaitez."
                                                   : QString("Mises à jour installées."));
                checkUpdates(false);
            });
        };
        if (ids.isEmpty()) return flatpakPart({});
        job.debian = debian.updateAll(ids, [this, jid](int p, const QString &s) { progress(jid, p >= 0 ? p / 2 : -1, s); },
                                      [this, jid, flatpakPart](const QString &error) {
            for (const auto &j : queue) if (j.id == jid && j.debian && j.debian->restart) restartNeeded = true;
            if (error == "Annulé.") return finish(jid, error);
            flatpakPart(error);
        });
        connect(job.debian, &QObject::destroyed, this, [] {});
    });
}

void Tana::backgroundCheck(std::function<void(int, int)> done) {
    struct Result { int count = 0, security = 0, pending = 2; };
    auto r = std::make_shared<Result>();
    auto complete = [r, done] { if (!--r->pending) done(r->count, r->security); };
    debian.updates(true, [r, complete](QList<Debian::Update> list, QString) {
        r->count += int(list.size());
        for (const auto &u : list) r->security += u.security;
        complete();
    });
    const bool automatic = settings.value("flathubAuto", false).toBool();
    later<int>(this, [automatic] {
        const auto list = Flatpak::updates();
        if (automatic && !list.isEmpty()) { Flatpak::updateAll({}, nullptr); return 0; }
        int apps = 0;
        for (const auto &u : list) apps += !u.runtime;
        return apps;
    }, [r, complete](int n) { r->count += n; complete(); });
}

// ----- Sources -----
void Tana::reloadSources() {
    const auto s = Sources::read();
    QVariantList repos, custom;
    for (const auto &r : s.repos) {
        bool installed = !r.packages.isEmpty();
        for (const auto &p : r.packages) installed = installed && debianInstalled.contains(p);
        repos << QVariantMap{{"name", r.name}, {"title", r.title}, {"detail", r.detail}, {"enabled", r.enabled},
                             {"managed", r.managed}, {"software", !r.packages.isEmpty()}, {"installed", installed}};
    }
    for (const auto &c : s.custom)
        custom << QVariantMap{{"file", c.file}, {"uri", c.uri}, {"suite", c.suite},
                              {"removable", c.file.startsWith("/etc/apt/sources.list.d/")}};
    sourceState = {{"codename", s.codename}, {"backports", s.backports}, {"securityAuto", s.securityAuto},
                   {"notify", settings.value("notify", true).toBool()}, {"flathubAuto", settings.value("flathubAuto", false).toBool()},
                   {"repos", repos}, {"custom", custom}};
    Q_EMIT sourcesChanged();
}

void Tana::sourceChange(std::function<QString()> change, bool refreshApt) {
    if (sourcesBusy) return;
    sourcesBusy = true;
    Q_EMIT sourcesChanged();
    later<QString>(this, change, [this, refreshApt](QString error) {
        if (!error.isEmpty()) {
            sourcesBusy = false;
            reloadSources();
            Q_EMIT notice(error, true);
            return;
        }
        reloadSources();
        if (!refreshApt) { sourcesBusy = false; Q_EMIT sourcesChanged(); return; }
        // Listes APT relues (et fiches AppStream de Debian), puis catalogue rechargé.
        debian.updates(true, [this](QList<Debian::Update>, QString refreshError) {
            if (!refreshError.isEmpty()) {
                sourcesBusy = false;
                reloadSources();
                Q_EMIT notice(refreshError, true);
                return;
            }
            later<Catalog::Data>(this, [] { return Catalog::load(); }, [this](Catalog::Data loaded) {
                if (!loaded.apps.isEmpty()) data = std::move(loaded);
                sourcesBusy = false;
                refreshState([this] { reloadSources(); checkUpdates(false); });
            });
        });
    });
}

void Tana::setFlathub(bool on) {
    if (sourcesBusy) return;
    sourcesBusy = true;
    Q_EMIT sourcesChanged();
    later<QString>(this, [on] {
        QString error = on ? Flatpak::addFlathub() : Flatpak::removeRemote("flathub");
        if (error.isEmpty() && on) Flatpak::refreshAppstream("flathub");
        return error;
    }, [this](QString error) {
        bool enabled = false;
        flathubEnabled = Flatpak::hasRemote("flathub", &enabled) && enabled;
        if (!error.isEmpty()) Q_EMIT notice(error, true);
        later<Catalog::Data>(this, [] { return Catalog::load(); }, [this](Catalog::Data loaded) {
            if (!loaded.apps.isEmpty()) data = std::move(loaded);
            sourcesBusy = false;
            refreshState([this] { reloadSources(); });
        });
    });
}

void Tana::setBackports(bool on) { sourceChange([on] { return Sources::setBackports(on); }, true); }
void Tana::setRepo(const QString &name, bool on) { sourceChange([name, on] { return Sources::setRepo(name, on); }, true); }
void Tana::addSource(const QString &line, const QString &url, const QString &fingerprint) { sourceChange([line, url, fingerprint] { return Sources::addSource(line, url, fingerprint); }, true); }
void Tana::removeSource(const QString &file) { sourceChange([file] { return Sources::removeSource(file); }, true); }
bool Tana::validSource(const QString &line) const { return Sources::validLine(line); }
void Tana::setSecurityAuto(bool on) { sourceChange([on] { return Sources::setSecurityAuto(on); }, false); }

void Tana::setSetting(const QString &key, bool on) {
    if (key != "notify" && key != "flathubAuto") return;
    settings.setValue(key, on);
    reloadSources();
}

void Tana::installRepoSoftware(const QString &name) {
    for (const auto &r : Sources::curated()) {
        if (r.name != name || busy("repo:" + name)) continue;
        enqueue("repo:" + name, "Installation de « " + r.title + " » (dépôt de l'éditeur)", [this, r](Job &job) {
            const int jid = job.id;
            job.debian = debian.install(r.packages, [this, jid](int p, const QString &s) { progress(jid, p, s); },
                                        [this, jid, title = r.title](const QString &error) {
                finish(jid, error, "« " + title + " » est installé.");
                refreshState([this] { reloadSources(); });
            });
        });
    }
}

void Tana::loadAllRepos() {
    later<QList<QStringList>>(this, [] { return Sources::available(); }, [this](QList<QStringList> list) {
        allRepos.clear();
        QStringList enabled;
        for (const auto &r : sourceState["repos"].toList()) if (r.toMap()["enabled"].toBool()) enabled << r.toMap()["name"].toString();
        for (const auto &r : list) {
            if (r[0] == "steam") continue; // Déjà présenté avec son état dans la sélection.
            allRepos << QVariantMap{{"name", r[0]}, {"detail", r[1]}, {"free", r[2] == "main"}, {"enabled", enabled.contains(r[0])}};
        }
        if (allRepos.isEmpty()) Q_EMIT notice("Liste des dépôts d'éditeurs injoignable (réseau ?).", true);
        Q_EMIT sourcesChanged();
    });
}

// ----- Fichier .deb -----
void Tana::openDeb(const QString &path) {
    debFile = {{"path", path}, {"file", QFileInfo(path).fileName()}, {"folder", QFileInfo(path).dir().dirName()},
               {"bytes", QFileInfo(path).size()}, {"fileSize", size(QFileInfo(path).size())}, {"loading", true}};
    Q_EMIT debFileChanged();
    debian.inspectFile(path, [this, path](QVariantMap info) {
        if (debFile.value("path") != path) return;
        for (auto it = info.cbegin(); it != info.cend(); ++it) debFile.insert(it.key(), it.value());
        debFile["loading"] = false;
        Q_EMIT debFileChanged();
    });
}

QString Tana::flathubAlternative() const {
    const QString name = debFile.value("name").toString();
    const QString title = debFile.value("summary").toString();
    if (name.isEmpty() || !flathubEnabled) return {};
    const QString base = name.section('-', 0, 0).toCaseFolded();
    for (const auto &a : data.apps) {
        if (!a.offer("flathub")) continue;
        if (const auto *d = a.offer("debian"); d && d->packages.contains(name)) return a.id;
        const QString n = a.name.toCaseFolded();
        if (n == name.toCaseFolded() || n == base || a.id.section('.', -1).toCaseFolded() == base) return a.id;
    }
    Q_UNUSED(title);
    return {};
}

void Tana::installDeb() {
    const QString path = debFile.value("path").toString();
    if (path.isEmpty() || busy("deb")) return;
    const QString name = debFile.value("name").toString();
    enqueue("deb", "Installation de « " + (name.isEmpty() ? QFileInfo(path).fileName() : name) + " »", [this, path, name](Job &job) {
        const int jid = job.id;
        job.debian = debian.installFile(path, [this, jid](int p, const QString &s) { progress(jid, p, s); },
                                        [this, jid, name](const QString &error) {
            finish(jid, error, "« " + name + " » est installé.");
            if (error.isEmpty()) { debFile.clear(); Q_EMIT debFileChanged(); }
        });
    });
}
