#include "peripheralsettings.h"
int main() {
    auto state = QJsonDocument::fromJson(R"({
        "connected":{"available":true,"rows":[{"action":{"item":"test","value":"/dev/input/event8"},
        "more":[{"item":"rumble","value":"/dev/input/event8"}]}]},
        "udev_rules":{"available":false,"value":true},"xone":{"available":true,"value":false},
        "ecran_3_volume":{"available":true},"ecran_3_entree":{"available":true}
    })").toVariant().toMap();
    auto groups = QJsonDocument::fromJson(R"([{"items":[
        {"id":"ecran_3_volume","type":"number","min":0,"max":50},
        {"id":"ecran_3_entree","type":"choice","options":[{"value":"11"}]}]}])").toVariant().toList();
    auto cmd = [&](QString id,QString value){return PeripheralSettings::command(state,groups,id,value);};
    if (cmd("test","/dev/input/event8").size()!=4 || cmd("rumble","/dev/input/event8").size()!=4) return 1;
    if (!cmd("test","/dev/input/event7").isEmpty() || !cmd("rumble","/dev/sda").isEmpty()) return 2;
    if (!cmd("udev_rules","off").isEmpty() || cmd("xone","on").isEmpty()) return 3;
    if (cmd("ecran_3_volume","1").value(3)!="1.0" || !cmd("ecran_3_volume","51").isEmpty()) return 4;
    if (cmd("ecran_3_entree","11").value(3)!="\"11\"" || !cmd("ecran_3_entree","12").isEmpty()) return 5;
    return 0;
}
