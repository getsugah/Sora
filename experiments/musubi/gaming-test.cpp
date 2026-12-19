#include "gaming.h"
int main() {
    auto state = QJsonDocument::fromJson(R"({
      "install_steam":{"available":false,"value":true},"proton_ge":{"available":false},
      "tools":{"available":true,"rows":[{"action":{"item":"remove_tool","value":"GE-Proton10"}}]},
      "precharge_games":{"available":true,"rows":[{"action":{"item":"precharge_set","value":"123:on"}}]},
      "scheduler":{"available":true},"multiarch":{"available":true,"value":false},"vulkan_tools":{"available":true}
    })").toVariant().toMap();
    auto groups = QJsonDocument::fromJson(R"([{"items":[{"id":"scheduler","options":[{"value":"normal"}]}]}])").toVariant().toList();
    auto cmd = [&](QString id,QString value={}){return Gaming::command(state,groups,id,value);};
    if (!cmd("install_steam").isEmpty() || !cmd("proton_ge").isEmpty() || cmd("vulkan_tools").size()!=3) return 1;
    if (cmd("remove_tool","GE-Proton10").size()!=4 || !cmd("remove_tool","other").isEmpty()) return 2;
    if (cmd("precharge_set","123:on").size()!=4 || !cmd("precharge_set","123:off").isEmpty()) return 3;
    if (cmd("scheduler","normal").size()!=4 || !cmd("scheduler","unknown").isEmpty()) return 4;
    if (cmd("multiarch","on").size()!=4 || !cmd("multiarch","off").isEmpty()) return 5;
    return 0;
}
