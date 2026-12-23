#pragma once

#include "qwayland-keystate.h"
#include <QtWaylandClient/QWaylandClientExtensionTemplate>
#include <optional>

class KeyState : public QWaylandClientExtensionTemplate<KeyState>,
                 public QtWayland::org_kde_kwin_keystate {
    Q_OBJECT
    std::optional<bool> caps, num;

public:
    KeyState() : QWaylandClientExtensionTemplate<KeyState>(4) {
        connect(this, &QWaylandClientExtension::activeChanged, this, [this] {
            caps.reset();
            num.reset();
            if (isActive()) fetchStates();
        });
        initialize();
    }

    ~KeyState() override {
        if (isInitialized() && QtWayland::org_kde_kwin_keystate::version() >= 4) destroy();
    }

signals:
    void lockChanged(bool numeric, bool locked);

protected:
    void org_kde_kwin_keystate_stateChanged(uint32_t key, uint32_t state) override {
        if (key != key_capslock && key != key_numlock) return;
        const bool numeric = key == key_numlock;
        auto &previous = numeric ? num : caps;
        const bool locked = state == state_locked;
        const bool changed = previous.has_value() && *previous != locked;
        previous = locked;
        if (changed) emit lockChanged(numeric, locked);
    }
};
