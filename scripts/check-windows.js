const windows = workspace.windowList().filter(w => w.normalWindow);
print("SORA_WINDOWS", windows.length);
for (const w of windows) {
    print("SORA_CLIENT", w.resourceClass, w.width, w.height, w.active);
}
if (windows.length === 2 && windows.includes(workspace.activeWindow)) {
    const first = workspace.activeWindow;
    const second = windows.find(w => w !== first);
    workspace.windowActivated.connect(w => {
        if (w === second) print("SORA_FOCUS_OK", w.resourceClass);
    });
    workspace.activeWindow = second;
}
