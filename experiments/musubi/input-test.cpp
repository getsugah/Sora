#include "../common/inputtarget.h"

int main() {
    const QVariantMap mouse{{"name", "Souris"}, {"path", "/event1"}, {"naturalScroll", false}};
    const QVariantMap hw{{"pointers", QVariantList{mouse}}, {"layouts", QVariantList{"Français", "Anglais"}}};
    QVariantMap cmd{{"index", 0}, {"key", "naturalScroll"}, {"pointerPath", "/event1"}, {"pointerName", "Souris"}};
    if (!matchesInput(hw, cmd)) return 1;
    for (const auto &field : {"pointerPath", "pointerName", "index", "key"}) {
        auto stale = cmd;
        stale[field] = 4;
        if (matchesInput(hw, stale)) return 2;
    }
    cmd["key"] = "tapToClick";
    if (matchesInput(hw, cmd)) return 3;
    cmd = {{"index", 1}, {"key", "layout"}, {"layoutName", "Anglais"}};
    if (!matchesInput(hw, cmd)) return 4;
    cmd["index"] = 0;
    return matchesInput(hw, cmd) ? 5 : 0;
}
