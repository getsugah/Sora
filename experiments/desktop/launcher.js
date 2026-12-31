registerShortcut("SoraApplications", "Sora — Applications", "Meta+A", function() {
    callDBus("org.sora.Probe", "/Applications", "org.sora.Applications", "toggle");
});

// Super seul : KWin 6 traite la touche Meta seule comme un raccourci global ordinaire
// (KGlobalAccel), déclenché au relâchement si aucune autre touche n'a été frappée.
// Ouvre la vue des fenêtres ; affichée, elle reçoit Super elle-même et se referme en animant.
function showOverview() {
    const effects = ["org.kde.KWin", "/Effects"];
    callDBus(...effects, "org.freedesktop.DBus.Properties", "Get", "org.kde.kwin.Effects", "activeEffects", function(active) {
        if (active && active.indexOf("soraoverview") >= 0) return;
        callDBus(...effects, "org.kde.kwin.Effects", "unloadEffect", "soraoverview", function() {
            callDBus(...effects, "org.kde.kwin.Effects", "loadEffect", "soraoverview");
        });
    });
}
registerShortcut("SoraOverview", "Sora — Fenêtres ouvertes", "Meta", showOverview);
// Ctrl+Alt+Tab : envoyée par la touche « fenêtres » de certains portables (Lenovo) ; même vue.
registerShortcut("SoraOverviewKey", "Sora — Fenêtres ouvertes (touche des portables)", "Ctrl+Alt+Tab", showOverview);
// Super+P : touche « écran externe » des portables ; ouvre la page Écrans.
registerShortcut("SoraScreens", "Sora — Écrans", "Meta+P", function() {
    callDBus("org.sora.Probe", "/ControlCenter", "org.sora.ControlCenter", "openScreens");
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

// Super+V : historique du presse-papiers (panneau du shell, org.sora.Clipboard).
registerShortcut("SoraClipboard", "Sora — Presse-papiers", "Meta+V", function() {
    callDBus("org.sora.Probe", "/Clipboard", "org.sora.Clipboard", "toggle");
});
// Super+Espace : Hoshi, recherche universelle (org.sora.Hoshi).
registerShortcut("SoraHoshi", "Sora — Recherche (Hoshi)", "Meta+Space", function() {
    callDBus("org.sora.Probe", "/Hoshi", "org.sora.Hoshi", "toggle");
});
// Impr. écran : capture d'écran et vidéo (sora-capture, lancé par activation D-Bus au besoin ;
// pendant un enregistrement, la même touche l'arrête).
registerShortcut("SoraCapture", "Sora — Capture d'écran", "Print", function() {
    callDBus("org.sora.Capture", "/Capture", "org.sora.Capture", "Activate");
});
// Ctrl+Maj+Échap : Myaku, moniteur système (lancé par activation D-Bus au besoin, sinon ramené devant).
registerShortcut("SoraMyaku", "Sora — Moniteur système (Myaku)", "Ctrl+Shift+Escape", function() {
    callDBus("org.sora.Myaku", "/Myaku", "org.sora.Myaku", "Activate");
});

function registerVolumeShortcut(id, label, key, method) {
    registerShortcut(id, label, key, function() {
        callDBus("org.sora.Probe", "/Volume", "org.sora.Volume", method);
    });
}
registerVolumeShortcut("SoraVolumeUp", "Sora — Monter le volume", "Volume Up", "increase");
registerVolumeShortcut("SoraVolumeDown", "Sora — Baisser le volume", "Volume Down", "decrease");
registerVolumeShortcut("SoraVolumeMute", "Sora — Couper le son", "Volume Mute", "toggleMute");
// Touches de luminosité des portables (rétroéclairage par logind, comme le curseur du centre de contrôle).
registerShortcut("SoraBrightnessUp", "Sora — Augmenter la luminosité", "Monitor Brightness Up", function() {
    callDBus("org.sora.Probe", "/ControlCenter", "org.sora.ControlCenter", "brightnessUp");
});
registerShortcut("SoraBrightnessDown", "Sora — Diminuer la luminosité", "Monitor Brightness Down", function() {
    callDBus("org.sora.Probe", "/ControlCenter", "org.sora.ControlCenter", "brightnessDown");
});
