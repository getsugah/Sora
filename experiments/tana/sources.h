#pragma once
// Sources de logiciels : Debian (Backports), dépôts d'éditeurs (extrepo), sources ajoutées
// à la main, correctifs de sécurité automatiques (unattended-upgrades).
// Lecture directe des fichiers d'APT ; écriture par tana-helper sous pkexec (polkit).
#include <QString>
#include <QStringList>
#include <QVariantList>

namespace Sources {

struct Repo {           // dépôt d'éditeur proposé (liste tenue par Debian : extrepo)
    QString name, title, detail;
    QStringList packages;   // logiciel principal, proposé une fois le dépôt actif
    bool enabled = false;
    bool managed = false;
};
struct Custom {         // autre source tierce
    QString file, uri, suite;
};
struct State {
    QString codename;   // trixie
    bool backports = false;
    bool securityAuto = false;
    QList<Repo> repos;
    QList<Custom> custom;
};

// Lecture ; root permet aux tests de viser une arborescence temporaire.
State read(const QString &root = "/");
QList<Repo> curated();
// Dépôts disponibles dans extrepo (réseau) : nom → description, politique.
QList<QStringList> available();

// Modifications (tana-helper sous pkexec). Renvoient une erreur, ou vide.
QString run(const QStringList &args);
QString setBackports(bool on);
QString setRepo(const QString &name, bool on);
QString addSource(const QString &line, const QString &url, const QString &fingerprint);
QString removeSource(const QString &file);
QString setSecurityAuto(bool on);
// Ligne « deb [options] URI suite composants » acceptable.
bool validLine(const QString &line);
QString helperPath();
}
