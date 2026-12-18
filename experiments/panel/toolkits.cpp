// GLib avant Qt : « signals » est une macro de Qt.
#include <gio/gio.h>
#include "toolkits.h"
#include <cstring>
#include <initializer_list>

namespace {
GSettings *open(const char *id) {
    GSettingsSchemaSource *source = g_settings_schema_source_get_default();
    GSettingsSchema *schema = source ? g_settings_schema_source_lookup(source, id, TRUE) : nullptr;
    if (!schema) return nullptr;
    g_settings_schema_unref(schema);
    return g_settings_new(id);
}
// Ne remplace qu'une valeur par défaut ou une valeur posée par Sora : un choix personnel reste.
void replace(GSettings *s, const char *key, std::initializer_list<const char *> ours, const char *value) {
    gchar *now = g_settings_get_string(s, key);
    bool mine = false;
    for (const char *v : ours) mine |= !std::strcmp(now, v);
    if (mine && std::strcmp(now, value)) g_settings_set_string(s, key, value);
    g_free(now);
}
}

void syncGtk(bool dark) {
    GSettings *s = open("org.gnome.desktop.interface");
    if (!s) return;
    // GTK4/libadwaita, portail (Firefox, Electron, Flatpak).
    g_settings_set_string(s, "color-scheme", dark ? "prefer-dark" : "default");
    // GTK3 ne lit que le nom du thème.
    replace(s, "gtk-theme", {"Adwaita", "Adwaita-dark", "Sora", "Sora-sombre"}, dark ? "Sora-sombre" : "Sora");
    // Police et curseur communs avec Qt (qt6ct : Inter 10) et KWin (kcminputrc : Adwaita).
    replace(s, "font-name", {"Cantarell 11", "Inter 10"}, "Inter 10");
    replace(s, "document-font-name", {"Cantarell 11", "Inter 10"}, "Inter 10");
    replace(s, "monospace-font-name", {"Source Code Pro 10", "Monospace 11", "JetBrains Mono 10"}, "JetBrains Mono 10");
    replace(s, "cursor-theme", {"Adwaita", "default", "breeze_cursors"}, "Adwaita");
    replace(s, "icon-theme", {"Adwaita", "Sora"}, "Sora");
    g_settings_sync();
    g_object_unref(s);
}
