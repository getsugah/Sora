// Batterie lue directement dans /sys/class/power_supply (sans UPower) : pourcentage, état,
// consommation, temps restant ou de charge, santé et cycles. SORA_POWER_SUPPLY remplace le
// dossier pour les essais. Sans batterie : table vide.
#pragma once
#include <QDir>
#include <QFile>
#include <QVariantMap>
#include <algorithm>
#include <cmath>

inline QVariantMap readBattery(QString root = {}) {
    if (root.isEmpty()) root = qEnvironmentVariable("SORA_POWER_SUPPLY", QStringLiteral("/sys/class/power_supply"));
    const QDir dir(root);
    for (const auto &entry : dir.entryList({"BAT*"}, QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
        const QString base = dir.filePath(entry) + "/";
        auto text = [&](const char *name) {
            QFile f(base + name);
            return f.open(QIODevice::ReadOnly) ? QString::fromLatin1(f.readAll()).trimmed() : QString();
        };
        auto number = [&](const char *name) {
            bool ok = false;
            const double v = text(name).toDouble(&ok);
            return ok ? v : -1.0;
        };
        if (text("present") == "0") continue;
        const double capacity = number("capacity");
        if (capacity < 0) continue;
        // Énergie en µWh, ou charge en µAh convertie avec la tension (µV).
        const double volts = number("voltage_now") > 0 ? number("voltage_now") / 1e6 : -1;
        auto energy = [&](const char *e, const char *c) {
            if (number(e) >= 0) return number(e);
            return number(c) >= 0 && volts > 0 ? number(c) * volts : -1.0;
        };
        const double now = energy("energy_now", "charge_now");
        const double full = energy("energy_full", "charge_full");
        const double design = energy("energy_full_design", "charge_full_design");
        double power = number("power_now");
        if (power < 0 && number("current_now") >= 0 && volts > 0) power = number("current_now") * volts;
        power = std::abs(power);

        const QString status = text("status");
        const QString state = status == "Charging" ? "charging" : status == "Discharging" ? "discharging"
                            : status == "Full" ? "full" : "idle";   // « Not charging » : branchée, sans charge
        int minutes = -1;
        if (power > 1e5 && now >= 0) {   // au-dessous de 0,1 W, l'estimation n'a pas de sens
            if (state == "discharging") minutes = int(now / power * 60);
            else if (state == "charging" && full > now) minutes = int((full - now) / power * 60);
        }
        if (minutes > 48 * 60) minutes = -1;
        QVariantMap map{{"percent", int(std::lround(std::clamp(capacity, 0.0, 100.0)))}, {"state", state},
                        {"watts", power > 0 ? std::round(power / 1e5) / 10 : -1.0}, {"minutes", minutes},
                        {"health", full > 0 && design > 0 ? int(std::lround(std::min(100.0, full / design * 100))) : -1},
                        {"cycles", int(number("cycle_count") > 0 ? number("cycle_count") : -1)}};
        return map;
    }
    return {};
}
