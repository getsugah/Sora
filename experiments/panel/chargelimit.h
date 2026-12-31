#pragma once
// Limite de charge de la batterie, quand le micrologiciel la propose :
// - IdeaPad et Yoga (ideapad_acpi) : conservation_mode, charge arrêtée vers 60 % ;
// - autres portables (ThinkPad, ASUS, Dell…) : charge_control_end_threshold, réglé à 80 %.
// Lecture directe ; écriture par sora-charge-limit sous pkexec (org.sora.battery.policy, sans mot
// de passe pour la session active : réglage sans danger). SORA_CHARGE_LIMIT_ROOT (essais) remplace /sys.
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>

struct ChargeLimit {
    QString file;     // vide : non pris en charge
    int level = 0;    // charge maximale annoncée, en %
    bool on = false;
};

inline ChargeLimit readChargeLimit() {
    const QString root = qEnvironmentVariable("SORA_CHARGE_LIMIT_ROOT", QStringLiteral("/sys"));
    auto value = [](const QString &path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? QString::fromLatin1(f.readAll()).trimmed() : QString();
    };
    const QDir ideapad(root + "/bus/platform/drivers/ideapad_acpi");
    for (const auto &dev : ideapad.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString file = ideapad.filePath(dev + "/conservation_mode");
        if (QFile::exists(file)) return {file, 60, value(file) == "1"};
    }
    const QDir supplies(root + "/class/power_supply");
    for (const auto &bat : supplies.entryList({"BAT*"}, QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
        const QString file = supplies.filePath(bat + "/charge_control_end_threshold");
        bool ok = false;
        const int v = value(file).toInt(&ok);
        if (ok) return {file, 80, v > 0 && v < 100};
    }
    return {};
}

// Renvoie vide si réussi, sinon la raison.
inline QString setChargeLimit(bool on) {
    if (readChargeLimit().file.isEmpty()) return QStringLiteral("Limite de charge non prise en charge.");
    QString helper = qEnvironmentVariable("SORA_CHARGE_LIMIT_HELPER");
    QStringList args{on ? "on" : "off"};
    QString program = helper;
    if (helper.isEmpty()) {
        program = QStandardPaths::findExecutable("pkexec");
        args.prepend("/usr/lib/sora/sora-charge-limit");
    }
    QProcess p;
    p.start(program, args);
    if (!p.waitForFinished(30000) || p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0)
        return QStringLiteral("Impossible de modifier la limite de charge.");
    return readChargeLimit().on == on ? QString() : QStringLiteral("Le micrologiciel a refusé la limite de charge.");
}
