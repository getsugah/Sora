"""Rebuild Sora's line icons for Qt installations without the SVG plugin."""
from pathlib import Path
import subprocess

icons = {
    'system-shutdown': 'M12 2V11 M6.5 5.5a9 9 0 1 0 11 0',
    'avatar-default': 'M16 7a4 4 0 1 1-8 0 4 4 0 0 1 8 0 M4 21v-1a8 6 0 0 1 16 0v1Z',
    'network-wireless': 'M2 8q10-9 20 0 M5 12q7-6 14 0 M8 16q4-3 8 0 M12 20h.2',
    'network-wired': 'M3 3h18v13H3Z M12 16v5 M7 21h10',
    'network-offline': 'M4 4l16 16 M4 9q-1 0-2 2 M9 6q7-2 13 4 M6 14q2-2 5-2 M12 19h.2',
    'audio-volume-high': 'M3 9h4l5-5v16l-5-5H3Z M16 9q3 3 0 6 M19 6q6 6 0 12',
    'audio-volume-muted': 'M3 9h4l5-5v16l-5-5H3Z M16 9l6 6 M22 9l-6 6',
    'system-lock-screen': 'M5 10h14v11H5Z M8 10V7a4 4 0 0 1 8 0v3 M12 14v3',
    'system-log-out': 'M10 3H4v18h6 M9 12h13 M17 7l5 5-5 5',
    'system-reboot': 'M4 9a9 9 0 1 1 0 6 M4 3v6h6',
    'window-close': 'M6 6l12 12 M6 18L18 6',
    'preferences-system': 'M3 6h6m4 0h8M3 12h11m4 0h3M3 18h3m4 0h11 M9 4h4v4H9Z M14 10h4v4h-4Z M6 16h4v4H6Z',
    'document-open': 'M2 18V5h7l3 3h8v3 M2 19l4-8h16l-4 8Z',
    'document-print-preview': 'M2 12Q12 -2 22 12Q12 26 2 12Z M15 12a3 3 0 1 1-6 0 3 3 0 0 1 6 0',
    'preferences-desktop-wallpaper': 'M2 4h20v16H2Z M3 18l6-6 4 4 3-3 5 5 M16 8h.4',
    'bookmark-new': 'M6 3h12v18l-6-4-6 4Z M12 6v7 M9 9.5h6',
    'edit-copy': 'M8 8h13v13H8Z M4 16H3V3h13v1',
    'edit-cut': 'M8 6a3 3 0 1 1-6 0 3 3 0 0 1 6 0 M8 18a3 3 0 1 1-6 0 3 3 0 0 1 6 0 M8 8l13 12 M8 16L21 4',
    'edit-paste': 'M8 5H4v16h16V5h-4 M8 3h8v4H8Z M8 12h8 M8 16h6',
    'folder-new': 'M2 5h7l3 3h10v12H2Z M12 11v6 M9 14h6',
    'document-edit': 'M4 16L17 3l4 4L8 20l-5 1Z M14 6l4 4',
    'document-properties': 'M21 12a9 9 0 1 1-18 0 9 9 0 0 1 18 0 M12 11v6 M12 7h.1',
    'user-trash': 'M3 6h18 M6 6l1 15h10l1-15 M9 6V3h6v3 M10 10v7 M14 10v7',
    'go-next': 'M3 12h17 M14 6l6 6-6 6',
    'bluetooth': 'M7 7l10 10-5 5V2l5 5L7 17',
    'notifications-disabled': 'M17 17H4q2-2 2-7a6 6 0 0 1 9.5-4.9 M18 10.5q.2 3.7 2 6.5 M10 20.5h4 M3 3l18 18',
    'display-brightness': 'M16 12a4 4 0 1 1-8 0 4 4 0 0 1 8 0 M12 2v2 M12 20v2 M2 12h2 M20 12h2 M4.9 4.9l1.4 1.4 M17.7 17.7l1.4 1.4 M4.9 19.1l1.4-1.4 M17.7 6.3l1.4-1.4',
    'media-playback-start': 'M7 4l13 8-13 8Z',
    'media-playback-pause': 'M8 5v14 M16 5v14',
    'media-skip-forward': 'M5 5l10 7-10 7Z M19 5v14',
    'media-skip-backward': 'M19 5L9 12l10 7Z M5 5v14',
    'go-previous': 'M21 12H4 M10 6l-6 6 6 6',
    'pan-end': 'M9 5l7 7-7 7',
    'pan-start': 'M15 5l-7 7 7 7',
    'system-search': 'M16 10a6 6 0 1 1-12 0 6 6 0 0 1 12 0 M14.5 14.5L21 21',
    'power-profile': 'M13 2L4 14h7l-1 8 9-12h-7Z',
    'package-x-generic': 'M3 7l9-4 9 4v10l-9 4-9-4Z M3 7l9 4 9-4 M12 11v10',
    'archive-extract': 'M3 9v11h18V9 M2 5h20v4H2Z M12 11v6 M9 14l3 3 3-3',
    'edit-undo': 'M9 14L4 9l5-5 M4 9h10.5a5.5 5.5 0 0 1 0 11H11',
    'edit-delete': 'M3 6h18 M6 6l1 15h10l1-15 M9 6V3h6v3 M9.5 11l5 5 M14.5 11l-5 5',
    'view-reveal': 'M2 12Q12 1 22 12Q12 23 2 12Z M15 12a3 3 0 1 1-6 0 3 3 0 0 1 6 0',
}
icons['tomo'] = 'M6 4h12a3 3 0 0 1 3 3v6a3 3 0 0 1-3 3h-6l-5 4v-4H6a3 3 0 0 1-3-3V7a3 3 0 0 1 3-3Z M9 10h.2 M15 10h.2'
icons['view-refresh'] = icons['system-reboot']
dest = Path(__file__).parent / 'symbols'
dest.mkdir(exist_ok=True)
for name, path in icons.items():
    svg = f'<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64" viewBox="0 0 24 24"><path d="{path}" fill="none" stroke="white" stroke-width="1.85" stroke-linecap="round" stroke-linejoin="round"/></svg>'
    subprocess.run(['rsvg-convert','-o',str(dest / (name+'-symbolic.png'))],input=svg.encode(),check=True)
