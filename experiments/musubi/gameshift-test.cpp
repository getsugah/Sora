#include "gameshift.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QThread>
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    QTemporaryDir tmp;
    if (!tmp.isValid()) return 1;
    qputenv("XDG_CONFIG_HOME",tmp.path().toUtf8());
    qputenv("HOME",tmp.path().toUtf8());
    QDir home(tmp.path());
    for (auto d : {"bin","Applications","Téléchargements","custom"}) if (!home.mkdir(d)) return 2;
    const auto bin = home.filePath("bin");
    const auto downloads = home.filePath("Téléchargements");
    auto list = [&]{return GameShift::discover(home.path(),{bin},downloads);};
    if (!list().isEmpty()) return 3;
    auto create = [&](QString name,bool exec){
        QFile f(home.filePath(name));
        if (!f.open(QIODevice::WriteOnly)) return false;
        f.write("#!/bin/sh\necho ok > \"$HOME/launched\"\n");
        return !exec || f.setPermissions(QFile::ReadOwner|QFile::ExeOwner);
    };
    if (!create("Applications/GameShift-old.AppImage",false) || !create("Téléchargements/GameShift test.AppImage",true)) return 4;
    if (list().size()!=2 || !list().first().endsWith("test.AppImage")) return 5;
    if (!create("bin/gameshift",true) || list().first()!=bin+"/gameshift") return 6;
    if (!create("custom/GameShift test.AppImage",true)) return 7;
    GameShift gs;
    gs.choose(QUrl::fromLocalFile(home.filePath("custom/GameShift test.AppImage")));
    if (!gs.ready() || !gs.selected().startsWith(home.path()+"/custom/")) return 8;
    gs.launch();
    for (int i=0;i<100 && !home.exists("launched");++i) QThread::msleep(10);
    if (!home.exists("launched")) return 9;
    gs.choose(QUrl::fromLocalFile(home.filePath("Applications/GameShift-old.AppImage")));
    if (gs.ready()) return 10;
    gs.choose(QUrl("https://example.org/GameShift.AppImage"));
    if (gs.message().isEmpty()) return 11;
    return 0;
}
