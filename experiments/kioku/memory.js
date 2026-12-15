// Private test session only. A window that has closed must never be relaunched.
function clients() {
    return workspace.windowList().filter(w => w.normalWindow && w.resourceClass === "sora-client")
        .sort((a,b) => String(a.internalId).localeCompare(String(b.internalId)));
}
function remember() {
    return clients().map(w => {
        const r = w.frameGeometry;
        return {id:String(w.internalId), x:r.x, y:r.y, width:r.width, height:r.height};
    });
}
function restore(layout) {
    for (const w of clients()) {
        const r = layout.find(row => row.id === String(w.internalId));
        if (r && !w.fullScreen) {
            w.frameGeometry = {x:r.x, y:r.y, width:r.width, height:r.height};
        }
    }
}
function split() {
    const rows = remember();
    rows.forEach((r,i) => Object.assign(r, {x: 16+i*632, y:48, width:616, height:624}));
    restore(rows);
}

// Two test clients on the 1280 × 720 virtual output.
function revealDesk() {
    const rows = remember();
    rows.forEach((r,i) => { r.x = i ? 1280 - 48 : 48 - r.width; });
    restore(rows);
}
