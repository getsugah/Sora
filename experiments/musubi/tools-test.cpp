#include "tools.h"
int main() {
    auto list = [](const char *json) { return QJsonDocument::fromJson(json).toVariant().toList(); };
    const auto history = list(R"([
      {"id":"a","ok":true,"undone":false,"operation":"apply","value":true,"previous":false},
      {"id":"b","ok":true,"undone":true,"operation":"apply","value":true,"previous":false},
      {"id":"c","ok":true,"undone":false,"operation":"run","value":"0000","previous":"0001"},
      {"id":"d","ok":true,"undone":false,"operation":"apply","value":10,"previous":null},
      {"id":"e","ok":true,"undone":false,"operation":"apply","value":10,"previous":10},
      {"id":"f","ok":false,"undone":false,"operation":"apply","value":true,"previous":false},
      {"id":"g","ok":true,"undone":false,"operation":"undo","value":false,"previous":true},
      {"id":"h","ok":true,"undone":false,"operation":"apply","value":"x"}])");
    if (Tools::undoCommand(history, "a") != QStringList{"undo", "a"} || Tools::undoCommand(history, "g").isEmpty()) return 1;
    for (auto id : {"b", "c", "d", "e", "f", "h", "", "absent"})
        if (!Tools::undoCommand(history, id).isEmpty()) return 2;

    const auto modules = list(R"([
      {"manifest":{"id":"kura"},"status":"installed","reinstallable":true},
      {"manifest":{"id":"inku"},"status":"installed","reinstallable":false},
      {"manifest":{"id":"hashi"},"status":"disabled"},{"manifest":{"id":"sobi"},"status":"available"}])");
    auto allowed = [&](QString op, QString id) { return !Tools::moduleCommand(modules, op, id).isEmpty(); };
    if (!allowed("disable", "kura") || !allowed("remove", "kura") || allowed("remove", "inku") || allowed("enable", "kura")) return 3;
    if (!allowed("enable", "hashi") || allowed("remove", "hashi") || !allowed("install", "sobi") || allowed("disable", "sobi")) return 4;
    if (allowed("install", "absent") || allowed("purge", "kura") || allowed("install", "-y")) return 5;

    // Sortie réelle de musubictl 0.5.4.
    const auto profiles = Tools::parseProfiles(QString::fromUtf8(
        "quotidien      Quotidien\n               Un ordinateur de famille : impression, réseau.\n"
        "                 • inku.cups = activé  Pouvoir imprimer\n                 • mamori.fstrim = activé  Entretien des SSD\n"
        "developpement  Développement\n               Accès à distance.\n                 • tsunagu.ssh = activé  \n"));
    if (profiles.size() != 2) return 6;
    const auto first = profiles[0].toMap();
    const auto settings = first["settings"].toList();
    if (first["id"] != "quotidien" || first["summary"] != "Un ordinateur de famille : impression, réseau." || settings.size() != 2) return 7;
    if (settings[0].toMap() != QVariantMap{{"module","inku"},{"item","cups"},{"value","activé"},{"why","Pouvoir imprimer"}}) return 8;
    if (profiles[1].toMap()["name"] != "Développement" || profiles[1].toMap()["settings"].toList().size() != 1) return 9;
    if (Tools::profileCommand(profiles, "quotidien") != QStringList{"profile", "quotidien", "-y"}
        || !Tools::profileCommand(profiles, "absent").isEmpty() || !Tools::profileCommand({}, "").isEmpty()) return 10;
    if (outcomeText("✔ Module masqué.\n") != "Module masqué." || outcomeText("Profil\n✖ Refus") != "Profil\nÉchec : Refus"
        || outcomeText("✖ Autorisation refusée ou annulée.\n    utilisez sudo") != "Autorisation refusée ou annulée.") return 11;
    return 0;
}
