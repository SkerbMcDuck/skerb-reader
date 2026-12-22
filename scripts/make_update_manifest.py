#!/usr/bin/env python3
"""Write latest.json for a wireless update release.

It repeats the fields the Reader takes from GitHub's release API (tag, date, and each asset's name, size, digest and
download URL), so the update check still works when the API refuses because of its hourly limit.

Usage: make_update_manifest.py <tag> <owner/repo> <directory holding the .bin assets>
"""

import hashlib
import json
import sys
from datetime import datetime, timezone
from pathlib import Path


def main():
    tag, repo, directory = sys.argv[1], sys.argv[2], Path(sys.argv[3])
    assets = [
        {
            'name': path.name,
            'size': path.stat().st_size,
            'digest': 'sha256:' + hashlib.sha256(path.read_bytes()).hexdigest(),
            'browser_download_url': f'https://github.com/{repo}/releases/download/{tag}/{path.name}',
        }
        for path in sorted(directory.glob('*.bin'))
    ]
    manifest = {
        'tag_name': tag,
        'published_at': datetime.now(timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ'),
        'assets': assets,
    }
    (directory / 'latest.json').write_text(json.dumps(manifest, indent=2) + '\n')


if __name__ == '__main__':
    main()
