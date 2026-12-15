registerShortcut("SoraApplications", "Sora — Applications", "Meta+A", function() {
    callDBus("org.sora.Probe", "/Applications", "org.sora.Applications", "toggle");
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
