#include "displayoptions.h"
#include "devices.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QDebug>

// Only run from test-devices.sh, inside a disposable KWin virtual session.
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (!qEnvironmentVariableIsSet("SORA_VIRTUAL_TEST")) return 2;
    {
        // Cas réel (16 déc. 2026) : 1440p à 115 % puis 100 %, second écran laissé à 2227.
        auto screen = [](QString name, int x, int w, int h, double scale) {
            return QVariantMap{{"name", name}, {"pos", QVariantMap{{"x", x}, {"y", 0}}},
                               {"size", QVariantMap{{"width", w}, {"height", h}}}, {"scale", scale}};
        };
        const QVariantList pair{screen("DP-1", 0, 2560, 1440, 1.15), screen("DP-2", 2227, 1920, 1080, 1)};
        const auto size = QVariantMap{{"width", 2560}, {"height", 1440}};
        const auto args = DisplayOptions::realign(pair, 0, size, 1);
        if (args != QStringList{"output.DP-1.position.0,0", "output.DP-2.position.2560,0"}) return 20;
        // Second écran à gauche : il garde sa place, le principal le suit.
        const QVariantList left{screen("DP-1", 1920, 2560, 1440, 1), screen("DP-2", 0, 1920, 1080, 1)};
        if (DisplayOptions::realign(left, 1, QVariantMap{{"width", 1280}, {"height", 720}}, 1)
            != QStringList{"output.DP-2.position.0,0", "output.DP-1.position.1280,0"}) return 21;
        qInfo() << "Écrans réalignés après changement de taille";
    }
    const auto caps = DisplayOptions::capabilities(
        "\033[01;32mOutput: \033[0;0m1 DP-1\n Vrr: Automatic\n HDR: enabled\n Wide Color Gamut: disabled\n"
        "Output: 2 HDMI-A-1\n Vrr: incapable\n HDR: incapable\n");
    const auto dp = caps["DP-1"].toMap();
    if (dp["vrrpolicy"] != "automatic" || dp["hdr"] != "enable" || dp["wcg"] != "disable"
        || !caps["HDMI-A-1"].toMap().isEmpty()) return 6;
    Devices dev;
    QElapsedTimer clock;
    clock.start();
    int phase = 0;
    QObject::connect(&dev, &Devices::changed, &app, [&] {
        if (dev.busy()) return;
        const auto screens = dev.state()["screens"].toList();
        const auto screen = screens.value(0).toMap();
        const double scale = screen.value("scale").toDouble();
        if (screens.size() != 2 || screen.value("name") != "Virtual-0" ||
            dev.state()["layouts"].toStringList().isEmpty()) { app.exit(3); return; }
        auto second = screens[1].toMap();
        const auto pos = DisplayOptions::position(second);
        if (phase == 0 && scale == 1 && pos == "1280,0") {
            if (dev.screenOption(0,"vrrpolicy","always") || dev.screenOption(0,"hdr","enable")
                || dev.screenOption(1,"arrange","bad")) { app.exit(7); return; }
            phase = 10;
            dev.screenOption(0,"arrange","vertical");
        } else if (phase == 10 && pos == "0,720" && dev.remaining()) {
            phase = 11;
            dev.confirm(false);
        } else if (phase == 11 && pos == "1280,0") {
            phase = 12;
            dev.screenOption(1,"priority","1");
        } else if (phase == 12 && second["priority"] == 1 && dev.remaining()) {
            phase = 13;
            dev.confirm(false);
        } else if (phase == 13 && screen["priority"] == 1) {
            phase = 14;
            dev.screenOption(1,"rotation","left");
        } else if (phase == 14 && second["rotation"] == 2 && dev.remaining()) {
            phase = 15;
            dev.confirm(false);
        } else if (phase == 15 && second["rotation"] == 1) {
            qInfo() << "Disposition, priorité et rotation vérifiées";
            phase = 0;
            ++phase;
            dev.display(0,0,1.25);
        } else if (phase == 1 && scale == 1.25 && dev.remaining() == 15) {
            if (!DisplayOptions::arrange(screens,0,false).contains("output.Virtual-1.position.1024,0")) {
                app.exit(8); return;
            }
            qInfo() << "125 %";
            clock.restart();
            ++phase;
        } else if (phase == 2 && !dev.remaining() && scale == 1 && clock.elapsed() >= 14000) {
            qInfo() << "Retour à 100 %" << clock.elapsed();
            app.quit();
        } else if (phase != 2 || !dev.remaining()) {
            qWarning() << phase << dev.message() << scale;
            app.exit(4);
        }
    });
    QTimer::singleShot(32000, &app, [&] { app.exit(5); });
    dev.refresh();
    return app.exec();
}
