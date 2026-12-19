#include "xdgsettings.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QDebug>
#define CHECK(test) do { if (!(test)) { qCritical() << #test << __LINE__; return 1; } } while(false)

int main(int argc, char **argv) {
    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    QDir dir(tmp.path());
    for (const auto &name : {"data/applications", "system/autostart", "config", "cache", "share"})
        CHECK(dir.mkpath(name));
    for (const auto &[key, path] : QList<QPair<QByteArray,QString>>{
        {"XDG_CONFIG_HOME","config"}, {"XDG_CONFIG_DIRS","system"}, {"XDG_CACHE_HOME","cache"},
        {"XDG_DATA_HOME","data"}, {"XDG_DATA_DIRS","share"}, {"HOME","."}})
        qputenv(key, dir.filePath(path).toUtf8());
    qputenv("XDG_CURRENT_DESKTOP", "Sora");
    QCoreApplication app(argc, argv);
    auto write = [&](const QString &file, const QByteArray &data) {
        QFile f(dir.filePath(file));
        return f.open(QIODevice::WriteOnly) && f.write(data) == data.size();
    };
    auto read = [&](const QString &file) {
        QFile f(dir.filePath(file));
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    };
    const QByteArray desktop = "[Desktop Entry]\nType=Application\nName=Test\nExec=/bin/true %U\n";
    CHECK(write("system/autostart/base.desktop", desktop));
    CHECK(write("system/autostart/other.desktop", desktop+"OnlyShowIn=GNOME;\n"));
    CHECK(write("system/autostart/hidden.desktop", desktop+"NoDisplay=true\n"));
    CHECK(write("data/applications/editor.desktop", desktop+"MimeType=text/plain;image/png;\n"));
    CHECK(write("data/applications/terminal.desktop", desktop+"Categories=TerminalEmulator;\n"));
    CHECK(write("config/xdg-terminals.list", "# Préférences\nancien.desktop\n"));
    CHECK(write("config/mimeapps.list", "[Default Applications]\nvideo/mp4=ancien.desktop;\n"));
    XdgSettings settings;
    CHECK(settings.defaults().size() == 9);
    CHECK(settings.setDefault(4,"editor.desktop").isEmpty());
    auto mime = read("config/mimeapps.list");
    CHECK(mime.contains("video/mp4=ancien.desktop"));
    for (const auto &type : {"image/png","image/jpeg","image/webp","image/gif"})
        CHECK(mime.contains(QByteArray(type)+"=editor.desktop"));
    CHECK(settings.defaults()[4].toMap()["current"] == "editor.desktop");
    CHECK(!settings.setDefault(4,"terminal.desktop").isEmpty());
    CHECK(settings.setDefault(8,"terminal.desktop").isEmpty());
    const auto terms = read("config/xdg-terminals.list");
    CHECK(terms.startsWith("terminal.desktop\n") && terms.contains("ancien.desktop") && terms.contains("# Préférences"));
    CHECK(settings.startup().size() == 1);
    CHECK(settings.enable("base.desktop", false).isEmpty());
    CHECK(!settings.startup().first().toMap()["active"].toBool());
    CHECK(settings.enable("base.desktop", true).isEmpty());
    CHECK(settings.startup().first().toMap()["active"].toBool());
    CHECK(read("system/autostart/base.desktop") == desktop);
    CHECK(!settings.remove("base.desktop").isEmpty());
    CHECK(!settings.remove("../base.desktop").isEmpty());
    CHECK(!settings.add("../editor.desktop").isEmpty());
    CHECK(settings.add("editor.desktop").isEmpty());
    CHECK(!settings.add("editor.desktop").isEmpty());
    CHECK(settings.startup().size() == 2);
    CHECK(settings.enable("editor.desktop", false).isEmpty());
    CHECK(settings.remove("editor.desktop").isEmpty());
    CHECK(settings.startup().size() == 1);
    CHECK(!read("data/applications/editor.desktop").isEmpty());
    return 0;
}
