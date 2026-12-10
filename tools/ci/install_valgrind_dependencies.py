#!/usr/bin/env python3
"""Подготовка зависимостей Valgrind CI с ограниченными повторами и диагностикой APT."""

import os
from pathlib import Path
import re
import subprocess
import time
from urllib.parse import urlsplit

PACKAGES = ('libgtest-dev', 'ninja-build', 'valgrind')


def candidates():
    result = {}
    for package in PACKAGES:
        try:
            policy = subprocess.run(['apt-cache', 'policy', package], capture_output=True,
                                    text=True, timeout=15, check=False)
        except subprocess.TimeoutExpired:
            print(f'::warning::apt-cache policy timed out for {package}', flush=True)
            return None
        if policy.returncode != 0:
            print(f'::warning::apt-cache policy failed for {package}: {policy.returncode}', flush=True)
            return None
        match = re.search(r'^\s*Candidate:\s*(\S+)', policy.stdout, re.MULTILINE)
        result[package] = match[1] if match and policy.returncode == 0 else '(none)'
    print('APT candidates:', result, flush=True)
    return all(version != '(none)' for version in result.values())


def diagnostics():
    # Выводим только поля источников и адреса серверов, без credentials, query и ключей
    print('::group::APT diagnostics', flush=True)
    for name in ('ImageOS', 'ImageVersion', 'RUNNER_OS', 'RUNNER_ARCH'):
        print(f'{name}={os.environ.get(name, "unknown")}', flush=True)
    print('Cloud/region: see the Set up job runner metadata.', flush=True)
    try:
        config = subprocess.run(['apt-config', 'dump'], capture_output=True,
                                text=True, timeout=15, check=False).stdout
    except subprocess.TimeoutExpired:
        config = ''
        print('::warning::apt-config dump timed out', flush=True)
    for line in config.splitlines():
        if line.startswith(('Dir::Etc ', 'Dir::Etc::sourcelist ', 'Dir::Etc::sourceparts ')):
            print(line, flush=True)
    if Path('/etc/os-release').exists():
        print(Path('/etc/os-release').read_text(), flush=True)
    files = [Path('/etc/apt/sources.list')]
    files += sorted(Path('/etc/apt/sources.list.d').glob('*.list'))
    files += sorted(Path('/etc/apt/sources.list.d').glob('*.sources'))
    for path in files:
        print(f'Source file: {path} (exists={path.exists()})', flush=True)
        if not path.exists():
            continue
        for line in path.read_text().splitlines():
            line = line.partition('#')[0].strip()
            if not line or line.startswith('#'):
                continue
            if line.startswith(('Types:', 'Suites:', 'Components:', 'Enabled:')):
                print(line, flush=True)
            elif line.startswith('URIs:') or re.match(r'^deb(?:-src)?\s', line):
                hosts = [urlsplit(uri).hostname or '(local source)' for uri in line.split()
                         if re.match(r'^[a-zA-Z][a-zA-Z+.-]*:', uri)]
                print('Source hosts:', hosts, flush=True)
                if line.startswith(('deb ', 'deb-src ')):
                    print('Suites/components:', line.split('://', 1)[-1].split()[1:], flush=True)
    for name in ('apt-mirrors.txt', 'apt-mirrors-security.txt'):
        path = Path('/etc/apt') / name
        print(f'Mirror list: {path} (exists={path.exists()})', flush=True)
        if path.exists():
            hosts = [urlsplit(uri).hostname for uri in path.read_text().split()
                     if '://' in uri and not uri.startswith('#')]
            print('Mirror hosts:', hosts, flush=True)
    candidates()
    print('::endgroup::', flush=True)


def apt(arguments, seconds):
    # timeout выполняется с правами APT и завершает также зависший процесс установки
    command = ['sudo', '-n', 'timeout', '--kill-after=5s', f'{seconds}s',
               'apt-get', '-o', 'Acquire::Retries=2', '-o', 'DPkg::Lock::Timeout=30']
    print('APT operation:', arguments[0], flush=True)
    return subprocess.run(command + arguments, check=False).returncode


def main():
    os.environ['LC_ALL'] = 'C'
    diagnostics()
    for attempt in range(1, 4):
        print(f'APT attempt {attempt}/3', flush=True)
        updated = apt(['update', '--error-on=any'], 60) == 0
        if updated:
            available = candidates()
            if available is False:
                diagnostics()
                print('::error::APT has no candidate for a required package. Check Ubuntu '
                      'sources (main/universe), enabled entries and mirror configuration. '
                      'Repeating update cannot repair missing sources.', flush=True)
                return 1
            if available and apt(['install', '-y', *PACKAGES], 120) == 0:
                return 0
        diagnostics()
        if attempt < 3:
            print('::warning::APT failed; retrying update and installation in 5 seconds.', flush=True)
            time.sleep(5)
    print('::error::APT dependency setup failed after 3 attempts; Valgrind was not run.', flush=True)
    return 1


if __name__ == '__main__':
    raise SystemExit(main())
