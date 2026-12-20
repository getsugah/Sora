#pragma once
// Catalogue de Tana : métadonnées AppStream de Debian (DEP-11, téléchargées par APT) et de
// Flathub (téléchargées par Flatpak), réunies par identifiant d'application. Une application
// présente dans les deux sources n'a qu'une fiche, avec deux offres.
#include <QDateTime>
#include <QHash>
#include <QSet>
#include <QStringList>
#include <QVariantMap>

namespace Catalog {

struct Offer {
    QString origin;      // "flathub", "debian" ou "sora" (dépôt de Sora, paquets Debian aussi)
    QString ref;         // Flatpak : app/ID/arch/branche ; Debian : vide
    QString remote;      // Flatpak : nom du dépôt
    QStringList packages;   // Debian : paquets
    QString version;     // connue d'AppStream (Flathub) ; Debian : demandée à APT
    bool installed = false;
};

struct App {
    QString id, name, summary, description, icon, developer, license, homepage, desktop;
    QStringList categories, screenshots, keywords;
    QList<Offer> offers;
    bool verified = false;   // éditeur vérifié sur Flathub
    QDateTime released;      // dernière version connue
    int rank = 0;            // ordre de mise en avant (0 : aucun)
    bool installed() const { for (const auto &o : offers) if (o.installed) return true; return false; }
    const Offer *offer(const QString &origin) const { for (const auto &o : offers) if (o.origin == origin) return &o; return nullptr; }
    // Offre installée par APT, de Debian ou du dépôt Sora.
    const Offer *packaged() const { for (const auto &o : offers) if (o.origin != "flathub") return &o; return nullptr; }
};

struct Data {
    QList<App> apps;
    QHash<QString, int> index;   // identifiant → position
    QString error;
};

// Chargement (bloquant, plusieurs secondes la première fois : à faire hors du fil de l'interface).
Data load();
// État installé d'après dpkg et Flatpak.
void markInstalled(Data &data, const QHash<QString, QString> &debian, const QSet<QString> &flatpakRefs);

// Rubriques de Sora → catégories freedesktop.
struct Category { QString key, title, glyph, tint, subtitle; QStringList main; QList<QPair<QString, QStringList>> filters; };
const QList<Category> &categories();
bool inCategory(const App &app, const Category &category, const QString &filter = {});
// Liste par source : applications proposées par « origin », filtrées par titre de rubrique.
bool inOrigin(const App &app, const QString &origin, const QString &filter = {});

// Source conseillée : Flathub pour les applications grand public, Debian pour les outils système.
QString recommended(const App &app, bool flathubEnabled);
// Recherche simple (nom, résumé, mots-clés, identifiant), classée.
QList<int> search(const Data &data, const QString &text);
// Fiche pour QML.
QVariantMap summary(const App &app, bool flathubEnabled);
QVariantMap details(const App &app, bool flathubEnabled);
QString licenseText(const QString &spdx);
}
