#include "../common/displaytarget.h"
#include <QCoreApplication>

int main() {
    QVariantMap display{{"name", "DP-1"}, {"scale", 1.0}, {"currentModeId", "2"},
                        {"modes", QVariantList{QVariantMap{{"id", "3"}}}}};
    QVariantMap hw{{"screens", QVariantList{display}}};
    QVariantMap cmd{{"index", 0}, {"screenName", "DP-1"}, {"key", "display"}, {"mode", 0},
                    {"previousScale", 1.0}, {"previousMode", "2"}, {"modeId", "3"}};
    if (!matchesDisplay(hw, cmd)) return 1;
    for (const auto &key : {"index", "screenName", "mode", "previousScale", "previousMode", "modeId"}) {
        auto stale = cmd;
        stale[key] = 9;
        if (matchesDisplay(hw, stale)) return 2;
    }
    cmd["key"] = "screenOption";
    if (!matchesDisplay(hw, cmd)) return 3;
    cmd["screenName"] = "DP-2";
    return matchesDisplay(hw, cmd) ? 4 : 0;
}
