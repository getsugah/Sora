// Sonde org_kde_plasma_window_management : KWin accorde-t-il au shell Sora
// la gestion directe des fenêtres ? Affiche la présence du protocole, la liste
// des fenêtres, puis tente d'activer une fenêtre inactive.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <poll.h>
#include <time.h>
#include <wayland-client.h>
#include "plasma-window-management-client.h"

#define MAX_WIN 32
#define ACTIVE ORG_KDE_PLASMA_WINDOW_MANAGEMENT_STATE_ACTIVE

struct win {
    struct org_kde_plasma_window *proxy;
    char title[128], app_id[128];
    uint32_t state;
    int ready;
};

static struct org_kde_plasma_window_management *wm;
static struct win wins[MAX_WIN];
static int nwins;

static void w_title(void *d, struct org_kde_plasma_window *w, const char *t) { snprintf(((struct win *)d)->title, 128, "%s", t); }
static void w_app(void *d, struct org_kde_plasma_window *w, const char *a) { snprintf(((struct win *)d)->app_id, 128, "%s", a); }
static void w_state(void *d, struct org_kde_plasma_window *w, uint32_t f) { ((struct win *)d)->state = f; }
static void w_vd(void *d, struct org_kde_plasma_window *w, int32_t n) {}
static void w_icon_name(void *d, struct org_kde_plasma_window *w, const char *n) {}
static void w_unmapped(void *d, struct org_kde_plasma_window *w) {}
static void w_initial(void *d, struct org_kde_plasma_window *w) { ((struct win *)d)->ready = 1; }
static void w_parent(void *d, struct org_kde_plasma_window *w, struct org_kde_plasma_window *p) {}
static void w_geom(void *d, struct org_kde_plasma_window *w, int32_t x, int32_t y, uint32_t wd, uint32_t h) {}
static void w_icon(void *d, struct org_kde_plasma_window *w) {}
static void w_pid(void *d, struct org_kde_plasma_window *w, uint32_t pid) {}
static void w_str(void *d, struct org_kde_plasma_window *w, const char *s) {}
static void w_menu(void *d, struct org_kde_plasma_window *w, const char *s, const char *p) {}

static const struct org_kde_plasma_window_listener win_listener = {
    .title_changed = w_title, .app_id_changed = w_app, .state_changed = w_state,
    .virtual_desktop_changed = w_vd, .themed_icon_name_changed = w_icon_name,
    .unmapped = w_unmapped, .initial_state = w_initial, .parent_window = w_parent,
    .geometry = w_geom, .icon_changed = w_icon, .pid_changed = w_pid,
    .virtual_desktop_entered = w_str, .virtual_desktop_left = w_str,
    .application_menu = w_menu, .activity_entered = w_str, .activity_left = w_str,
    .resource_name_changed = w_str,
};

static void m_show(void *d, struct org_kde_plasma_window_management *m, uint32_t s) {}
static void m_window(void *d, struct org_kde_plasma_window_management *m, uint32_t id) {}
static void m_stack(void *d, struct org_kde_plasma_window_management *m, struct wl_array *ids) {}
static void m_stack_uuid(void *d, struct org_kde_plasma_window_management *m, const char *u) {}
static void m_window_uuid(void *d, struct org_kde_plasma_window_management *m, uint32_t id, const char *uuid) {
    if (nwins == MAX_WIN) return;
    struct win *w = &wins[nwins++];
    w->proxy = org_kde_plasma_window_management_get_window_by_uuid(m, uuid);
    org_kde_plasma_window_add_listener(w->proxy, &win_listener, w);
}
static const struct org_kde_plasma_window_management_listener wm_listener = {
    .show_desktop_changed = m_show, .window = m_window,
    .stacking_order_changed = m_stack, .stacking_order_uuid_changed = m_stack_uuid,
    .window_with_uuid = m_window_uuid,
};

static void reg_global(void *d, struct wl_registry *r, uint32_t name, const char *iface, uint32_t version) {
    if (strcmp(iface, org_kde_plasma_window_management_interface.name) == 0) {
        uint32_t v = version < 16 ? version : 16;
        wm = wl_registry_bind(r, name, &org_kde_plasma_window_management_interface, v);
        printf("SORA_WM_GLOBAL present v%u (lié en v%u)\n", version, v);
    }
}
static void reg_remove(void *d, struct wl_registry *r, uint32_t name) {}
static const struct wl_registry_listener reg_listener = { reg_global, reg_remove };

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }

// Traite les événements jusqu'à la condition ou l'expiration du délai.
static int pump(struct wl_display *dpy, int (*done)(void), double seconds) {
    double end = now() + seconds;
    while (!done()) {
        if (now() > end) return 0;
        wl_display_flush(dpy);
        struct pollfd p = { wl_display_get_fd(dpy), POLLIN, 0 };
        if (poll(&p, 1, 50) > 0) { if (wl_display_dispatch(dpy) < 0) return 0; }
        else wl_display_dispatch_pending(dpy);
    }
    return 1;
}

static int all_ready(void) { for (int i = 0; i < nwins; i++) if (!wins[i].ready) return 0; return nwins > 0; }
static struct win *target;
static int target_active(void) { return target && (target->state & ACTIVE); }

int main(void) {
    struct wl_display *dpy = wl_display_connect(NULL);
    if (!dpy) { fprintf(stderr, "connexion Wayland impossible\n"); return 1; }
    struct wl_registry *reg = wl_display_get_registry(dpy);
    wl_registry_add_listener(reg, &reg_listener, NULL);
    wl_display_roundtrip(dpy);
    if (!wm) { printf("SORA_WM_GLOBAL absent\n"); return 2; }
    org_kde_plasma_window_management_add_listener(wm, &wm_listener, NULL);
    wl_display_roundtrip(dpy);
    if (!pump(dpy, all_ready, 3)) { printf("SORA_WM_LIST incomplete (%d)\n", nwins); return 3; }
    for (int i = 0; i < nwins; i++) {
        printf("SORA_WM_WINDOW app_id=%s title=%s active=%d\n", wins[i].app_id, wins[i].title, !!(wins[i].state & ACTIVE));
        if (!(wins[i].state & ACTIVE) && !target) target = &wins[i];
    }
    if (!target) { printf("SORA_WM_ACTIVATE skipped (aucune fenêtre inactive)\n"); return 4; }
    org_kde_plasma_window_set_state(target->proxy, ACTIVE, ACTIVE);
    if (!pump(dpy, target_active, 3)) { printf("SORA_WM_ACTIVATE failed app_id=%s\n", target->app_id); return 5; }
    printf("SORA_WM_ACTIVATE_OK app_id=%s\n", target->app_id);
    wl_display_disconnect(dpy);
    return 0;
}
