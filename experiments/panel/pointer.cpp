// sora-pointer : pointeur simulé pour les essais, par l'interface EIS de KWin
// (org.kde.KWin.EIS.RemoteDesktop). Commandes sur stdin, une par ligne :
//   move X Y   (coordonnées globales)   down / up (bouton gauche)   rdown / rup (bouton droit)   wait MS
//   press K / release K   (touche K : meta, a à z, space, escape, tab, enter, down, up, left, right)
// Sortie 0 si toutes les commandes ont été envoyées.
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusUnixFileDescriptor>
#include <QTextStream>
#include <libei.h>
#include <linux/input-event-codes.h>
#include <poll.h>
#include <unistd.h>
#include <cstdio>
#include <vector>

static ei *ctx;
static std::vector<ei_device *> devices;

static void pump(int ms) {
    pollfd p{ei_get_fd(ctx), POLLIN, 0};
    poll(&p, 1, ms);
    ei_dispatch(ctx);
    while (ei_event *e = ei_get_event(ctx)) {
        switch (ei_event_get_type(e)) {
        case EI_EVENT_SEAT_ADDED:
            ei_seat_bind_capabilities(ei_event_get_seat(e), EI_DEVICE_CAP_POINTER_ABSOLUTE,
                                      EI_DEVICE_CAP_BUTTON, EI_DEVICE_CAP_KEYBOARD, EI_DEVICE_CAP_SCROLL, nullptr);
            break;
        case EI_EVENT_DEVICE_RESUMED: {
            auto *d = ei_device_ref(ei_event_get_device(e));
            static uint32_t sequence = 1;
            ei_device_start_emulating(d, sequence++);
            devices.push_back(d);
            break;
        }
        default: break;
        }
        ei_event_unref(e);
    }
}
static ei_device *with(ei_device_capability cap) {
    for (auto *d : devices) if (ei_device_has_capability(d, cap)) return d;
    return nullptr;
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    auto call = QDBusMessage::createMethodCall("org.kde.KWin", "/org/kde/KWin/EIS/RemoteDesktop",
                                               "org.kde.KWin.EIS.RemoteDesktop", "connectToEIS");
    call << 3; // clavier | pointeur
    const auto reply = QDBusConnection::sessionBus().call(call);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
        fprintf(stderr, "connectToEIS : %s\n", qPrintable(reply.errorMessage()));
        return 2;
    }
    const int fd = dup(reply.arguments().at(0).value<QDBusUnixFileDescriptor>().fileDescriptor());
    ctx = ei_new_sender(nullptr);
    ei_configure_name(ctx, "sora-pointer");
    if (ei_setup_backend_fd(ctx, fd) != 0) return 3;
    for (int i = 0; i < 100 && !(with(EI_DEVICE_CAP_POINTER_ABSOLUTE) && with(EI_DEVICE_CAP_BUTTON)); ++i) pump(50);
    auto *abs = with(EI_DEVICE_CAP_POINTER_ABSOLUTE), *btn = with(EI_DEVICE_CAP_BUTTON);
    if (!abs || !btn) { fprintf(stderr, "pas de périphérique EIS\n"); return 4; }
    for (int i = 0; i < 20 && !with(EI_DEVICE_CAP_KEYBOARD); ++i) pump(50);
    auto *kbd = with(EI_DEVICE_CAP_KEYBOARD);
    auto *wheel = with(EI_DEVICE_CAP_SCROLL);
    const auto code = [](const QString &k) {
        // Lettres : positions QWERTY (codes evdev) ; l'agencement actif décide du caractère.
        static const int letters[26] = {KEY_A, KEY_B, KEY_C, KEY_D, KEY_E, KEY_F, KEY_G, KEY_H, KEY_I, KEY_J,
            KEY_K, KEY_L, KEY_M, KEY_N, KEY_O, KEY_P, KEY_Q, KEY_R, KEY_S, KEY_T, KEY_U, KEY_V, KEY_W, KEY_X, KEY_Y, KEY_Z};
        if (k.size() == 1 && k[0] >= 'a' && k[0] <= 'z') return letters[k[0].unicode() - 'a'];
        return k == "meta" ? KEY_LEFTMETA : k == "escape" ? KEY_ESC : k == "space" ? KEY_SPACE
             : k == "tab" ? KEY_TAB : k == "enter" ? KEY_ENTER : k == "down" ? KEY_DOWN
             : k == "up" ? KEY_UP : k == "left" ? KEY_LEFT : k == "right" ? KEY_RIGHT : -1;
    };
    QTextStream in(stdin);
    for (QString line; in.readLineInto(&line);) {
        const auto w = line.split(' ', Qt::SkipEmptyParts);
        if (w.isEmpty()) continue;
        if (w[0] == "move" && w.size() == 3) {
            ei_device_pointer_motion_absolute(abs, w[1].toDouble(), w[2].toDouble());
            ei_device_frame(abs, ei_now(ctx));
        } else if (w[0] == "down" || w[0] == "up" || w[0] == "rdown" || w[0] == "rup") {
            ei_device_button_button(btn, w[0].startsWith('r') ? BTN_RIGHT : BTN_LEFT, w[0].endsWith("down"));
            ei_device_frame(btn, ei_now(ctx));
        } else if (w[0] == "side" && w.size() == 2) {   // side back|forward : clic d'un bouton latéral
            for (bool down : {true, false}) {
                ei_device_button_button(btn, w[1] == "back" ? BTN_SIDE : BTN_EXTRA, down);
                ei_device_frame(btn, ei_now(ctx));
                pump(40);
            }
        } else if ((w[0] == "press" || w[0] == "release") && w.size() == 2 && code(w[1]) >= 0) {
            if (!kbd) { fprintf(stderr, "pas de clavier EIS\n"); return 4; }
            ei_device_keyboard_key(kbd, code(w[1]), w[0] == "press");
            ei_device_frame(kbd, ei_now(ctx));
        } else if (w[0] == "scroll" && w.size() == 2) {   // scroll DY : molette (positif = vers le bas), en pixels
            if (!wheel) { fprintf(stderr, "pas de molette EIS\n"); return 4; }
            ei_device_scroll_delta(wheel, 0, w[1].toDouble());
            ei_device_frame(wheel, ei_now(ctx));
        } else if (w[0] == "wait" && w.size() == 2) {
            for (int left = w[1].toInt(); left > 0; left -= 20) pump(20);
            continue;
        } else { fprintf(stderr, "commande inconnue : %s\n", qPrintable(line)); return 5; }
        pump(10);
    }
    pump(100);
    for (auto *d : devices) ei_device_unref(d);
    ei_unref(ctx);
    return 0;
}
