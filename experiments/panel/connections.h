#pragma once
// Nouveaux réseaux Wi-Fi et nouveaux appareils Bluetooth pour la page Connexions.
// Lecture par nmcli et bluetoothctl ; connexion Wi-Fi par D-Bus (NetworkManager),
// pour que le mot de passe ne passe jamais en ligne de commande.
#include <QString>
#include <QStringList>
#include <QVariantList>

namespace Connections {
// Champs d'une ligne « nmcli -t -e yes » (« \: » et « \\ » échappés).
QStringList terse(const QString &line);
// Sécurité d'un réseau : "open", "psk", "sae" ou "" (non pris en charge : 802.1X, WEP).
QString security(const QString &nmcliSecurity);
// Réseaux visibles (sortie de « nmcli -t -e yes -f IN-USE,SSID,SIGNAL,SECURITY device wifi list »),
// sans les réseaux déjà enregistrés, un par nom, du plus fort au plus faible.
QVariantList nearby(const QString &scan, const QStringList &saved);
// Message d'erreur en français, ou chaîne vide si le mot de passe convient.
QString checkPassword(const QString &kind, const QString &password);
// Connexion à un nouveau réseau ; chaîne vide en cas de succès, sinon le motif.
// Un échec supprime le profil créé (pas de réseau enregistré avec un mauvais mot de passe).
QString joinWifi(const QString &ssid, const QString &kind, const QString &password);
// Appareils Bluetooth détectés (sortie de « bluetoothctl devices »), hors appareils associés
// et appareils sans nom.
QVariantList nearbyBluetooth(const QString &devices, const QStringList &paired);
bool validAddress(const QString &address);
}
