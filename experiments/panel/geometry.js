// The isolated harness supplies action and label.
const client = workspace.windowList().find(w => w.resourceClass === targetClass);
if (action === "maximize") client.setMaximize(true, true);
if (action === "enter") client.fullScreen = true;
if (action === "leave") client.fullScreen = false;
if (action === "measure") {
    const rect = client.frameGeometry;
    const stack = workspace.stackingOrder;
    const dock = stack.find(w => w.resourceClass === "sora-probe");
    print("SORA_RECT", label, rect.x, rect.y, rect.width, rect.height,
          client.fullScreen, !!dock, !!dock && stack.indexOf(client) > stack.indexOf(dock));
}
if (action === "move") {
    workspace.createDesktop(1, "Sora 2");
    client.desktops = [workspace.desktops[1]];
}
if (action === "switch") workspace.currentDesktop = workspace.desktops[1];
if (action === "return") {
    client.desktops = [workspace.desktops[0]];
    workspace.currentDesktop = workspace.desktops[0];
    workspace.removeDesktop(workspace.desktops[1]);
}
if (action === "state") {
    const other = workspace.windowList().find(w => w.resourceClass === "Xmessage");
    print("SORA_SPACE", label, workspace.desktops.length, workspace.desktops.indexOf(workspace.currentDesktop),
          workspace.desktops.indexOf(client.desktops[0]), workspace.desktops.indexOf(other.desktops[0]));
}
