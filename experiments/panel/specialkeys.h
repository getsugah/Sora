// Touches spéciales que KWin ne peut pas recevoir : leurs codes (au-delà de 255) n'ont pas de place
// dans la table XKB. Exemple : F6 des IdeaPad et Yoga envoie « pavé tactile désactivé » puis
// « activé » (KEY_TOUCHPAD_OFF 532, KEY_TOUCHPAD_ON 531) ; le micrologiciel bloque déjà le pavé,
// le shell n'a qu'à l'annoncer. Lecture directe du périphérique, rendue possible par la règle udev
// 70-sora-special-keys.rules (uaccess). SORA_SPECIAL_KEYS remplace le périphérique pour les essais.
#pragma once
#include <QDir>
#include <QFile>
#include <QObject>
#include <QSocketNotifier>
#include <cstring>
#include <fcntl.h>
#include <linux/input.h>
#include <unistd.h>

class SpecialKeys : public QObject {
    Q_OBJECT
    QList<int> fds;

    void listen(const QString &node) {
        const int fd = ::open(node.toLocal8Bit().constData(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) return;
        fds << fd;
        auto *notifier = new QSocketNotifier(fd, QSocketNotifier::Read, this);
        connect(notifier, &QSocketNotifier::activated, this, [this, fd] {
            input_event e[16];
            for (;;) {
                const ssize_t n = ::read(fd, e, sizeof e);
                if (n < ssize_t(sizeof(input_event))) break;
                for (size_t i = 0; i < size_t(n) / sizeof(input_event); ++i) {
                    if (e[i].type != EV_KEY || e[i].value != 1) continue;
                    if (e[i].code == KEY_TOUCHPAD_ON) emit touchpadChanged(true);
                    else if (e[i].code == KEY_TOUCHPAD_OFF) emit touchpadChanged(false);
                }
            }
        });
    }
public:
    static inline const QStringList names{QStringLiteral("Ideapad extra buttons")};
    SpecialKeys() {
        if (qEnvironmentVariableIsSet("SORA_SPECIAL_KEYS")) { listen(qEnvironmentVariable("SORA_SPECIAL_KEYS")); return; }
        const QDir input(QStringLiteral("/sys/class/input"));
        for (const auto &entry : input.entryList({"event*"}, QDir::Dirs | QDir::System)) {
            QFile name(input.filePath(entry + "/device/name"));
            if (name.open(QIODevice::ReadOnly) && names.contains(QString::fromUtf8(name.readAll()).trimmed()))
                listen("/dev/input/" + entry);
        }
    }
    ~SpecialKeys() override { for (int fd : fds) ::close(fd); }
signals:
    void touchpadChanged(bool on);
};
