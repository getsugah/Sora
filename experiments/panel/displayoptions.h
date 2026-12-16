#pragma once
#include <QRegularExpression>
#include <QVariantMap>
#include <algorithm>

namespace DisplayOptions {
// libkscreen 6 on Debian omits these properties from -j. Only accept
// recognized states from the C locale, associated with the same connector.
inline QVariantMap capabilities(QString report) {
    report.remove(QRegularExpression("\\x1b\\[[0-9;]*m"));
    QVariantMap result;
    QString name;
    for (auto line : report.split('\n')) {
        line = line.simplified();
        if (line.startsWith("Output:")) {
            name = line.section(' ', 2, 2);
            continue;
        }
        if (name.isEmpty()) continue;
        auto fields = result[name].toMap();
        const auto value = line.section(": ", 1).section(' ', 0, 0).toLower();
        if (line.startsWith("Vrr:") && QStringList{"never","automatic","always"}.contains(value))
            fields["vrrpolicy"] = value;
        if (value == "enabled" || value == "disabled") {
            if (line.startsWith("HDR:")) fields["hdr"] = value == "enabled" ? "enable" : "disable";
            if (line.startsWith("Wide Color Gamut:")) fields["wcg"] = value == "enabled" ? "enable" : "disable";
        }
        result[name] = fields;
    }
    return result;
}
inline QString position(const QVariantMap &row) {
    auto p = row.value("pos").toMap();
    return p["x"].toString() + "," + p["y"].toString();
}
inline QString rotation(int r) {
    return QMap<int,QString>{{1,"none"},{2,"left"},{4,"inverted"},{8,"right"}}.value(r);
}
inline QString property(const QVariantMap &row, const QString &key) {
    if (key == "position") return position(row);
    if (key == "rotation") return rotation(row.value(key).toInt());
    if (key == "mode") return row.value("currentModeId").toString();
    if (key == "scale") return QString::number(row.value(key).toDouble());
    return row.value(key).toString();
}
inline QString prefix(const QVariantMap &row) {
    return "output." + row.value("name").toString() + ".";
}
inline bool matches(const QVariantList &outputs, const QStringList &args) {
    for (const auto &arg : args) {
        bool found = false;
        for (const auto &out : outputs) {
            const auto row = out.toMap();
            const auto start = prefix(row);
            if (!arg.startsWith(start)) continue;
            const auto key = arg.mid(start.size()).section('.', 0, 0);
            if (arg == start + key + "." + property(row, key)) { found = true; break; }
        }
        if (!found) return false;
    }
    return !args.isEmpty();
}
// Après un changement de définition ou de zoom d'un écran : les écrans restent bord à bord, dans
// le même ordre, sur l'axe où ils sont alignés (sinon ils se chevauchent ou laissent un vide).
// Renvoie les positions à appliquer, vide pour un seul écran.
inline QStringList realign(QVariantList outputs, int changed, QVariantMap size, double scale) {
    if (outputs.size() < 2 || changed < 0 || changed >= outputs.size()) return {};
    auto row = outputs[changed].toMap();
    row["size"] = size;
    row["scale"] = scale;
    outputs[changed] = row;
    int spanX = 0, spanY = 0;
    for (const auto &a : outputs)
        for (const auto &b : outputs) {
            const auto p = a.toMap()["pos"].toMap(), q = b.toMap()["pos"].toMap();
            spanX = qMax(spanX, qAbs(p["x"].toInt() - q["x"].toInt()));
            spanY = qMax(spanY, qAbs(p["y"].toInt() - q["y"].toInt()));
        }
    const bool vertical = spanY > spanX;
    std::stable_sort(outputs.begin(), outputs.end(), [vertical](auto a, auto b) {
        const auto x = a.toMap()["pos"].toMap(), y = b.toMap()["pos"].toMap();
        const auto axis = vertical ? "y" : "x";
        return x.value(axis).toInt() < y.value(axis).toInt();
    });
    QStringList args;
    int offset = 0;
    for (const auto &out : outputs) {
        const auto r = out.toMap();
        args << prefix(r) + "position." + QString::number(vertical ? 0 : offset)
             + "," + QString::number(vertical ? offset : 0);
        const int length = r["size"].toMap().value(vertical ? "height" : "width").toInt();
        const double s = r["scale"].toDouble();
        if (length <= 0 || s <= 0) return {};
        offset += qRound(length / s);
    }
    return args;
}
// Place the selected screen first, then retain spatial order for the others.
inline QStringList arrange(QVariantList outputs, int first, bool vertical) {
    if (outputs.size() < 2 || first < 0 || first >= outputs.size()) return {};
    const auto anchor = outputs.takeAt(first);
    std::stable_sort(outputs.begin(), outputs.end(), [vertical](auto a, auto b) {
        const auto x = a.toMap()["pos"].toMap(), y = b.toMap()["pos"].toMap();
        const auto axis = vertical ? "y" : "x";
        return x.value(axis).toInt() < y.value(axis).toInt();
    });
    outputs.prepend(anchor);
    QStringList args;
    int offset = 0;
    for (const auto &out : outputs) {
        auto row = out.toMap();
        args << prefix(row) + "position." + QString::number(vertical ? 0 : offset)
             + "," + QString::number(vertical ? offset : 0);
        const auto size = row["size"].toMap();
        const int length = size.value(vertical ? "height" : "width").toInt();
        if (length <= 0) return {};
        const auto scale = row["scale"].toDouble();
        if (scale <= 0) return {};
        offset += qRound(length / scale);
    }
    return args;
}
}
