#include "sources.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>

namespace Sources {

QList<Repo> curated() {
    return {
        {"mozilla", "Mozilla", "Firefox à jour, directement de Mozilla", {"firefox"}},
        {"google_chrome", "Google Chrome", "Navigateur de Google (propriétaire)", {"google-chrome-stable"}},
        {"brave_release", "Brave", "Navigateur web", {"brave-browser"}},
        {"librewolf", "LibreWolf", "Firefox sans télémétrie", {"librewolf"}},
        {"vscodium", "VSCodium", "Éditeur de code, version libre de VS Code", {"codium"}},
        {"vscode", "Visual Studio Code", "Éditeur de code de Microsoft (propriétaire)", {"code"}},
        {"signal", "Signal", "Messagerie chiffrée", {"signal-desktop"}},
        {"element.io", "Element", "Messagerie Matrix", {"element-desktop"}},
        {"winehq", "WineHQ", "Wine récent pour les programmes Windows", {"winehq-stable"}},
        {"steam", "Steam", "Client Steam de Valve (propriétaire)", {"steam-launcher"}},
        {"spotify", "Spotify", "Musique en ligne (propriétaire)", {"spotify-client"}},
        {"syncthing", "Syncthing", "Synchronisation de fichiers entre appareils", {"syncthing"}},
        {"protonvpn", "Proton VPN", "Réseau privé virtuel", {"proton-vpn-gnome-desktop"}},
        {"docker-ce", "Docker", "Conteneurs (développement)", {"docker-ce", "docker-ce-cli", "containerd.io"}},
    };
}

namespace {
QString readFile(const QString &path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
}

// Entrées actives d'un fichier .list (une ligne) ou .sources (deb822) : URI, suites.
QList<QPair<QString, QStringList>> entries(const QString &path) {
    QList<QPair<QString, QStringList>> out;
    const QString text = readFile(path);
    if (path.endsWith(".list")) {
        for (QString line : text.split('\n')) {
            line = line.section('#', 0, 0).trimmed();
            if (!line.startsWith("deb ")) continue;
            line.remove(QRegularExpression("\\[[^\\]]*\\]"));
            const auto f = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (f.size() >= 3) out << qMakePair(f[1], QStringList{f[2]});
        }
        return out;
    }
    for (const auto &block : text.split(QRegularExpression("\\n\\s*\\n"))) {
        QString uri;
        QStringList suites, types;
        bool enabled = true;
        for (QString line : block.split('\n')) {
            if (line.trimmed().startsWith('#')) continue;
            const QString key = line.section(':', 0, 0).trimmed().toLower(), value = line.section(':', 1).trimmed();
            if (key == "uris") uri = value.section(' ', 0, 0);
            else if (key == "suites") suites = value.split(' ', Qt::SkipEmptyParts);
            else if (key == "types") types = value.split(' ', Qt::SkipEmptyParts);
            else if (key == "enabled") enabled = value.toLower() != "no";
        }
        if (enabled && types.contains("deb") && !uri.isEmpty()) out << qMakePair(uri, suites);
    }
    return out;
}
} // namespace

State read(const QString &root) {
    State s;
    const QString os = readFile(root + "/etc/os-release");
    s.codename = QRegularExpression("VERSION_CODENAME=(\\w+)").match(os).captured(1);
    if (s.codename.isEmpty()) s.codename = "trixie";
    QStringList files{root + "/etc/apt/sources.list"};
    for (const auto &f : QDir(root + "/etc/apt/sources.list.d").entryInfoList({"*.list", "*.sources"}, QDir::Files, QDir::Name))
        files << f.filePath();
    QStringList enabledRepos;
    bool steamLauncher = false;
    for (const auto &file : files) {
        const QString name = QFileInfo(file).completeBaseName();
        const auto list = entries(file);
        if (name.startsWith("extrepo_")) {
            if (!list.isEmpty()) enabledRepos << name.mid(8);
            continue;
        }
        for (const auto &e : list) {
            if (name == "steam-stable" && (e.first == "https://repo.steampowered.com/steam" || e.first == "https://repo.steampowered.com/steam/") && e.second.contains("stable")) {
                steamLauncher = true;
                continue;
            }
            const bool debian = e.first.contains("deb.debian.org") || e.first.contains("security.debian.org")
                             || e.first.contains("ftp.") && e.first.contains("debian.org") || e.first.contains("debian.org/debian");
            if (debian) {
                for (const auto &suite : e.second) if (suite.endsWith("-backports")) s.backports = true;
                continue;
            }
            s.custom << Custom{file.mid(root.size() - (root.endsWith('/') ? 1 : 0)), e.first, e.second.join(' ')};
        }
    }
    for (auto repo : curated()) {
        repo.enabled = enabledRepos.contains(repo.name);
        if (repo.name == "steam" && steamLauncher) {
            repo.managed = !repo.enabled;
            repo.enabled = true;
            repo.detail = repo.managed ? "Dépôt géré par Steam" : "Doublon avec Steam · désactivez ce dépôt extrepo";
        }
        s.repos << repo;
    }
    // Dépôts d'éditeurs actifs hors de la sélection.
    for (const auto &name : enabledRepos) {
        bool known = false;
        for (const auto &r : s.repos) known = known || r.name == name;
        if (!known) s.repos << Repo{name, name, "Dépôt d'éditeur", {}, true};
    }
    const QString auto20 = readFile(root + "/etc/apt/apt.conf.d/20auto-upgrades");
    s.securityAuto = QFileInfo::exists(root + "/usr/bin/unattended-upgrade")
                  && QRegularExpression("APT::Periodic::Unattended-Upgrade\\s+\"1\"").match(auto20).hasMatch();
    return s;
}

QList<QStringList> available() {
    QProcess p;
    p.start("extrepo", {"search"});
    if (!p.waitForFinished(60000)) return {};
    QList<QStringList> out;
    QString name, description;
    for (const auto &line : QString::fromUtf8(p.readAllStandardOutput()).split('\n')) {
        if (line.startsWith("Found ")) { name = line.mid(6).chopped(line.endsWith(':') ? 1 : 0); description.clear(); }
        else if (line.startsWith("description: ")) description = line.mid(13).trimmed();
        else if (line.startsWith("policy: ") && !name.isEmpty()) out << QStringList{name, description, line.mid(8).trimmed()};
    }
    return out;
}

QString helperPath() {
    const QString local = QCoreApplication::applicationDirPath() + "/tana-helper";
    if (QFileInfo(local).isExecutable() && local.startsWith("/usr/")) return local;
    return "/usr/lib/sora/tana-helper";
}

QString run(const QStringList &args) {
    QProcess p;
    p.start("pkexec", QStringList{helperPath()} + args);
    if (!p.waitForStarted(5000)) return "pkexec introuvable.";
    if (!p.waitForFinished(600000)) { p.kill(); return "Opération trop longue, interrompue."; }
    if (p.exitCode() == 126 || p.exitCode() == 127) return "Autorisation refusée.";
    if (p.exitCode() != 0) {
        const QString err = QString::fromUtf8(p.readAllStandardError()).trimmed();
        return err.isEmpty() ? "Modification impossible." : err.section('\n', -1);
    }
    return {};
}

QString setBackports(bool on) { return run({"backports", on ? "on" : "off"}); }
QString setRepo(const QString &name, bool on) {
    if (!QRegularExpression("^[A-Za-z0-9._-]+$").match(name).hasMatch()) return "Nom de dépôt invalide.";
    return run({on ? "repo-enable" : "repo-disable", name});
}
bool validLine(const QString &line) {
    static const QRegularExpression re(R"(^deb\s+(\[[^\]\n]*\]\s+)?(https?|tor\+https?)://[^\s]+\s+[^\s]+(\s+[^\s]+)*\s*$)");
    return re.match(line.trimmed()).hasMatch() && !line.contains('\n');
}
QString addSource(const QString &line, const QString &url, const QString &fingerprint) {
    if (!validLine(line)) return "Ligne non reconnue. Forme attendue : deb [signed-by=…] https://adresse suite composants";
    return run({"source-add", line.trimmed(), url.trimmed(), fingerprint.simplified().remove(' ').toUpper()});
}
QString removeSource(const QString &file) {
    if (!file.startsWith("/etc/apt/sources.list.d/") || file.contains("..")) return "Seules les sources de /etc/apt/sources.list.d se retirent ici.";
    return run({"source-remove", file});
}
QString setSecurityAuto(bool on) { return run({"security-auto", on ? "on" : "off"}); }
}
