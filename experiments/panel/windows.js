function clients() {
    return workspace.windowList().filter(w => w.normalWindow && !w.skipTaskbar &&
        (!w.desktops.length || w.desktops.includes(workspace.currentDesktop)));
}
function publish() {
    const rows = clients().map(w => ({
        id: String(w.internalId), name: String(w.resourceClass), title: String(w.caption), active: w.active
    })).sort((a,b) => a.id.localeCompare(b.id));
    callDBus("org.sora.Probe", "/Panel", "org.sora.Probe", "publish", JSON.stringify(rows));
}
function listen() {
    callDBus("org.sora.Probe", "/Panel", "org.sora.Probe", "next", function(id) {
        if (id === "stop") { print("SORA_STOP"); return; }
        const target = clients().find(w => String(w.internalId) === id);
        if (target) { target.minimized = false; workspace.activeWindow = target; }
        listen();
    });
}
function observe(w) {
    if (!w.normalWindow) return;
    w.desktopsChanged.connect(publish);
    w.captionChanged.connect(publish);
    w.skipTaskbarChanged.connect(publish);
}
workspace.windowList().forEach(observe);
workspace.windowAdded.connect(w => { observe(w); publish(); });
workspace.currentDesktopChanged.connect(publish);
workspace.windowRemoved.connect(publish);
workspace.windowActivated.connect(publish);
publish();
listen();
