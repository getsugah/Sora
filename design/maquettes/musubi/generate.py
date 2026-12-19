from pathlib import Path
from base64 import b64encode
import json
here=Path(__file__).resolve().parent
root=here.parents[2]
def url(path):
    return 'data:image/'+('svg+xml' if path.suffix=='.svg' else 'png')+';base64,'+b64encode(path.read_bytes()).decode()
assets={'logo':url(root.parent/'musubi-sora/data/icons/org.musubi.Musubi.svg')}
for p in (root/'scripts/kvm/share/sora/wallpapers').glob('*.png'):
    assets[p.stem]=url(p)
for n in 'network-wired system-lock-screen preferences-desktop-wallpaper video-display network-wireless application-x-executable preferences-system drive-harddisk system-search go-next go-previous audio-speakers input-keyboard printer bluetooth-active applications-games preferences-system-notifications view-refresh document-revert document-open folder-remote system-run preferences-desktop-locale power-profile-balanced user-home view-grid applications-engineering document-send media-playback-start appointment-soon security-high camera-photo'.split():
    f=list(Path('/usr/share/icons/Adwaita/symbolic').glob('*/'+n+'-symbolic.svg'))
    if f: assets[n]=url(f[0])
    else: print(n)
(here/'Musubi.html').write_text((here/'modele.html').read_text().replace('ASSETS',json.dumps(assets)))
