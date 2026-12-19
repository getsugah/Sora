#pragma once
#include <QDateTime>
#include <QLocale>
#include <QTimeZone>
#include <QVariantMap>

inline QVariantMap clockText(const QDateTime &instant, const QString &id, bool twelve, bool seconds) {
    const QTimeZone zone(id.toUtf8());
    if (!zone.isValid()) return {};
    const auto local = instant.toTimeZone(zone);
    const QLocale french(QLocale::French, QLocale::France);
    QString format = twelve ? "h:mm" : "HH:mm";
    if (seconds) format += ":ss";
    if (twelve) format += " AP";
    const int minutes = local.offsetFromUtc() / 60;
    const auto offset = QString("UTC%1%2:%3").arg(minutes < 0 ? "-" : "+")
        .arg(qAbs(minutes) / 60, 2, 10, QChar('0')).arg(qAbs(minutes) % 60, 2, 10, QChar('0'));
    return {{"time", french.toString(local.time(), format)},
            {"date", french.toString(local.date(), "dddd d MMMM yyyy")}, {"offset", offset}};
}
