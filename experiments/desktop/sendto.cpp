#include "sendto.h"
#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QVariantMap>

QVariantList SendTo::entries() {
    const QString path = QStandardPaths::locate(QStandardPaths::GenericDataLocation,
                                                "kio/servicemenus/hashi-envoyer.desktop");
    QFile file(path);
    if (path.isEmpty() || !file.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    QVariantList out;
    QString name, exec;
    bool action = false;
    auto flush = [&] {
        if (action && !name.isEmpty() && !exec.isEmpty()) out.append(QVariantMap{{"label", name}, {"exec", exec}});
        name.clear(); exec.clear();
    };
    for (const auto &raw : QString::fromUtf8(file.readAll()).split('\n')) {
        const auto line = raw.trimmed();
        if (line.startsWith('[')) { flush(); action = line.startsWith("[Desktop Action "); continue; }
        if (line.startsWith("Name=")) name = line.mid(5);
        else if (line.startsWith("Exec=")) exec = line.mid(5);
    }
    flush();
    return out;
}

QStringList SendTo::split(const QString &exec) {
    QStringList args;
    QString current;
    bool quoted = false, started = false;
    for (int i = 0; i < exec.size(); ++i) {
        const QChar c = exec[i];
        if (quoted) {
            if (c == '\\' && i + 1 < exec.size()) current += exec[++i];
            else if (c == '"') quoted = false;
            else current += c;
        } else if (c == '"') { quoted = true; started = true; }
        else if (c.isSpace()) { if (started) { args << current; current.clear(); started = false; } }
        else { current += c; started = true; }
    }
    if (started) args << current;
    return args;
}

QString SendTo::run(const QString &exec, const QStringList &paths) {
    if (paths.isEmpty()) return "Aucun élément à envoyer.";
    QStringList args;
    for (const auto &arg : split(exec)) {
        if (arg == "%F" || arg == "%U") args << paths;
        else if (arg == "%f" || arg == "%u") args << paths.first();
        else if (arg.size() == 2 && arg[0] == '%') continue;  // autres codes : ignorés
        else args << QString(arg).replace("%%", "%");
    }
    if (args.isEmpty()) return "Commande d’envoi invalide.";
    const QString program = args.takeFirst();
    return QProcess::startDetached(program, args) ? QString() : "Hashi n’a pas pu démarrer.";
}
