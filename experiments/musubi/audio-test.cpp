#include "../panel/audiodevices.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>

#define CHECK(x) do { if (!(x)) { qCritical() << #x << __LINE__; return 1; } } while (false)
int main(int argc, char **argv) {
    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    qputenv("XDG_CONFIG_HOME", tmp.path().toUtf8());
    qputenv("XDG_CONFIG_DIRS", tmp.path().toUtf8());
    qputenv("PATH", tmp.path().toUtf8());
    QCoreApplication app(argc, argv);
    QFile fake(tmp.filePath("pactl"));
    CHECK(fake.open(QIODevice::WriteOnly));
    fake.write(R"SH(#!/bin/sh
case "$*" in
get-default-sink) echo alsa_output.usb-headset ;;
get-default-source) echo mic ;;
"-f json list sinks") echo '[{"name":"alsa_output.usb-headset","description":"(null)","active_port":"usb","properties":{"device.vendor.name":"Sony Corp.","device.product.name":"Wireless Headset"},"volume":{"left":{"value":26214}}},{"name":"hdmi","properties":{"node.nick":"R27qe"}}]' ;;
"-f json list sources") echo '[{"name":"mic","mute":true},{"name":"hdmi.monitor"}]' ;;
"set-sink-volume hdmi 30%"|"set-source-mute mic 0"|"set-default-sink hdmi") exit 0 ;;
*) exit 1 ;;
esac
)SH");
    CHECK(fake.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    fake.close();
    AudioDevices a;
    a.refresh();
    CHECK(a.outputs().size() == 2 && a.inputs().size() == 1);
    const QString name = "alsa_output.usb-headset";
    const auto key = AudioDevices::aliasKey(name, "usb");
    CHECK(a.device(true, name)["label"] == "Sony Wireless Headset");
    CHECK(a.device(true, name)["volume"].toInt() == 40);
    CHECK(a.device(false, "mic")["muted"].toBool());
    CHECK(!a.renameDevice(true, name, AudioDevices::aliasKey(name, "other"), "Erreur"));
    CHECK(a.renameDevice(true, name, key, "  Casque télé  "));
    AudioDevices b;
    b.refresh();
    CHECK(b.device(true, name)["label"] == "Casque télé");
    CHECK(b.device(true, "hdmi")["label"] == "R27qe");
    CHECK(b.renameDevice(true, name, key, ""));
    a.refresh();
    CHECK(a.device(true, name)["label"] == "Sony Wireless Headset");
    CHECK(a.setLevel(true, "hdmi", 30) && !a.setLevel(true, "hdmi", 151));
    CHECK(a.setMuted(false, "mic", false));
    CHECK(a.choose(true, "hdmi") && !a.choose(true, "mic"));
    return 0;
}
