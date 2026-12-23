#include "hibiki.h"
#include <QCoreApplication>
#include <QFile>
#include <QJSEngine>
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    QJSEngine engine;
    QFile source(argv[1]);
    if (!source.open(QIODevice::ReadOnly) || engine.evaluate(QString::fromUtf8(source.readAll())).isError()) return 1;
    auto test = engine.evaluate(R"JS(
        const links = Object.keys(topics).map(k => ["group",k,k,"icon","description"])
        const cases = [["azerty","input",0],["PipeWire","sound",1],["ssh","tsunagu",2],
                       ["nettoyage","mamori",2],["GRUB","hajime",2],["Vulkan","gaming",1],
                       ["échantillonnage","sound",1],["restaurer","kaeru",1],["snapper","kaeru",2],["BÉPO","input",0]]
        cases.every(c => search(links,c[0]).some(hit => hit[1]===c[1] && hit[5]===c[2]))
    )JS");
    if (test.isError() || !test.toBool()) return 2;
    QVariantMap items{{"adaptive_rate",QVariantMap{{"available",true},{"value",false}}},
                      {"restart_audio",QVariantMap{{"available",true}}},
                      {"pipewire",QVariantMap{{"available",false}}}};
    if (Hibiki::command(items,"adaptive_rate","on").size()!=4 || !Hibiki::command(items,"adaptive_rate","off").isEmpty()) return 3;
    if (Hibiki::command(items,"restart_audio","").size()!=3 || !Hibiki::command(items,"pipewire","").isEmpty()) return 4;
    return 0;
}
