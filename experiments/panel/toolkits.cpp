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

// GTK4 et libadwaita : ~/.config/gtk-4.0/gtk.css importe la feuille Sora de la variante active
// (GTK 4.18 ignore @media prefers-color-scheme). Le fichier n'est écrit que s'il n'existe pas ou
// s'il est celui de Sora (première ligne) : un gtk.css personnel reste intact.
constexpr const char *gtk4Mark = "/* Sora : couleurs des applications GTK4. Remplacer ce fichier pour s'en passer. */";

void syncGtk4(bool dark) {
    const char *sheet = dark ? "/usr/lib/sora/share/gtk-4.0/Sora-sombre.css" : "/usr/lib/sora/share/gtk-4.0/Sora-clair.css";
    if (!g_file_test(sheet, G_FILE_TEST_IS_REGULAR)) return;
    gchar *dir = g_build_filename(g_get_user_config_dir(), "gtk-4.0", nullptr);
    gchar *path = g_build_filename(dir, "gtk.css", nullptr);
    gchar *old = nullptr;
    const bool exists = g_file_get_contents(path, &old, nullptr, nullptr);
    if (!exists || g_str_has_prefix(old, gtk4Mark)) {
        gchar *text = g_strdup_printf("%s\n@import url(\"file://%s\");\n", gtk4Mark, sheet);
        if (!exists || std::strcmp(old, text)) {
            g_mkdir_with_parents(dir, 0700);
            g_file_set_contents(path, text, -1, nullptr);
        }
        g_free(text);
    }
    g_free(old);
    g_free(path);
    g_free(dir);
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
    syncGtk4(dark);
}
