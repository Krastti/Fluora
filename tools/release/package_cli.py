"""Сборка CLI-архива из готового бинарника, документации и проверенных примеров."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
PLATFORMS = {'linux-x86_64': 'linux', 'macos-arm64': 'darwin', 'windows-x86_64': 'win32'}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, required=True)
    parser.add_argument('--version', required=True)
    parser.add_argument('--platform', choices=PLATFORMS, required=True)
    parser.add_argument('--configuration', default='Release')
    parser.add_argument('--output', type=Path, default=Path('dist'))
    parser.add_argument('--test-log', type=Path, required=True)
    args = parser.parse_args()
    if sys.platform != PLATFORMS[args.platform]:
        parser.error('Проверка архива требует бинарник для текущей операционной системы')
    windows = sys.platform == 'win32'
    build = args.build.resolve()
    suffix = '.exe' if windows else ''
    candidates = [build / 'Interpreter' / args.configuration / f'FluoraCpp{suffix}',
                  build / 'Interpreter' / f'FluoraCpp{suffix}']
    binary = next((path for path in candidates if path.is_file()), None)
    if binary is None:
        parser.error('Бинарник FluoraCpp не найден в каталоге сборки')
    if not args.test_log.is_file():
        parser.error('Не найден журнал тестов')
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    name = f'fluora-{args.version.removeprefix("v")}-{args.platform}'
    executable = f'fluora{suffix}'
    commit = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip()
    with tempfile.TemporaryDirectory(prefix='fluora-package-') as temporary:
        package = Path(temporary) / name
        package.mkdir()
        shutil.copy2(binary, package / executable)
        if windows:
            runtime = Path(os.environ['VCToolsRedistDir']) / 'x64'
            for library in runtime.glob('Microsoft.VC*.CRT/*.dll'):
                shutil.copy2(library, package / library.name)
            if not (package / 'msvcp140.dll').is_file():
                raise RuntimeError('Не найдены библиотеки Visual C++ Runtime')
        examples = package / 'examples'
        examples.mkdir()
        for filename in ['main.flu', 'math.flu', 'random.flu']:
            shutil.copy2(ROOT / 'examples/fluora' / filename, examples / filename)
        shutil.copytree(ROOT / 'examples/fluora/QTest', examples / 'QTest')
        shutil.copy2(ROOT / 'LICENSE', package / 'LICENSE')
        shutil.copytree(ROOT / 'docs/fluora', package / 'docs/fluora')
        # Локальные ссылки архива ведут в его материалы, остальные — в исходный репозиторий
        for path in (package / 'docs/fluora').glob('*.md'):
            source = ROOT / 'docs/fluora' / path.name
            def link(match):
                value = match.group(1)
                relative, separator, anchor = value.partition('#')
                if not relative or re.match(r'[a-zA-Z]+:', relative):
                    return match.group(0)
                target = (source.parent / relative).resolve()
                if target.is_relative_to(ROOT / 'docs/fluora'):
                    local = package / 'docs/fluora' / target.relative_to(ROOT / 'docs/fluora')
                elif target.is_relative_to(ROOT / 'examples/fluora'):
                    local = examples / target.relative_to(ROOT / 'examples/fluora')
                elif target == ROOT / 'README.md':
                    local = package / 'README.md'
                    separator = anchor = ''
                else:
                    return f'](https://github.com/Krastti/Fluora/blob/{commit}/{target.relative_to(ROOT).as_posix()}{separator}{anchor})'
                return '](' + Path(os.path.relpath(local, path.parent)).as_posix() + separator + anchor + ')'
            text = re.sub(r'\]\(([^)]+)\)', link, path.read_text(encoding='utf-8'))
            text = text.replace('examples/fluora/', 'examples/')
            path.write_text(text, encoding='utf-8')
        (package / 'BUILD.json').write_text(json.dumps({
            'version': args.version.removeprefix('v'), 'platform': args.platform, 'commit': commit,
            'configuration': args.configuration, 'gui': False,
        }, indent=2) + '\n', encoding='utf-8')
        command = f'.\\{executable}' if windows else f'./{executable}'
        instructions = (f'Fluora {args.version}\n\n{command} examples/main.flu\n'
                        f'{command} examples/QTest/qtest-example.flu\n'
                        'Выполняйте команды из распакованного каталога.\n')
        (package / 'RUN.txt').write_text(instructions, encoding='utf-8')
        (package / 'README.md').write_text(
            f'# Fluora\n\n```text\n{instructions}```\n\n'
            '[Начало работы](docs/fluora/README.md) · [Справочник](docs/fluora/specification.md)\n', encoding='utf-8')
        for example in sorted(examples.rglob('*.flu')):
            subprocess.run([str(package / executable), str(example)], cwd=package,
                           input='Fluora\n', text=True, capture_output=True, check=True, timeout=30)
        archive = Path(shutil.make_archive(str(output / name), 'zip' if windows else 'gztar',
                                          temporary, name))
        digest = hashlib.sha256(archive.read_bytes()).hexdigest()
        (output / (archive.name + '.sha256')).write_text(f'{digest}  {archive.name}\n', encoding='utf-8')
    shutil.copy2(args.test_log, output / f'{name}-tests.log')
    print(archive)


if __name__ == '__main__':
    main()
