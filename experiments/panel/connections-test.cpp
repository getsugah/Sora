#include "../common/connectiontarget.h"
// Contrôles de connections.cpp. Avec SORA_WIFI_SSID et SORA_WIFI_PASSWORD (point d'accès
// de test, par exemple mac80211_hwsim + hostapd), essaie aussi une vraie connexion :
// mauvais mot de passe refusé sans profil laissé, puis bon mot de passe accepté.
#include "connections.h"
#include <QCoreApplication>
#include <QProcess>
#include <QVariantMap>
#include <cstdio>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "ÉCHEC %s:%d %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)

static int profiles(const QString &ssid) {
    QProcess p;
    p.start("nmcli", {"-t", "-f", "NAME", "connection", "show"});
    p.waitForFinished();
    return QString::fromUtf8(p.readAllStandardOutput()).split('\n').count(ssid);
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    using namespace Connections;
    const QVariantMap hw{{"available", nearby(" :Sora:90:WPA2", {})},
                         {"paired", QVariantList{QVariantMap{{"id", "casque"}}}}};
    QVariantMap join{{"key", "join"}, {"target", "Sora"}, {"security", "psk"}, {"index", 0}};
    CHECK(matchesConnection(hw, join));
    join["security"] = "open";
    CHECK(!matchesConnection(hw, join));
    join["security"] = "psk";
    join["target"] = "Autre";
    CHECK(!matchesConnection(hw, join));
    QVariantMap forget{{"key", "forget"}, {"wifi", false}, {"index", 0}, {"target", "casque"}};
    CHECK(matchesConnection(hw, forget));
    forget["index"] = 1;
    CHECK(!matchesConnection(hw, forget));
    CHECK(terse(R"( :Café\: étage 2:70:WPA2)") == QStringList({" ", "Café: étage 2", "70", "WPA2"}));
    CHECK(security("") == "open" && security("--") == "open");
    CHECK(security("WPA1 WPA2") == "psk" && security("WPA2 WPA3") == "psk" && security("WPA3") == "sae");
    CHECK(security("WPA2 802.1X").isEmpty() && security("WEP").isEmpty());
    const auto list = nearby(" :Maison:40:WPA2\n :Maison:80:WPA2\n:Voisin:60:\n:Bureau:90:WPA2 802.1X\n:Connu:99:WPA2\n::50:WPA2\n", {"Connu"});
    CHECK(list.size() == 3);
    CHECK(list[0].toMap()["ssid"] == "Bureau" && !list[0].toMap()["supported"].toBool());
    CHECK(list[1].toMap()["ssid"] == "Maison" && list[1].toMap()["signal"] == 80 && list[1].toMap()["secure"].toBool());
    CHECK(list[2].toMap()["ssid"] == "Voisin" && !list[2].toMap()["secure"].toBool());
    CHECK(checkPassword("psk", "court").size() && checkPassword("psk", "assez-long").isEmpty());
    CHECK(checkPassword("open", "").isEmpty() && checkPassword("", "x").size());
    CHECK(joinWifi("X", "psk", "court").contains("8 à 63"));
    CHECK(validAddress("AA:BB:CC:00:11:22") && !validAddress("aa:bb") && !validAddress("AA:BB:CC:00:11:22; rm"));
    const auto bt = nearbyBluetooth("Device AA:BB:CC:00:11:22 Manette Xbox\nDevice 11:22:33:44:55:66 Casque\n"
                                    "Device 22:33:44:55:66:77 22-33-44-55-66-77\nDevice 33:44:55:66:77:88 \n", {"11:22:33:44:55:66"});
    CHECK(bt.size() == 1 && bt[0].toMap()["name"] == "Manette Xbox");
    std::printf("SORA_CONNECTIONS_PARSE_OK\n");

    const QString ssid = qEnvironmentVariable("SORA_WIFI_SSID"), password = qEnvironmentVariable("SORA_WIFI_PASSWORD");
    if (ssid.isEmpty()) return 0;
    const int before = profiles(ssid);
    const QString refused = joinWifi(ssid, "psk", "mauvais-mot-de-passe");
    std::printf("mauvais mot de passe : %s\n", qPrintable(refused));
    CHECK(refused.contains("mot de passe refusé"));
    CHECK(profiles(ssid) == before);
    const QString joined = joinWifi(ssid, "psk", password);
    std::printf("bon mot de passe : %s\n", joined.isEmpty() ? "connecté" : qPrintable(joined));
    CHECK(joined.isEmpty());
    CHECK(profiles(ssid) == before + 1);
    std::printf("SORA_WIFI_JOIN_OK\n");
    return 0;
}
