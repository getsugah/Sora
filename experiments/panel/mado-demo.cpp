#include <QCoreApplication>
#include <QDBusInterface>
#include <QDBusReply>
#include <QTextStream>
#include <QTimer>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    const auto args = app.arguments();
    QTextStream output(stdout), errors(stderr);
    bool ok = false;
    const int priority = args.size() > 1 ? args[1].toInt(&ok) : 0;
    if ((args.size() > 1 && !ok) || priority < -100 || priority > 100 ||
        (args.size() > 2 && args[2] != "--expire") || args.size() > 3) {
        errors << "Usage : sora-mado-demo [priorité [-100..100]] [--expire]\n";
        return 2;
    }
    const bool abandon = args.contains("--expire");
    QDBusInterface mado("org.sora.Probe", "/Mado", "org.sora.Mado1");
    const QString appId = "org.sora.MadoDemo", activityId = "transfer";
    QVariantMap fields{{"title", "Transfert de démonstration"}, {"description", "Copie de trois fichiers"},
                       {"icon", "folder-download"}, {"priority", priority}, {"ttl", 5u},
                       {"details", QStringList{"Documents → Téléchargements", "3 fichiers"}}, {"progress", -1.0}};
    auto call = [&](const QString &method, const QVariantList &args) {
        const QDBusReply<bool> reply = mado.callWithArgumentList(QDBus::Block, method, args);
        if (reply.isValid() && reply.value()) return true;
        errors << (reply.isValid() ? QStringLiteral("Activité refusée ou expirée.") : reply.error().message()) << Qt::endl;
        return false;
    };
    auto publish = [&] { return call("Publish", {appId, activityId, fields}); };
    if (!publish()) return 1;
    if (abandon) {
        output << "Activité publiée. Elle expirera dans cinq secondes." << Qt::endl;
        return 0;
    }
    int step = -2;
    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, &app, [&] {
        ++step;
        if (step < 0) return;
        if (step > 10) {
            app.exit(call("Close", {appId, activityId}) ? 0 : 1);
            return;
        }
        fields.insert("progress", step / 10.0);
        if (!publish()) app.exit(1);
    });
    timer.start(800);
    return app.exec();
}
