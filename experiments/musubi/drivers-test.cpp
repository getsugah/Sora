#include "drivers.h"
int main() {
    auto state = QJsonDocument::fromJson(R"({
        "proposals":{"available":true,"rows":[{"action":{"item":"install_extra","value":"gpu"}},{"title":"Microcode installé"}]},
        "repo_firmware":{"available":true,"value":true},"repo_nonfree":{"available":false},
        "opencl":{"available":true,"value":false},"hip":{"available":true}
    })").toVariant().toMap();
    QVariantMap specs = state;
    for (auto k : {"install","install_extra","opencl_check"}) specs.insert(k,QVariantMap{});
    auto cmd = [&](QString id,QString value = {}){return Drivers::command(state,specs,id,value);};
    if (cmd("install_extra","gpu") != QStringList{"run","kudo","install_extra","gpu"}) return 1;
    if (!cmd("install","gpu").isEmpty() || !cmd("install_extra","other").isEmpty()) return 2;
    if (cmd("repo_firmware","off").size()!=4 || !cmd("repo_nonfree","on").isEmpty()) return 3;
    if (!cmd("opencl","off").isEmpty() || cmd("opencl","on").size()!=4) return 4;
    if (cmd("opencl_check").size()!=3 || cmd("hip").size()!=3) return 5;
    state.clear();
    if (!cmd("install_extra","gpu").isEmpty() || !cmd("hip").isEmpty()) return 6;
    return 0;
}
