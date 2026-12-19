#include "maintenance.h"
int main() {
    auto state = QJsonDocument::fromJson(R"({"failed":{"available":true,"rows":[{"action":{"item":"restart_unit","value":"demo.service"}}]},
      "swappiness":{"available":true},"zram_algo":{"available":true},"fstrim":{"available":true,"value":true},
      "repair":{"available":false},"clean_packages":{"available":true}})").toVariant().toMap();
    auto groups = QJsonDocument::fromJson(R"([{"items":[{"id":"restart_unit"},{"id":"report","type":"action"},
      {"id":"repair","type":"action"},{"id":"clean_packages","type":"action"},{"id":"fstrim","type":"toggle"},
      {"id":"swappiness","min":0,"max":200,"step":10},{"id":"zram_algo","options":[{"value":"zstd"}]}]}])").toVariant().toList();
    auto cmd = [&](QString k,QString v={}){return Maintenance::command(state,groups,k,v);};
    if (cmd("report").size()!=3 || !cmd("repair").isEmpty() || cmd("clean_packages").size()!=3) return 1;
    if (cmd("restart_unit","demo.service").size()!=4 || !cmd("restart_unit","other.service").isEmpty()) return 2;
    if (cmd("swappiness","0").value(3)!="0.0" || !cmd("swappiness","5").isEmpty() || !cmd("swappiness","210").isEmpty()) return 3;
    if (cmd("zram_algo","zstd").size()!=4 || !cmd("zram_algo","other").isEmpty()) return 4;
    if (cmd("fstrim","off").size()!=4 || !cmd("fstrim","on").isEmpty() || !cmd("install_updates").isEmpty()) return 5;
    return 0;
}
