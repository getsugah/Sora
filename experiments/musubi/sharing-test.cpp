#include "sharing.h"
#include <QTemporaryDir>
int main() {
    auto state = QJsonDocument::fromJson(R"({
        "hostname":{"available":true},"ssh":{"available":true,"value":true},
        "ssh_root":{"available":true},"usershares":{"available":false},
        "share_folder":{"available":true},"my_shares":{"available":true,"rows":[{"action":{"item":"unshare","value":"Photos"}}]}
    })").toVariant().toMap();
    auto cmd = [&](QString k,QString v){return Sharing::command(state,k,v);};
    if (cmd("ssh_root","yes").value(3)!="\"yes\"" || !cmd("ssh_root","invalid").isEmpty()) return 1;
    if (cmd("hostname","123").value(3)!="\"123\"" || !cmd("hostname","bad name").isEmpty()) return 2;
    if (!cmd("usershares","on").isEmpty() || !cmd("ssh","on").isEmpty() || cmd("ssh","off").size()!=4) return 3;
    if (!cmd("open_network","sftp://user:secret@host/").isEmpty() || !cmd("open_network","file:///tmp").isEmpty()) return 4;
    if (cmd("open_network",R"(\\salon\Photos)").value(3)!="smb://salon/Photos") return 5;
    if (cmd("unshare","Photos").size()!=4 || !cmd("unshare","unknown").isEmpty()) return 6;
    QTemporaryDir tmp;
    if (!tmp.isValid() || cmd("share_folder",tmp.path()).size()!=4 || !cmd("share_folder","/").isEmpty()) return 7;
    return 0;
}
