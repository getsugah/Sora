// Les positions correspondent aux onglets des pages. Une recherche peut viser
// directement un onglet, sans créer de seconde entrée dans le menu.
var topics = {
    desktop: ["minato apparence papier peint fond d'écran image opacité transparence îlots barre du haut icônes Mado capteurs température processeur CPU carte graphique GPU mémoire RAM rafraîchissement"],
    notifications: ["silence alertes urgentes mako"],
    screens: ["moniteur affichage rotation vrr orientation couleurs multi-écran"],
    sound: ["hibiki audio haut-parleur casque micro sourdine renommer test","pipewire fréquence échantillonnage qualité dépannage relancer hibiki"],
    input: ["azerty qwerty bépo pavé tactile défilement vitesse répétition touches"],
    bluetooth: ["appairer casque sans fil"],
    inku: ["numériser cups sane scanner imprimante"],
    sobi: ["luminosité contraste manette xpadneo vibration"],
    connections: ["internet câble adresse ip"],
    apps: ["courriel mail pdf images musique vidéos web ouvrir avec"],
    autostart: ["lancer au démarrage programmes"],
    power: ["batterie économie suspendre inactivité éteindre"],
    datetime: ["synchronisation heure automatique secondes format 12 heures 24 heures"],
    kura: ["stockage ssd partition température usure"],
    services: ["systemd redémarrer service en échec"],
    gameshift: ["surveillance température ventilateurs"],
    hashi: ["associer ordinateur","dossier de réception partage","transferts envois"],
    tsunagu: ["avahi hostname nom ordinateur ip sftp","samba nfs partage windows","ssh accès distant root mot de passe"],
    gaming: ["steam proton","vulkan","gamemode ordonnanceur préchargement 32 bits performances"],
    hajime: ["temps durée","noyau noyaux linux iommu","grub délai menu","journal erreurs"],
    mamori: ["diagnostic rapport","mise à jour mises à jour réparation","nettoyage cache trim journaux","zram ramdisk mémoire compressée swappiness"],
    kudo: ["pilote microcode","opencl rocm hip calcul gpu","sources dépôts non libres"],
    profiles: ["usage quotidien jeux développement serveur"],
    history: ["annuler modification journal des réglages"],
    modules: ["installer désinstaller masquer afficher"],
    about: ["version licence"],
    kaeru: ["sauvegarde automatique","restaurer restauration récupérer","instantanés snapper btrfs retour en arrière système","conservation copies temporaires"]
}
function normalize(text) {
    return text.toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g,"").replace(/['’‑-]/g,"")
}
function search(links, query) {
    const words = normalize(query.trim()).split(/\s+/).filter(Boolean)
    const hits = []
    for (const link of links) {
        const tabs = topics[link[1]] || []
        const base = normalize(link.slice(1,5).join(" "))
        const full = base + " " + normalize(tabs.join(" "))
        if (!words.length || !words.every(w => full.includes(w))) continue
        let tab = 0, best = 0
        tabs.forEach((text,i) => {
            const score = words.filter(w => w.length > 1 && normalize(text).includes(w)).length
            if (score > best) { best = score; tab = i }
        })
        hits.push(link.concat([tab]))
    }
    return hits
}
