#include "bootsettings.h"
int main() {
    auto state = QJsonDocument::fromJson(R"({
        "timeout":{"available":true},"quiet":{"available":true,"value":true},
        "default_entry":{"available":true},"splash":{"available":false},
        "kernels":{"available":true,"rows":[{"title":"active"},{"title":"next"},
        {"title":"old","action":{"item":"remove_kernel","value":"old"}}]}
    })").toVariant().toMap();
    auto cmd = [&](QString key, QString value){return BootSettings::command(state,key,value);};
    if (cmd("timeout","1") != QStringList{"set","hajime","timeout","1.0"}) return 1;
    for (QString value : {"0","31","1.5","bad"}) if (!cmd("timeout",value).isEmpty()) return 2;
    for (QString value : {"active","next","other"}) if (!cmd("remove_kernel",value).isEmpty()) return 3;
    if (cmd("remove_kernel","old") != QStringList{"run","hajime","remove_kernel","old"}) return 4;
    if (cmd("quiet","off").isEmpty() || !cmd("splash","on").isEmpty()) return 5;
    if (!cmd("default_entry","invalid").isEmpty() || cmd("default_entry","dernier").isEmpty()) return 6;
    return 0;
}
