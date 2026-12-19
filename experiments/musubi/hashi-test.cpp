#include "hashi.h"
#include <QTemporaryFile>
int main() {
    auto state = QJsonDocument::fromJson(R"({"active":{"available":true,"value":true},
      "trusted":{"available":true,"rows":[{"action":{"item":"send","value":"peer"}}]},
      "requests":{"available":true,"rows":[{"action":{"item":"pair_accept","value":{"session":"abc"}}}]},
      "transfers":{"available":true,"rows":[{"action":{"item":"cancel","value":12}}]}})").toVariant().toMap();
    QTemporaryFile file;
    if (!file.open()) return 1;
    QStringList files{QFileInfo(file).canonicalFilePath()};
    auto cmd = [&](QString k,QString id){return Hashi::payload(state,k,id,files);};
    if (!cmd("send","unknown").isEmpty() || !cmd("revoke","peer").isEmpty()) return 2;
    if (QJsonDocument::fromJson(cmd("send","peer")).toVariant().toMap().value("input").toStringList()!=files) return 3;
    if (cmd("pair_accept","abc")!=R"({"session":"abc"})" || !cmd("pair_accept","old").isEmpty()) return 4;
    if (cmd("cancel","12")!="12" || !cmd("cancel","13").isEmpty()) return 5;
    files.clear();
    if (!cmd("send","peer").isEmpty() || cmd("active","off")!="false") return 6;
    return 0;
}
