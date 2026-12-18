// Écran de connexion graphique de Sora : client greetd (protocole JSON sur la
// socket GREETD_SOCK), affiché plein écran dans cage. Aucune authentification
// ici : greetd et PAM vérifient le mot de passe, le greeter ne fait que relayer.
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickView>
#include <QScreen>
#include <QTimer>
#include <QtEndian>

class Greetd : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QVariantList users READ users CONSTANT)
    Q_PROPERTY(QVariantList screens READ screens NOTIFY screensChanged)
    Q_PROPERTY(QRect main READ main NOTIFY screensChanged)
public:
    explicit Greetd(QObject *parent = nullptr) : QObject(parent) {
        connect(&socket, &QLocalSocket::readyRead, this, &Greetd::read);
        connect(&socket, &QLocalSocket::errorOccurred, this, [this] {
            if (state != Idle) fail("Le service de connexion ne répond pas.");
        });
        for (auto *screen : QGuiApplication::screens()) watch(screen);
        connect(qApp, &QGuiApplication::screenAdded, this, [this](QScreen *s) { watch(s); emit screensChanged(); });
        connect(qApp, &QGuiApplication::screenRemoved, this, &Greetd::screensChanged);
        loadUsers();
    }
    bool busy() const { return state != Idle; }
    QVariantList users() const { return people; }
    // Écrans en coordonnées de la fenêtre (cage étend la fenêtre sur tous les écrans).
    QVariantList screens() const {
        QVariantList list;
        const QPoint origin = virtualOrigin();
        for (auto *screen : QGuiApplication::screens())
            list << QRect(screen->geometry().topLeft() - origin, screen->geometry().size());
        return list;
    }
    QRect main() const {
        auto *screen = QGuiApplication::primaryScreen();
        if (!screen) return {};
        return QRect(screen->geometry().topLeft() - virtualOrigin(), screen->geometry().size());
    }
    Q_INVOKABLE void login(const QString &user, const QString &secret) {
        if (state != Idle || user.isEmpty()) return;
        password = secret;
        answered = false;
        message.clear();
        if (socket.state() != QLocalSocket::ConnectedState) {
            const QString path = qEnvironmentVariable("GREETD_SOCK");
            if (path.isEmpty()) { emit failed("Service de connexion introuvable (GREETD_SOCK)."); return; }
            socket.connectToServer(path);
            if (!socket.waitForConnected(2000)) { emit failed("Le service de connexion ne répond pas."); return; }
        }
        setState(Creating);
        send({{"type", "create_session"}, {"username", user}});
    }
    Q_INVOKABLE void power(const QString &action) {
        if (action != "poweroff" && action != "reboot") return;
        auto msg = QDBusMessage::createMethodCall("org.freedesktop.login1", "/org/freedesktop/login1",
            "org.freedesktop.login1.Manager", action == "poweroff" ? "PowerOff" : "Reboot");
        msg << false;
        auto *watch = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(msg), this);
        connect(watch, &QDBusPendingCallWatcher::finished, this, [this, watch] {
            if (watch->isError()) emit failed("Action refusée par le système.");
            watch->deleteLater();
        });
    }
signals:
    void busyChanged();
    void screensChanged();
    void failed(const QString &message);
    void starting();
private:
    enum State { Idle, Creating, Starting, Cancelling };
    State state = Idle;
    QLocalSocket socket;
    QByteArray buffer;
    QString password, message;
    bool answered = false;
    QVariantList people;

    void watch(QScreen *screen) {
        connect(screen, &QScreen::geometryChanged, this, &Greetd::screensChanged);
    }
    static QPoint virtualOrigin() {
        QRect all;
        for (auto *screen : QGuiApplication::screens()) all |= screen->geometry();
        return all.topLeft();
    }
    void loadUsers() {
        // Comptes humains : UID 1000 à 59999 avec un shell de connexion.
        QFile file(qEnvironmentVariable("SORA_GREETER_PASSWD", "/etc/passwd"));
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;
        for (const QString &line : QString::fromUtf8(file.readAll()).split('\n')) {
            const QStringList f = line.split(':');
            if (f.size() < 7) continue;
            const int uid = f[2].toInt();
            if (uid < 1000 || uid >= 60000 || f[6].endsWith("nologin") || f[6].endsWith("false")) continue;
            const QString real = f[4].section(',', 0, 0).trimmed();
            people << QVariantMap{{"name", f[0]}, {"realName", real.isEmpty() ? f[0] : real}};
        }
    }
    void setState(State next) {
        const bool was = busy();
        state = next;
        if (was != busy()) emit busyChanged();
    }
    void send(const QJsonObject &request) {
        const QByteArray body = QJsonDocument(request).toJson(QJsonDocument::Compact);
        quint32 size = body.size();
        socket.write(reinterpret_cast<const char *>(&size), sizeof size);  // ordre natif (protocole greetd)
        socket.write(body);
        socket.flush();
    }
    void fail(const QString &text) {
        password.clear();
        if (state == Creating || state == Starting) {
            setState(Cancelling);
            message = text;
            send({{"type", "cancel_session"}});
            return;
        }
        setState(Idle);
        emit failed(text);
    }
    void read() {
        buffer += socket.readAll();
        while (buffer.size() >= 4) {
            quint32 size;
            memcpy(&size, buffer.constData(), sizeof size);
            if (buffer.size() < 4 + int(size)) return;
            const auto reply = QJsonDocument::fromJson(buffer.mid(4, size)).object();
            buffer.remove(0, 4 + size);
            handle(reply);
        }
    }
    void handle(const QJsonObject &reply) {
        const QString type = reply["type"].toString();
        if (state == Cancelling) {
            setState(Idle);
            emit failed(message);
            return;
        }
        if (type == "auth_message") {
            const QString kind = reply["auth_message_type"].toString();
            if (kind == "secret" || kind == "visible") {
                if (answered) { fail("Cette connexion demande une étape non prise en charge."); return; }
                answered = true;
                send({{"type", "post_auth_message_response"}, {"response", password}});
                password.clear();
            } else {
                // Information ou avertissement de PAM : on la garde et on continue.
                if (kind == "error") message = reply["auth_message"].toString();
                send({{"type", "post_auth_message_response"}, {"response", QJsonValue()}});
            }
        } else if (type == "success") {
            if (state == Creating) {
                setState(Starting);
                const QString command = qEnvironmentVariable("SORA_GREETER_CMD", "/usr/bin/sora-session");
                send({{"type", "start_session"}, {"cmd", QJsonArray{command}}, {"env", QJsonArray{}}});
            } else {
                emit starting();
                QTimer::singleShot(360, qApp, [] { QCoreApplication::exit(0); });
            }
        } else if (type == "error") {
            const bool auth = reply["error_type"].toString() == "auth_error";
            fail(auth ? "Mot de passe incorrect." : reply["description"].toString());
        }
    }
};

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    Greetd greetd;
    QQuickView view;
    view.setColor(QColor("#0d1624"));
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.rootContext()->setContextProperty("greetd", &greetd);
    const QString dir = qEnvironmentVariable("SORA_GREETER_DIR", "/usr/lib/sora");
    view.setSource(QUrl::fromLocalFile(QDir(dir).filePath("Greeter.qml")));
    if (view.status() != QQuickView::Ready) return 3;  // le lanceur repasse alors en mode texte
    view.showFullScreen();
    return app.exec();
}

#include "greeter.moc"
