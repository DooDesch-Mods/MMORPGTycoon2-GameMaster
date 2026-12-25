"""Pack the built plugin and its public documents into dist/."""
from pathlib import Path
import hashlib
import json
import zipfile

ROOT = Path(__file__).resolve().parents[1]
PREFIX = 'mods/doodesch.gamemaster/'
FILES = ('mod.json', 'README.md', 'CHANGELOG.md', 'LICENSE.md', 'THIRD_PARTY_NOTICES.md',
         'licenses/MT2Framework-LICENSE', 'licenses/nlohmann-json-LICENSE.MIT',
         'assets/gamemaster.png', 'assets/send.png', 'assets/play.png', 'assets/free.png', 'assets/leave.png',
         'data/materials/badge-gamemaster.mat', 'data/icons/gamemaster.png')


def main():
    version = json.loads((ROOT / 'mod.json').read_text(encoding='utf-8'))['version']
    sources = {name: ROOT / name for name in FILES}
    sources['MT2GameMaster.dll'] = ROOT / 'build/package/doodesch.gamemaster/MT2GameMaster.dll'
    missing = [name for name, source in sources.items() if not source.is_file()]
    if missing:
        raise SystemExit('error: missing ' + ', '.join(missing))
    output = ROOT / 'dist' / f'MT2GameMaster-{version}-windows-x64.zip'
    output.parent.mkdir(exist_ok=True)
    with zipfile.ZipFile(output, 'w', zipfile.ZIP_DEFLATED) as archive:
        for name, source in sources.items():
            archive.write(source, PREFIX + name)
    print(f'info: {output} {output.stat().st_size} bytes sha256 {hashlib.sha256(output.read_bytes()).hexdigest()}')


if __name__ == '__main__':
    main()
