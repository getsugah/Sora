#include "catalog.h"
#include <AppStreamQt/bundle.h>
#include <AppStreamQt/developer.h>
#include <AppStreamQt/icon.h>
#include <AppStreamQt/image.h>
#include <AppStreamQt/launchable.h>
#include <AppStreamQt/pool.h>
#include <AppStreamQt/release-list.h>
#include <AppStreamQt/release.h>
#include <AppStreamQt/screenshot.h>
#include <AppStreamQt/spdx.h>
#include <QFile>
#include <QLocale>
#include <QRegularExpression>

namespace Catalog {
namespace {

// Mises en avant : applications connues et appréciées, dans cet ordre.
const QStringList featured{
    "org.mozilla.firefox", "com.obsproject.Studio", "com.discordapp.Discord", "com.valvesoftware.Steam", "org.gimp.GIMP",
    "org.videolan.VLC", "org.kde.krita", "com.spotify.Client", "org.libreoffice.LibreOffice", "org.inkscape.Inkscape",
    "org.blender.Blender", "com.heroicgameslauncher.hgl", "net.lutris.Lutris", "com.usebottles.bottles", "org.signal.Signal",
    "org.telegram.desktop", "org.audacityteam.Audacity", "org.kde.kdenlive", "org.qbittorrent.qBittorrent", "com.brave.Browser",
    "org.chromium.Chromium", "net.davidotek.pupgui2", "md.obsidian.Obsidian", "org.onlyoffice.desktopeditors",
    "org.shotcut.Shotcut", "org.darktable.Darktable", "com.github.tchx84.Flatseal", "io.mpv.Mpv", "org.kde.kdenlive",
    "com.vscodium.codium", "org.freecad.FreeCAD", "net.supertuxkart.SuperTuxKart", "com.play0ad.zeroad", "org.libretro.RetroArch",
    "org.prismlauncher.PrismLauncher", "org.musescore.MuseScore", "org.kde.okular", "org.gnome.Boxes"};

QString pickIcon(const AppStream::Component &c) {
    QString local, remote;
    uint localWidth = 0, remoteWidth = 0;
    for (const auto &icon : c.icons()) {
        const uint w = icon.width() ? icon.width() : 48;
        if ((icon.kind() == AppStream::Icon::KindCached || icon.kind() == AppStream::Icon::KindLocal) && icon.url().isLocalFile()) {
            if (w > localWidth && w <= 128) { local = icon.url().toString(); localWidth = w; }
        } else if (icon.kind() == AppStream::Icon::KindRemote) {
            if (w > remoteWidth && w <= 128) { remote = icon.url().toString(); remoteWidth = w; }
        } else if (icon.kind() == AppStream::Icon::KindStock && local.isEmpty()) {
            local = "image://theme/" + icon.name();
        }
    }
    return local.isEmpty() ? remote : local;   // adresses distantes de Debian souvent périmées
}

QStringList pickScreenshots(const AppStream::Component &c) {
    QStringList out;
    for (const auto &shot : c.screenshotsAll()) {
        QString best;
        int bestScore = INT_MAX;
        for (const auto &image : shot.images()) {
            const int w = int(image.width());
            const int score = image.kind() == AppStream::Image::KindThumbnail ? std::abs(w - 900) : (w ? std::abs(w - 900) + 200 : 400);
            if (score < bestScore) { bestScore = score; best = image.url().toString(); }
        }
        if (!best.isEmpty()) out << best;
        if (out.size() == 6) break;
    }
    return out;
}

QString clean(QString text) {
    // AppStream : <p>, <ul>/<ol>/<li>, <em>, <code> — gardés tels quels (texte enrichi Qt).
    text.replace(QRegularExpression("\\s+"), " ");
    return text.trimmed();
}
} // namespace

Data load() {
    Data data;
    AppStream::Pool pool;
    pool.setFlags(AppStream::Pool::Flags(AppStream::Pool::FlagLoadOsCatalog) | AppStream::Pool::FlagLoadFlatpak);
    pool.setLocale(QLocale::system().name());
    const bool soraRepo = QFile::exists("/etc/apt/sources.list.d/sora.sources");
    if (!pool.load()) data.error = pool.lastError();
    const auto box = pool.componentsByKind(AppStream::Component::KindDesktopApp);
    for (const auto &c : box.toList()) {
        if (c.name().isEmpty()) continue;
        QString id = c.id();
        if (id.endsWith(".desktop")) id.chop(8);
        Offer offer;
        const auto bundle = c.bundle(AppStream::Bundle::KindFlatpak);
        if (!bundle.isEmpty()) {
            offer.origin = "flathub";
            offer.ref = bundle.id();
            offer.remote = c.origin() == "flatpak" ? QStringLiteral("flathub") : c.origin();
            if (!offer.ref.endsWith("/stable")) continue;   // branches de test ignorées
        } else {
            if (c.packageNames().isEmpty()) continue;
            offer.origin = c.origin() == "sora" ? "sora" : "debian";
            if (offer.origin == "sora" && !soraRepo) continue;   // dépôt non configuré : rien à installer
            offer.packages = c.packageNames();
        }
        const auto releases = c.releasesPlain();
        QDateTime released;
        if (!releases.isEmpty()) {
            released = releases.indexSafe(0)->timestamp();
            if (offer.origin == "flathub") offer.version = releases.indexSafe(0)->version();
        }
        auto it = data.index.constFind(id);
        if (it == data.index.cend()) {
            App app;
            app.id = id;
            data.index.insert(id, int(data.apps.size()));
            data.apps << app;
            it = data.index.constFind(id);
        }
        App &app = data.apps[*it];
        if (app.offer(offer.origin)) continue;
        // Métadonnées : celles de Flathub, souvent plus récentes et plus complètes.
        const bool prefer = app.offers.isEmpty() || offer.origin == "flathub";
        if (prefer) {
            app.name = c.name();
            app.summary = c.summary();
            app.description = clean(c.description());
            app.developer = c.developer().name();
            app.license = c.projectLicense();
            app.homepage = c.url(AppStream::Component::UrlKindHomepage).toString();
            app.categories = c.categories();
            const auto desktop = c.launchable(AppStream::Launchable::KindDesktopId).entries();
            if (!desktop.isEmpty()) app.desktop = desktop.first();
            const auto shots = pickScreenshots(c);
            if (!shots.isEmpty() || app.screenshots.isEmpty()) app.screenshots = shots;
            const auto icon = pickIcon(c);
            if (!icon.isEmpty()) app.icon = icon;
            app.verified = c.customValue("flathub::verification::verified") == "true";
        } else {
            if (app.icon.isEmpty()) app.icon = pickIcon(c);
            if (app.desktop.isEmpty()) {
                const auto desktop = c.launchable(AppStream::Launchable::KindDesktopId).entries();
                if (!desktop.isEmpty()) app.desktop = desktop.first();
            }
            if (app.screenshots.isEmpty()) app.screenshots = pickScreenshots(c);
        }
        if (released.isValid() && (!app.released.isValid() || released > app.released)) app.released = released;
        app.offers << offer;
    }
    for (int i = 0; i < featured.size(); ++i)
        if (auto it = data.index.constFind(featured[i]); it != data.index.cend() && !data.apps[*it].rank)
            data.apps[*it].rank = i + 1;
    return data;
}

void markInstalled(Data &data, const QHash<QString, QString> &debian, const QSet<QString> &flatpakRefs) {
    for (auto &app : data.apps)
        for (auto &offer : app.offers) {
            if (offer.origin == "flathub") offer.installed = flatpakRefs.contains(offer.ref);
            else {
                offer.installed = !offer.packages.isEmpty();
                for (const auto &p : offer.packages) offer.installed = offer.installed && debian.contains(p);
                if (offer.installed) offer.version = debian.value(offer.packages.first());
            }
        }
}

const QList<Category> &categories() {
    static const QList<Category> list{
        {"internet", "Internet", "network", "#4f9fd6", "Navigateurs, messageries, téléchargement", {"Network"},
         {{"Navigateurs", {"WebBrowser"}}, {"Messageries", {"InstantMessaging", "Chat", "IRCClient"}}, {"Courriel", {"Email"}},
          {"Téléchargement", {"FileTransfer", "P2P"}}, {"Visioconférence", {"VideoConference", "Telephony"}}}},
        {"games", "Jeux", "game", "#8b6fd0", "Lanceurs, émulateurs et jeux libres", {"Game"},
         {{"Lanceurs", {"PackageManager"}}, {"Action", {"ActionGame", "ArcadeGame", "Shooter"}}, {"Stratégie", {"StrategyGame"}},
          {"Réflexion", {"LogicGame", "BoardGame", "CardGame", "BlocksGame"}}, {"Émulateurs", {"Emulator"}},
          {"Simulation", {"Simulation", "SportsGame"}}, {"Aventure", {"AdventureGame", "RolePlaying"}}}},
        {"graphics", "Graphisme et photo", "brush", "#d86a8f", "Retouche, dessin, 3D", {"Graphics"},
         {{"Photo", {"Photography"}}, {"Retouche", {"RasterGraphics"}}, {"Dessin vectoriel", {"VectorGraphics"}}, {"3D", {"3DGraphics"}},
          {"Numérisation", {"Scanning", "OCR"}}}},
        {"media", "Audio et vidéo", "video", "#e09a4a", "Lecteurs, montage, enregistrement", {"AudioVideo", "Audio", "Video"},
         {{"Lecteurs", {"Player"}}, {"Montage vidéo", {"AudioVideoEditing", "VideoEditing"}}, {"Musique", {"Music", "Midi", "Sequencer"}},
          {"Enregistrement", {"Recorder"}}, {"Diffusion", {"TV", "Tuner"}}}},
        {"office", "Bureautique", "doc", "#4fae8c", "Traitement de texte, tableur, PDF", {"Office"},
         {{"Documents", {"WordProcessor", "Spreadsheet", "Presentation"}}, {"PDF et lecture", {"Viewer", "Publishing"}},
          {"Notes et agenda", {"Calendar", "ContactManagement", "ProjectManagement"}}, {"Finances", {"Finance"}}}},
        {"development", "Développement", "terminal", "#6f86a8", "Éditeurs de code, outils, conteneurs", {"Development"},
         {{"Éditeurs", {"IDE", "TextEditor"}}, {"Versions", {"RevisionControl"}}, {"Débogage", {"Debugger", "Profiling"}},
          {"Bases de données", {"Database"}}}},
        {"tools", "Outils", "tool", "#6da864", "Utilitaires et système", {"Utility", "System", "Settings"},
         {{"Archives", {"Archiving", "Compression"}}, {"Disques", {"DiskBurning", "Filesystem"}}, {"Système", {"System", "Monitor"}},
          {"Accessibilité", {"Accessibility"}}, {"Sécurité", {"Security"}}}}};
    return list;
}

bool inCategory(const App &app, const Category &category, const QString &filter) {
    bool in = false;
    for (const auto &m : category.main) in = in || app.categories.contains(m);
    if (!in || filter.isEmpty()) return in;
    for (const auto &f : category.filters)
        if (f.first == filter) {
            for (const auto &c : f.second) if (app.categories.contains(c)) return true;
            return false;
        }
    return false;
}

bool inOrigin(const App &app, const QString &origin, const QString &filter) {
    if (!app.offer(origin)) return false;
    if (filter.isEmpty()) return true;
    for (const auto &c : categories()) if (c.title == filter) return inCategory(app, c);
    return false;
}

QString recommended(const App &app, bool flathubEnabled) {
    for (const auto &o : app.offers) if (o.installed) return o.origin;
    if (app.offer("sora")) return "sora";
    const bool hasFlathub = app.offer("flathub") && flathubEnabled;
    if (!app.offer("debian")) return hasFlathub ? "flathub" : QString();
    if (!hasFlathub) return "debian";
    const bool system = app.categories.contains("System") || app.categories.contains("Settings")
                     || app.categories.contains("TerminalEmulator") || app.categories.contains("Filesystem");
    return system ? "debian" : "flathub";
}

QList<int> search(const Data &data, const QString &text) {
    const QString needle = text.trimmed().toCaseFolded();
    QList<QPair<int, int>> scored;
    if (needle.isEmpty()) return {};
    for (int i = 0; i < data.apps.size(); ++i) {
        const App &a = data.apps[i];
        const QString name = a.name.toCaseFolded();
        int score = 0;
        if (name == needle) score = 100;
        else if (name.startsWith(needle)) score = 80;
        else if (name.contains(needle)) score = 60;
        else if (a.id.toCaseFolded().contains(needle)) score = 40;
        else {
            bool keyword = false;
            for (const auto &k : a.keywords) keyword = keyword || k.toCaseFolded().contains(needle);
            if (keyword) score = 30;
            else if (a.summary.toCaseFolded().contains(needle)) score = 20;
        }
        if (!score) continue;
        if (a.rank) score += 15;
        if (a.verified) score += 3;
        if (a.offers.size() > 1) score += 2;
        scored << qMakePair(-score, i);
    }
    std::sort(scored.begin(), scored.end(), [&](auto x, auto y) {
        return x.first != y.first ? x.first < y.first : data.apps[x.second].name.localeAwareCompare(data.apps[y.second].name) < 0;
    });
    QList<int> out;
    for (const auto &p : scored) out << p.second;
    return out;
}

QString licenseText(const QString &spdx) {
    if (spdx.isEmpty()) return "Non précisée";
    if (spdx.contains("LicenseRef-proprietary")) return "Propriétaire";
    return spdx;
}

QVariantMap summary(const App &app, bool flathubEnabled) {
    // Origines, la conseillée d'abord.
    const QString best = recommended(app, flathubEnabled);
    QVariantList origins;
    if (!best.isEmpty()) origins << best;
    for (const auto &o : app.offers)
        if (o.origin != best && (o.origin != "flathub" || flathubEnabled || o.installed)) origins << o.origin;
    return {{"id", app.id}, {"name", app.name}, {"summary", app.summary}, {"icon", app.icon},
            {"installed", app.installed()}, {"origin", best}, {"origins", origins}};
}

QVariantMap details(const App &app, bool flathubEnabled) {
    QVariantMap map = summary(app, flathubEnabled);
    QVariantList offers;
    for (const auto &o : app.offers) {
        if (o.origin == "flathub" && !flathubEnabled && !o.installed) continue;
        offers << QVariantMap{{"origin", o.origin}, {"ref", o.ref}, {"remote", o.remote}, {"packages", o.packages},
                              {"version", o.version}, {"installed", o.installed}};
    }
    const bool free = !app.license.isEmpty() && !app.license.contains("LicenseRef-proprietary") && AppStream::SPDX::isFreeLicense(app.license);
    map.insert({{"description", app.description}, {"developer", app.developer}, {"license", licenseText(app.license)},
                {"free", free}, {"homepage", app.homepage}, {"screenshots", app.screenshots}, {"offers", offers},
                {"verified", app.verified},
                {"windowless", app.offer("sora") && app.desktop.isEmpty()},   // service sans fenêtre : rien à ouvrir
                {"released", app.released.isValid() ? QLocale(QLocale::French).toString(app.released.date(), "d MMMM yyyy") : QString()}});
    return map;
}
}
