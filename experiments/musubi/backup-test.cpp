#include "backup.h"
#include <QTemporaryDir>
int main() {
    auto state = QJsonDocument::fromJson(R"({
        "destination":{"available":true,"value":"uuid:abc","options":[{"value":"uuid:abc"}]},
        "backup_now":{"available":true},"restore_all":{"available":false},
        "snapshots":{"available":true,"rows":[{"action":{"item":"open_folder","value":"/media/copie"}}]},
        "keep":{"available":true},"auto":{"available":true,"value":false}
    })").toVariant().toMap();
    auto cmd = [&](QString id,QString value){return Backup::command(state,id,value);};
    if (cmd("backup_now","uuid:abc").size()!=3 || !cmd("backup_now","uuid:xyz").isEmpty()) return 1;
    if (!cmd("restore_all","uuid:abc").isEmpty() || !cmd("destination","uuid:other").isEmpty()) return 2;
    if (cmd("open_folder","/media/copie").size()!=4 || !cmd("open_folder","/etc").isEmpty()) return 3;
    if (!cmd("keep","2").isEmpty() || !cmd("keep","61").isEmpty() || cmd("keep","14").size()!=4) return 4;
    if (cmd("auto","on").size()!=4 || !cmd("auto","off").isEmpty()) return 5;
    QTemporaryDir tmp;
    if (!tmp.isValid() || !QDir(tmp.path()).mkdir("nested")) return 6;
    if (Backup::validFolder(tmp.filePath("nested"),tmp.path()) || Backup::validFolder(tmp.path(),tmp.path())) return 7;
    if (!Backup::validFolder(tmp.path(),tmp.filePath("nested"))) return 8;
    return 0;
}
