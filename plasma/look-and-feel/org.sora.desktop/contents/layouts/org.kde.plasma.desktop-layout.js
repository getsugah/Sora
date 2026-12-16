// Disposition Sora : un îlot flottant en haut à droite (heure, état, session), dock flottant
// centré en bas (menu Sora puis applications) qui s'efface sous les fenêtres. Verrouillée.
for (const p of panels()) p.remove()

function island(align, length, hiding, widgets) {
    const p = new Panel
    // Deux panneaux sur le même bord : longueur et alignement fixés avant le bord, sinon le
    // second est repoussé sous le premier.
    p.lengthMode = "custom"
    p.minimumLength = length
    p.maximumLength = length
    p.alignment = align
    p.location = "top"
    p.height = 36
    p.floating = true
    p.hiding = hiding
    p.opacityMode = "translucent"
    for (const [id, config] of widgets) {
        const w = p.addWidget(id)
        for (const group in config) {
            w.currentConfigGroup = [group]
            for (const key in config[group]) w.writeConfig(key, config[group][key])
        }
    }
    return p
}

island("right", 330, "none", [
    ["org.kde.plasma.digitalclock", {Appearance: {showDate: true, dateDisplayFormat: 1, dateFormat: "custom", customDateFormat: "ddd d MMM", use24hFormat: 2}}],
    ["org.kde.plasma.systemtray", {}],
    ["org.kde.plasma.lock_logout", {General: {show_lockScreen: false, show_requestShutDown: true}}],
])

const dock = new Panel
dock.location = "bottom"
dock.alignment = "center"
dock.height = 60
dock.floating = true
dock.lengthMode = "fit"
dock.hiding = "dodgewindows"
dock.opacityMode = "translucent"
const menu = dock.addWidget("org.kde.plasma.kickoff")
menu.currentConfigGroup = ["General"]
menu.writeConfig("icon", "sora-logo")
menu.writeConfig("favoritesDisplay", 0)
menu.writeConfig("applicationsDisplay", 0)
const tasks = dock.addWidget("org.kde.plasma.icontasks")
tasks.currentConfigGroup = ["General"]
tasks.writeConfig("launchers", ["applications:org.sora.Hako.desktop", "applications:org.sora.Kotoba.desktop",
                                 "applications:firefox-esr.desktop", "applications:org.musubi.Musubi.desktop"].join(","))
tasks.writeConfig("showOnlyCurrentScreen", true)
tasks.writeConfig("groupingStrategy", 1)

for (const d of desktops()) {
    d.wallpaperPlugin = "org.kde.image"
    d.currentConfigGroup = ["Wallpaper", "org.kde.image", "General"]
    d.writeConfig("Image", "file:///usr/share/wallpapers/Sora/contents/images/2560x1440.png")
}
locked = true
