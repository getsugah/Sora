#include "printsettings.h"
int main() {
    auto state = QJsonDocument::fromJson(R"({
        "printers":{"available":true,"rows":[{"action":{"item":"test_page","value":"Laser"}}]},
        "default_printer":{"available":true},"discover":{"available":true},
        "cups":{"available":true,"value":false},"find_scanners":{"available":false}
    })").toVariant().toMap();
    auto found = QJsonDocument::fromJson(R"([{"action":{"item":"add_printer","value":"ipp://printer.local/ipp/print"}}])").toVariant().toList();
    auto cmd = [&](QString id, QString value = {}){ return PrintSettings::command(state,found,id,value); };
    if (cmd("cups") != QStringList{"set","inku","cups","on"}) return 1;
    if (!cmd("find_scanners").isEmpty() || !cmd("test_page","Unknown").isEmpty()) return 2;
    if (cmd("default_printer","Laser") != QStringList{"set","inku","default_printer","Laser"}) return 3;
    if (cmd("add_printer","ipp://printer.local/ipp/print").size()!=4 || !cmd("add_printer","ipp://other").isEmpty()) return 4;
    if (cmd("test_page","Laser").size()!=4 || !cmd("unknown").isEmpty()) return 5;
    return 0;
}
