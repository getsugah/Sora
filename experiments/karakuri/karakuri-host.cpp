// Essais de Karakuri sans le shell : seulement l'objet /Karakuri du service org.sora.Probe,
// progression écrite dans le journal.
#include "../panel/karakuri.h"
#include <QDBusConnection>
#include <QGuiApplication>
#include <QJsonDocument>

int main(int argc, char **argv) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    KarakuriFolders karakuri([](const QVariantMap &fields) {
        if (!fields.isEmpty()) qInfo("SORA_KARAKURI_PROGRESS %s", qUtf8Printable(fields.value("description").toString()));
    });
    auto bus = QDBusConnection::sessionBus();
    if (!bus.registerObject("/Karakuri", &karakuri, QDBusConnection::ExportAllSlots) || !bus.registerService("org.sora.Probe")) return 3;
    return app.exec();
}
