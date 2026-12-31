// Mode avion : état des radios lu sur /dev/rfkill (lisible par la session). La touche avion des
// portables bascule les radios dans le noyau ou le micrologiciel ; le shell n'a qu'à l'annoncer.
// Mode avion = toutes les radios (Wi-Fi, Bluetooth, mobile) bloquées. Seuls les changements après
// le démarrage sont signalés, regroupés sur 400 ms (les radios basculent l'une après l'autre).
#pragma once
#include <QMap>
#include <QObject>
#include <QSocketNotifier>
#include <QTimer>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

class RadioState : public QObject {
    Q_OBJECT
    struct Radio { quint8 type; bool blocked; };
    QMap<quint32, Radio> radios;
    QSocketNotifier *notifier = nullptr;
    QTimer settle;
    int fd = -1;
    bool announced = false;   // dernier état annoncé (ou initial)

    // struct rfkill_event : idx (u32), type, op, soft, hard (u8) ; op 0 ajout, 1 retrait, 2 changement.
    void drain() {
        unsigned char buffer[64];
        for (;;) {
            const ssize_t n = ::read(fd, buffer, sizeof buffer);
            if (n < 8) break;
            for (ssize_t at = 0; at + 8 <= n; at += 8) {
                quint32 idx; memcpy(&idx, buffer + at, 4);
                const quint8 type = buffer[at + 4], op = buffer[at + 5];
                if (op == 1) radios.remove(idx);
                else radios[idx] = {type, buffer[at + 6] || buffer[at + 7]};
            }
        }
    }
public:
    // 1 Wi-Fi, 2 Bluetooth, 5 réseau mobile.
    bool airplane() const {
        bool any = false;
        for (const auto &r : radios) {
            if (r.type != 1 && r.type != 2 && r.type != 5) continue;
            if (!r.blocked) return false;
            any = true;
        }
        return any;
    }
    explicit RadioState(const QString &path = qEnvironmentVariable("SORA_RFKILL", QStringLiteral("/dev/rfkill"))) {
        fd = ::open(path.toLocal8Bit().constData(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) return;
        drain();   // le noyau envoie d'abord l'état de chaque radio
        announced = airplane();
        settle.setSingleShot(true);
        settle.setInterval(400);
        connect(&settle, &QTimer::timeout, this, [this] {
            const bool now = airplane();
            if (now != announced) { announced = now; emit airplaneChanged(now); }
        });
        notifier = new QSocketNotifier(fd, QSocketNotifier::Read, this);
        connect(notifier, &QSocketNotifier::activated, this, [this] { drain(); settle.start(); });
    }
    ~RadioState() override { if (fd >= 0) ::close(fd); }
signals:
    void airplaneChanged(bool on);
};
