// Essais de Kioku sans le shell : seulement l'objet /Kioku du service org.sora.Probe.
// Réouverture simulée : une application « essai.* » est rouverte en lançant sora-client.
#include "../panel/kioku.h"
#include <QCoreApplication>
#include <QProcess>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    const QString client = QCoreApplication::applicationDirPath() + "/sora-client";
    KiokuMemories kioku([client](const QString &appId, bool) {
        if (!appId.startsWith("essai.")) return false;
        return QProcess::startDetached(client, {"R", appId});
    });
    auto bus = QDBusConnection::sessionBus();
    if (!bus.registerObject("/Kioku", &kioku, QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllProperties)
        || !bus.registerService("org.sora.Probe")) return 3;
    return app.exec();
}
