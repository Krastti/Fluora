"""Подготовка проверенного CLI-архива для Linux или Windows."""

import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--build', type=Path, required=True)
    parser.add_argument('--version', required=True)
    parser.add_argument('--platform', choices=['linux-x86_64', 'windows-x86_64'], required=True)
    args = parser.parse_args()
    windows = args.platform.startswith('windows')
    version = args.version.removeprefix('v')
    name = f'fluora-{version}-{args.platform}'
    executable = 'fluora.exe' if windows else 'fluora'
    binary = args.build / 'Interpreter' / ('Release/FluoraCpp.exe' if windows else 'FluoraCpp')
    output = Path('dist').resolve()
    output.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as temporary:
        package = Path(temporary) / name
        package.mkdir()
        shutil.copy2(binary, package / executable)
        if windows:
            # Поставляем библиотеки CRT вместе с программой для запуска без установки Visual Studio.
            import os
            runtime = Path(os.environ['VCToolsRedistDir']) / 'x64'
            for library in runtime.glob('Microsoft.VC*.CRT/*.dll'):
                shutil.copy2(library, package / library.name)
            if not list(package.glob('msvcp140.dll')):
                raise RuntimeError('Не найдены библиотеки Visual C++ Runtime')
        examples = package / 'examples'
        examples.mkdir()
        for filename in ['main.flu', 'math.flu', 'random.flu']:
            shutil.copy2(Path('Interpreter/examples') / filename, examples / filename)
        shutil.copytree('Interpreter/examples/QTest', examples / 'QTest')
        shutil.copy2('LICENSE', package / 'LICENSE')
        shutil.copytree('Interpreter/docs', package / 'docs')
        commit = subprocess.check_output(['git', 'rev-parse', 'HEAD'], text=True).strip()
        (package / 'BUILD.json').write_text(json.dumps({
            'version': version, 'platform': args.platform, 'commit': commit,
            'configuration': 'Release', 'gui': False,
        }, indent=2) + '\n', encoding='utf-8')
        (package / 'RUN.txt').write_text(
            f'Fluora {version}\n\n{executable} examples/main.flu\n'
            f'{executable} examples/QTest/qtest-example.flu\n'
            'Linux: glibc >= 2.35. Windows: Windows 10/11 x64.\n', encoding='utf-8')
        for example in examples.rglob('*.flu'):
            subprocess.run([str((package / executable).resolve()), str(example.resolve())],
                           check=True, timeout=30)
        archive = Path(shutil.make_archive(str(output / name), 'zip' if windows else 'gztar',
                                          temporary, name))
        digest = hashlib.sha256(archive.read_bytes()).hexdigest()
        (output / (archive.name + '.sha256')).write_text(f'{digest}  {archive.name}\n')
    shutil.copy2('tests.log', output / f'{name}-tests.log')


if __name__ == '__main__':
    main()
