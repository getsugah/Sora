#include "services.h"
int main() {
    auto files = QJsonDocument::fromJson(R"([
        {"unit_file":"demo.service","state":"enabled"},
        {"unit_file":"dbus.service","state":"enabled"},
        {"unit_file":"off.service","state":"disabled"},
        {"unit_file":"test@.service","state":"disabled"},
        {"unit_file":"hidden.service","state":"masked"}])").toVariant().toList();
    auto units = QJsonDocument::fromJson(R"([
        {"unit":"demo.service","active":"active","sub":"running"},
        {"unit":"dbus.service","active":"active","sub":"running"},
        {"unit":"bad.service","active":"failed"}])").toVariant().toList();
    const auto items = Services::session(files,units);
    const auto rows = items.value("all_services").toMap().value("rows").toList();
    if (rows.size()!=6 || items.value("services").toMap().value("rows").toList().size()!=3) return 1;
    auto can = [&](QString v,QString u){return Services::allowed(rows,v,u+".service");};
    if (!can("restart","demo") || !can("stop","demo") || !can("disable","demo") || can("start","demo")) return 2;
    if (can("stop","dbus") || can("disable","dbus") || can("start","test@") || can("start","hidden")) return 3;
    if (!can("start","bad") || !can("enable","off") || can("stop","off") || can("start","unknown")) return 4;
    return 0;
}
