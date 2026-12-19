#include "debian.h"
#include <QLocale>
#include <PackageKit/Daemon>
#include <PackageKit/Details>
#include <PackageKit/Transaction>
#include <QFileInfo>
#include <QProcess>
#include <memory>

using PackageKit::Daemon;
using PackageKit::Transaction;

void Debian::Job::cancel() {
    cancelled = true;
    if (current) current->cancel();
}

// Indices globaux des transactions : sans « interactive=true », polkit refuse sans demander le mot de passe.
void Debian::setInteractive(bool interactive) {
    QStringList hints{"locale=" + QLocale::system().name() + ".UTF-8"};
    hints << (interactive ? QStringList{"interactive=true"} : QStringList{"interactive=false", "background=true"});
    Daemon::setHints(hints);
}

bool Debian::available() { return Daemon::global()->isRunning() || QFileInfo::exists("/usr/libexec/packagekitd"); }

QHash<QString, QString> Debian::installedPackages() {
    QHash<QString, QString> out;
    QProcess p;
    p.start("dpkg-query", {"-W", "-f=${db:Status-Abbrev}\t${Package}\t${Version}\n"});
    if (!p.waitForFinished(20000)) return out;
    for (const auto &line : QString::fromUtf8(p.readAllStandardOutput()).split('\n')) {
        const auto f = line.split('\t');
        if (f.size() == 3 && f[0].startsWith("ii")) out.insert(f[1], f[2]);
    }
    return out;
}

QString Debian::statusText(int status) {
    switch (status) {
    case Transaction::StatusDownload: case Transaction::StatusDownloadPackagelist:
    case Transaction::StatusDownloadRepository: return "Téléchargement";
    case Transaction::StatusInstall: return "Installation";
    case Transaction::StatusRemove: return "Suppression";
    case Transaction::StatusUpdate: return "Mise à jour";
    case Transaction::StatusRefreshCache: return "Actualisation des listes";
    case Transaction::StatusDepResolve: return "Calcul des dépendances";
    case Transaction::StatusWaitingForAuth: return "En attente de votre mot de passe";
    case Transaction::StatusWaitingForLock: return "En attente d'une autre installation";
    case Transaction::StatusCleanup: return "Nettoyage";
    case Transaction::StatusSigCheck: return "Vérification des signatures";
    case Transaction::StatusCommit: case Transaction::StatusRunning: return "Application des changements";
    case Transaction::StatusCancel: return "Annulation…";
    default: return "Préparation";
    }
}

QString Debian::errorText(int error, const QString &details) {
    switch (error) {
    case Transaction::ErrorNotAuthorized: return "Autorisation refusée.";
    case Transaction::ErrorNoNetwork: case Transaction::ErrorNoCache: case Transaction::ErrorRepoNotAvailable:
        return "Dépôts Debian injoignables. Vérifiez la connexion à Internet.";
    case Transaction::ErrorPackageNotFound: return "Paquet introuvable dans les sources actives.";
    case Transaction::ErrorDepResolutionFailed: case Transaction::ErrorPackageConflicts:
        return "Dépendances impossibles à satisfaire : " + details.section('\n', 0, 2);
    case Transaction::ErrorTransactionCancelled: case Transaction::ErrorProcessKill: return "Annulé.";
    case Transaction::ErrorLockRequired:
        return "Une autre installation est en cours. Réessayez quand elle sera finie.";
    case Transaction::ErrorNoSpaceOnDevice: return "Espace disque insuffisant.";
    case Transaction::ErrorBadGpgSignature: case Transaction::ErrorMissingGpgSignature: case Transaction::ErrorGpgFailure:
    case Transaction::ErrorCannotInstallRepoUnsigned:
        return "Signature du paquet invalide ou absente : installation refusée.";
    case Transaction::ErrorCannotRemoveSystemPackage: return "Paquet essentiel au système : suppression refusée.";
    default: return details.isEmpty() ? "Opération interrompue." : details.section('\n', 0, 2);
    }
}

Debian::Job *Debian::track(Job *job, Transaction *t, Progress progress, Done done) {
    job->current = t;
    auto error = std::make_shared<QString>();
    connect(t, &Transaction::percentageChanged, job, [t, progress] {
        if (progress) progress(t->percentage() <= 100 ? int(t->percentage()) : -1, statusText(t->status()));
    });
    connect(t, &Transaction::statusChanged, job, [t, progress] {
        if (progress) progress(t->percentage() <= 100 ? int(t->percentage()) : -1, statusText(t->status()));
    });
    connect(t, &Transaction::errorCode, job, [error](Transaction::Error e, const QString &details) { *error = errorText(e, details); });
    connect(t, &Transaction::requireRestart, job, [job](Transaction::Restart type, const QString &) {
        if (type == Transaction::RestartSystem || type == Transaction::RestartSecuritySystem) job->restart = true;
    });
    connect(t, &Transaction::finished, job, [job, error, done](Transaction::Exit exit, uint) {
        QString message = *error;
        if (exit == Transaction::ExitCancelled || job->cancelled) message = "Annulé.";
        else if (exit != Transaction::ExitSuccess && message.isEmpty()) message = "Opération interrompue.";
        if (done) done(message);
        job->deleteLater();
    });
    return job;
}

// Architecture du système (amd64) : le filtre « arch » de PackageKit laisse passer les paquets
// d'autres architectures publiés par certains dépôts (Mozilla : arm64 à côté d'amd64).
static QString nativeArch() {
    static const QString arch = [] {
        QProcess p;
        p.start("dpkg", {"--print-architecture"});
        p.waitForFinished(3000);
        const QString a = QString::fromUtf8(p.readAllStandardOutput()).trimmed();
        return a.isEmpty() ? QStringLiteral("amd64") : a;
    }();
    return arch;
}

// Résout des noms de paquets en identifiants PackageKit (un par nom, architecture du système), puis enchaîne.
static void resolve(QObject *context, const QStringList &names, Transaction::Filters filters,
                    std::function<void(QStringList ids, QString error)> next) {
    auto *t = Daemon::resolve(names, filters);
    auto ids = std::make_shared<QStringList>();
    auto error = std::make_shared<QString>();
    QObject::connect(t, &Transaction::package, context, [ids](Transaction::Info, const QString &id, const QString &) {
        const QString name = Transaction::packageName(id), arch = Transaction::packageArch(id);
        if (arch != nativeArch() && arch != "all") return;
        for (const QString &known : std::as_const(*ids))
            if (Transaction::packageName(known) == name) return;
        *ids << id;
    });
    QObject::connect(t, &Transaction::errorCode, context, [error](Transaction::Error e, const QString &d) { *error = Debian::errorText(e, d); });
    QObject::connect(t, &Transaction::finished, context, [ids, error, next](Transaction::Exit, uint) { next(*ids, *error); });
}

Debian::Job *Debian::install(const QStringList &names, Progress progress, Done done) {
    auto *job = new Job(this);
    if (progress) progress(-1, "Préparation");
    resolve(job, names, Transaction::Filters(Transaction::FilterNotInstalled) | Transaction::FilterNewest | Transaction::FilterArch,
            [this, job, progress, done](QStringList ids, QString error) {
        if (job->cancelled) { done("Annulé."); return job->deleteLater(); }
        if (ids.isEmpty()) { done(error.isEmpty() ? "Paquet introuvable dans les sources actives." : error); return job->deleteLater(); }
        track(job, Daemon::installPackages(ids), progress, done);
    });
    return job;
}

Debian::Job *Debian::remove(const QStringList &names, Progress progress, Done done) {
    auto *job = new Job(this);
    if (progress) progress(-1, "Préparation");
    resolve(job, names, Transaction::FilterInstalled, [this, job, progress, done](QStringList ids, QString error) {
        if (job->cancelled) { done("Annulé."); return job->deleteLater(); }
        if (ids.isEmpty()) { done(error.isEmpty() ? "Ce logiciel n'est pas installé." : error); return job->deleteLater(); }
        // Sans retirer ce qui en dépend : un refus vaut mieux qu'une cascade de suppressions.
        track(job, Daemon::removePackages(ids, false, true), progress, done);
    });
    return job;
}

Debian::Job *Debian::installFile(const QString &path, Progress progress, Done done) {
    auto *job = new Job(this);
    return track(job, Daemon::installFile(path, Transaction::TransactionFlagNone), progress, done);
}

Debian::Job *Debian::updateAll(const QStringList &ids, Progress progress, Done done) {
    auto *job = new Job(this);
    return track(job, Daemon::updatePackages(ids), progress, done);
}

void Debian::updates(bool refresh, std::function<void(QList<Update>, QString)> done) {
    auto list = [this, done] {
        auto *t = Daemon::getUpdates();
        auto out = std::make_shared<QList<Update>>();
        auto error = std::make_shared<QString>();
        connect(t, &Transaction::package, this, [out](Transaction::Info info, const QString &id, const QString &summary) {
            Update u;
            u.id = id; u.name = Transaction::packageName(id); u.version = Transaction::packageVersion(id); u.summary = summary;
            u.security = info == Transaction::InfoSecurity || Transaction::packageData(id).contains("security");
            *out << u;
        });
        connect(t, &Transaction::errorCode, this, [error](Transaction::Error e, const QString &d) { *error = errorText(e, d); });
        connect(t, &Transaction::finished, this, [this, out, error, done](Transaction::Exit, uint) {
            if (out->isEmpty()) return done(*out, *error);
            // Tailles (paquets à télécharger).
            QStringList ids;
            for (const auto &u : *out) ids << u.id;
            auto *d = Daemon::getDetails(ids);
            connect(d, &Transaction::details, this, [out](const PackageKit::Details &details) {
                for (auto &u : *out) if (u.id == details.packageId()) u.size = qint64(details.size());
            });
            connect(d, &Transaction::finished, this, [out, error, done](Transaction::Exit, uint) { done(*out, *error); });
        });
    };
    if (!refresh) return list();
    auto *r = Daemon::refreshCache(false);
    auto error = std::make_shared<QString>();
    connect(r, &Transaction::errorCode, this, [error](Transaction::Error e, const QString &d) { *error = errorText(e, d); });
    connect(r, &Transaction::finished, this, [list, done, error](Transaction::Exit exit, uint) {
        if (exit != Transaction::ExitSuccess || !error->isEmpty())
            return done({}, error->isEmpty() ? QString("Échec du rafraîchissement APT.") : *error);
        list();
    });
}

void Debian::candidates(const QStringList &names, std::function<void(QHash<QString, QString>)> done) {
    auto *t = Daemon::resolve(names, Transaction::Filters(Transaction::FilterNewest) | Transaction::FilterArch);
    auto out = std::make_shared<QHash<QString, QString>>();
    connect(t, &Transaction::package, this, [out](Transaction::Info info, const QString &id, const QString &) {
        const auto name = Transaction::packageName(id), arch = Transaction::packageArch(id);
        if (arch != nativeArch() && arch != "all") return;
        if (info != Transaction::InfoInstalled || !out->contains(name)) out->insert(name, Transaction::packageVersion(id));
    });
    connect(t, &Transaction::finished, this, [out, done](Transaction::Exit, uint) { done(*out); });
}

void Debian::inspectFile(const QString &path, std::function<void(QVariantMap)> done) {
    auto *t = Daemon::getDetailsLocal(path);
    auto info = std::make_shared<QVariantMap>();
    connect(t, &Transaction::details, this, [info](const PackageKit::Details &d) {
        info->insert("name", Transaction::packageName(d.packageId()));
        info->insert("version", Transaction::packageVersion(d.packageId()));
        info->insert("summary", d.summary());
        info->insert("description", d.description());
        info->insert("size", qint64(d.size()));
        info->insert("license", d.license());
        info->insert("url", d.url());
    });
    connect(t, &Transaction::errorCode, this, [info](Transaction::Error e, const QString &d) { info->insert("error", errorText(e, d)); });
    connect(t, &Transaction::finished, this, [this, path, info, done](Transaction::Exit, uint) {
        if (info->contains("error") || !info->contains("name")) {
            if (!info->contains("error")) info->insert("error", "Ce fichier n'est pas un paquet Debian valide.");
            return done(*info);
        }
        // Simulation : paquets supplémentaires à installer.
        auto *s = Daemon::installFile(path, Transaction::TransactionFlagSimulate);
        auto extra = std::make_shared<QStringList>();
        connect(s, &Transaction::package, this, [extra, info](Transaction::Info i, const QString &id, const QString &) {
            const auto name = Transaction::packageName(id);
            if (i == Transaction::InfoInstalling && name != info->value("name").toString()) *extra << name;
        });
        connect(s, &Transaction::errorCode, this, [info](Transaction::Error e, const QString &d) { info->insert("simulation", errorText(e, d)); });
        connect(s, &Transaction::finished, this, [info, extra, done](Transaction::Exit, uint) {
            info->insert("extra", *extra);
            done(*info);
        });
    });
}
