registerShortcut("SoraApplications", "Sora — Applications", "Meta+A", function() {
    callDBus("org.sora.Probe", "/Applications", "org.sora.Applications", "toggle");
});

// Super seul : KWin 6 traite la touche Meta seule comme un raccourci global ordinaire
// (KGlobalAccel), déclenché au relâchement si aucune autre touche n'a été frappée.
registerShortcut("SoraOverview", "Sora — Fenêtres ouvertes", "Meta", function() {
    callDBus("org.sora.Probe", "/Overview", "org.sora.Overview", "toggle");
});

registerShortcut("SoraZen", "Sora — Zen", "Meta+Z", function() {
    callDBus("org.sora.Probe", "/Zen", "org.sora.Zen", "toggle");
});

function publishDesktop() {
    const index = workspace.desktops.findIndex(d => d.id === workspace.currentDesktop.id);
    if (index >= 0)
        callDBus("org.sora.Settings1", "/org/sora/Settings", "org.sora.Settings1", "CurrentDesktop", index + 1);
}
workspace.currentDesktopChanged.connect(publishDesktop);
workspace.desktopsChanged.connect(publishDesktop);
publishDesktop();
