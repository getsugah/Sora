#include "backup.h"
#include <QTemporaryDir>
int main() {
    auto state = QJsonDocument::fromJson(R"({
        "destination":{"available":true,"value":"uuid:abc","options":[{"value":"uuid:abc"}]},
        "backup_now":{"available":true},"restore_all":{"available":false},
        "snapshots":{"available":true,"rows":[{"action":{"item":"open_folder","value":"/media/copie"}}]},
        "keep":{"available":true},"auto":{"available":true,"value":false},
        "system_snapshots":{"available":true,"rows":[{"action":{"item":"restore_snapshot","value":"414"},"more":[{"item":"delete_snapshot","value":"414"}]},
            {"more":[{"item":"delete_snapshot","value":"12"}]}]},
        "previous_systems":{"available":true,"rows":[{"action":{"item":"forget_system","value":"@rootfs-avant-20261224-001500"}}]},
        "create_snapshot":{"available":true},"snapshot_timeline":{"available":true,"value":true},"home_timeline":{"available":false,"value":true}
    })").toVariant().toMap();
    auto cmd = [&](QString id,QString value){return Backup::command(state,id,value);};
    if (cmd("backup_now","uuid:abc").size()!=3 || !cmd("backup_now","uuid:xyz").isEmpty()) return 1;
    if (!cmd("restore_all","uuid:abc").isEmpty() || !cmd("destination","uuid:other").isEmpty()) return 2;
    if (cmd("open_folder","/media/copie").size()!=4 || !cmd("open_folder","/etc").isEmpty()) return 3;
    if (!cmd("keep","2").isEmpty() || !cmd("keep","61").isEmpty() || cmd("keep","14").size()!=4) return 4;
    if (cmd("auto","on").size()!=4 || !cmd("auto","off").isEmpty()) return 5;
    if (cmd("restore_snapshot","414").size()!=4 || !cmd("restore_snapshot","12").isEmpty() || !cmd("restore_snapshot","999").isEmpty()) return 9;
    if (cmd("delete_snapshot","12").size()!=4 || !cmd("delete_snapshot","413").isEmpty()) return 10;
    if (cmd("forget_system","@rootfs-avant-20261224-001500").size()!=4 || !cmd("forget_system","@rootfs").isEmpty()) return 11;
    if (cmd("create_snapshot","  Avant   essai ").value(3)!="Avant essai" || !cmd("create_snapshot","-x").isEmpty()
        || !cmd("create_snapshot",QString(81,'a')).isEmpty() || cmd("create_snapshot","").size()!=4) return 12;
    if (cmd("snapshot_timeline","off").size()!=4 || !cmd("snapshot_timeline","on").isEmpty() || !cmd("home_timeline","off").isEmpty()) return 13;
    if (!cmd("keep_snapshot","").isEmpty()) return 14;
    state["keep_snapshot"] = QVariantMap{{"available",true}};
    if (cmd("keep_snapshot","").size()!=3 || !cmd("keep_snapshot","--oui").isEmpty()) return 15;
    QTemporaryDir tmp;
    if (!tmp.isValid() || !QDir(tmp.path()).mkdir("nested")) return 6;
    if (Backup::validFolder(tmp.filePath("nested"),tmp.path()) || Backup::validFolder(tmp.path(),tmp.path())) return 7;
    if (!Backup::validFolder(tmp.path(),tmp.filePath("nested"))) return 8;
    return 0;
}
