#include "disksettings.h"
int main() {
    const auto data = QJsonDocument::fromJson(R"({
        "disks":{"available":true,"rows":[{"more":[{"item":"selftest","value":"/dev/sda"}]}]},
        "mounts":{"available":true,"rows":[{"action":{"item":"mount_on","value":"1234"}}]},
        "smartd":{"available":true,"value":false}
    })").toVariant().toMap();
    auto cmd = [&](QString id, QString value){ return DiskSettings::command(data,id,value); };
    if (cmd("selftest","/dev/sda") != QStringList{"run","kura","selftest","/dev/sda"}) return 1;
    if (cmd("mount_on","1234").size()!=4 || !cmd("mount_off","1234").isEmpty()) return 2;
    if (!cmd("selftest","/dev/sdb").isEmpty() || !cmd("mount_on","--all").isEmpty()) return 3;
    if (cmd("smartd","on").size()!=4 || !cmd("smartd","off").isEmpty()) return 4;
    return 0;
}
