from pathlib import Path
from base64 import b64encode
import json
here=Path(__file__).resolve().parent
root=here.parents[3]
def url(path):
    return 'data:image/'+('svg+xml' if path.suffix=='.svg' else 'png')+';base64,'+b64encode(path.read_bytes()).decode()
assets={'logo':url(root.parent/'musubi-sora/data/icons/org.musubi.Musubi.svg')}
for p in (root/'scripts/kvm/share/sora/wallpapers').glob('*.png'):
    assets[p.stem]=url(p)
for n in 'go-home network-wired system-lock-screen preferences-desktop-wallpaper video-display network-wireless application-x-executable preferences-system drive-harddisk system-search go-next go-previous audio-speakers input-keyboard printer bluetooth-active applications-games preferences-system-notifications view-refresh document-revert document-open folder-remote system-run preferences-desktop-locale power-profile-balanced user-home view-grid applications-engineering document-send media-playback-start appointment-soon security-high camera-photo'.split():
    f=list(Path('/usr/share/icons/Adwaita/symbolic').glob('*/'+n+'-symbolic.svg'))
    if f: assets[n]=url(f[0])
    else: print(n)
import re, subprocess,tomllib
repo=root.parent/'musubi-sora'
def read(p):
    return subprocess.check_output(['git','show','1b5e8cd:'+p],cwd=repo,text=True)
catalog={}
for m in sorted((repo/'data/modules').glob('*.toml')):
    mid=m.stem
    meta=tomllib.loads(read('data/modules/'+m.name))
    catalog[mid]=dict(name=meta['name'],title=meta['title'],sections={})
    if mid=='gameshift':continue
    for file in ['main']+(['memory'] if mid=='mamori' else []):
        src=read(f'modules/{mid}/src/{file}.rs')
        for match in re.finditer(r'\.(advanced_section|section|list|info|number|action|toggle|choice|text)\(\s*"([\w.-]+)",\s*"([^"]+)"',src):
            kind,key,title=match.groups()
            if kind.endswith('section'):
                items=[]
                catalog[mid]['sections'][key]=[title,items]
            else:items.append([kind,title,key])
        for match in re.finditer(r'\.(?:list|info|number|action|toggle|choice|text)\(\s*"([\w.-]+)",\s*[^"\s]',src):
            print('à contrôler',mid,match.group())
profiles=[tomllib.loads(read('data/profiles/'+p.name)) for p in sorted((repo/'data/profiles').glob('*.toml'))]
def fill():
    template=(here/'modele.html').read_text()
    style=(here.parent/'modele.html').read_text().split('<style>')[1].split('</style>')[0]
    for key,data in [('STYLE_BASE',style),('ASSETS',json.dumps(assets)),('CATALOG',json.dumps(catalog,ensure_ascii=False)),('PROFILES',json.dumps(profiles,ensure_ascii=False))]:
        template=template.replace(key,data)
    (here/'Musubi.html').write_text(template)
if (here/'modele.html').exists():fill()
