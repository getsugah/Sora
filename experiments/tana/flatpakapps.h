#pragma once
// Flatpak (installation du système, comme GNOME Logiciels) par libflatpak.
// Sur Debian, les membres du groupe sudo installent et retirent sans mot de passe
// (règle polkit fournie par le paquet flatpak). Fonctions bloquantes : à appeler hors
// du fil de l'interface ; chacune ouvre sa propre installation (objets non partagés).
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <atomic>
#include <functional>

namespace Flatpak {

struct Installed {
    QString id, ref, name, version, origin;
    qint64 size = 0;
};
struct Update {
    QString id, ref, name, version;
    qint64 download = 0;
    bool runtime = false;
};
// percent 0-100 ou -1 si inconnu.
using Progress = std::function<void(int percent, const QString &status)>;

QList<Installed> installed(QString *error = nullptr);
QList<Update> updates(QString *error = nullptr);
QString install(const QString &remote, const QString &ref, const Progress &progress, std::atomic_bool *cancel);
QString uninstall(const QString &ref, const Progress &progress, std::atomic_bool *cancel);
// Toutes les mises à jour (applications et bibliothèques), puis nettoyage des bibliothèques inutilisées.
QString updateAll(const Progress &progress, std::atomic_bool *cancel);

// Dépôts
bool hasRemote(const QString &name, bool *enabled = nullptr);
QString addFlathub();
QString removeRemote(const QString &name);
QString refreshAppstream(const QString &remote);

// Autorisations : pour une application installée (métadonnées locales et réglages de
// l'utilisateur) ou, sinon, lues sur le dépôt (réseau). Chaque entrée : key, title, detail,
// glyph, granted, adjustable, sensitive (autorisation large, signalée).
QVariantList permissions(const QString &remote, const QString &ref, bool installed, QString *error = nullptr);
// Réglage propre à l'utilisateur (flatpak override --user) : key comme rendu par permissions().
QString setPermission(const QString &appId, const QString &key, bool granted);
// Analyse d'un fichier de métadonnées Flatpak (exposé pour les tests).
QVariantList describe(const QByteArray &metadata, const QByteArray &overrides = {});
}
