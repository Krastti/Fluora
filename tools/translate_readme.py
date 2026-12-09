#!/usr/bin/env python3
"""Translate README.md with a local Argos ru→en model; keep Markdown syntax."""

import argparse
from functools import lru_cache
from pathlib import Path
import re

RUSSIAN = re.compile(r"[А-Яа-яЁё]")
SWITCH_RU = '<p align="center">\n  <a href="README.en.md">English</a> |\n  <b>Русский</b>\n</p>'
SWITCH_EN = '<p align="center">\n  <b>English</b> |\n  <a href="README.md">Русский</a>\n</p>'
# Разметка и адреса остаются вне переводчика, переводятся также подписи ссылок
INLINE = re.compile(
    r"(?P<code>(`+).*?\2(?!`))|<!--.*?-->|<[^>]*>"
    r"|(?P<destination>\]\((?:[^()\\]|\\.|\([^()]*\))*\))"
    r"|\]\[[^\]]*\]|https?://[^\s<>]+|&(?:#\d+|#x[0-9a-fA-F]+|\w+);"
    r"|\\.|[*_\[\]~|]", re.S
)


def install_model() -> None:
    import argostranslate.package as package

    if any(p.from_code == 'ru' and p.to_code == 'en' for p in package.get_installed_packages()):
        return
    package.update_package_index()
    model = next((p for p in package.get_available_packages() if p.from_code == 'ru' and p.to_code == 'en'), None)
    if model is None:
        raise RuntimeError('No direct Argos ru→en model in the package index')
    package.install_from_path(model.download())


def local_translator():
    import argostranslate.translate as translate

    languages = {language.code: language for language in translate.get_installed_languages()}
    if 'ru' not in languages or 'en' not in languages:
        raise RuntimeError('Install the ru→en model with --install-model first')
    translation = languages['ru'].get_translation(languages['en'])
    if translation is None:
        raise RuntimeError('No installed ru→en translation')
    return translation.translate


def build_english(source: str, translator) -> str:
    if not source.startswith(SWITCH_RU):
        raise ValueError('Missing Russian language switch at start of README.md')

    @lru_cache(maxsize=None)
    def prose(text: str) -> str:
        if not RUSSIAN.search(text):
            return text
        # Модель может удалять запятые и пробелы у границ ссылок и кода
        bounds = re.match(r'^([^\w+]*)(.*?)([^\w+]*)$', text, re.S)
        left, content, right = bounds.groups()
        translated = translator(content)
        if not isinstance(translated, str) or not translated.strip():
            raise ValueError('Local model returned an empty translation')
        if '\n' in translated or '\r' in translated:
            raise ValueError('Local model introduced a line break')
        # Сохраняем контекст целой фразы, пока модель не теряет идентификаторы
        names = re.findall(r'[A-Za-z][A-Za-z0-9_+-]*', content)
        if any(not re.search(r'(?<![A-Za-z0-9_])' + re.escape(name) + r'(?![A-Za-z0-9_])', translated) for name in names):
            parts = re.split(r'([A-Za-z][A-Za-z0-9_+-]*)', content)
            return left + ''.join(part if i % 2 else prose(part) for i, part in enumerate(parts)) + right
        # Не позволяем выводу модели добавлять собственную Markdown-разметку
        translated = translated.strip().rstrip('.,;:!?…')
        translated = re.sub(r'([\\`*_{}\[\]<>|])', r'\\\1', translated)
        return left + translated + right

    def inline(text: str) -> str:
        output = []
        cursor = 0
        for token in INLINE.finditer(text):
            output.extend((prose(text[cursor:token.start()]), token.group()))
            cursor = token.end()
        output.append(prose(text[cursor:]))
        return ''.join(output)

    output = [SWITCH_EN, '\n\n<!-- Generated from README.md by tools/translate_readme.py. Edit the Russian source. -->']
    fence = None
    raw_html = None
    anchors = {}
    for line in source[len(SWITCH_RU):].splitlines(keepends=True):
        opening = re.match(r'^ {0,3}(`{3,}|~{3,})', line)
        if fence:
            output.append(line)
            if re.match(r'^ {0,3}' + re.escape(fence[0]) + '{' + str(len(fence)) + r',}\s*$', line):
                fence = None
            continue
        if opening:
            fence = opening[1]
            output.append(line)
            continue
        if raw_html:
            output.append(line)
            if re.search(r'</' + raw_html + r'\s*>', line, re.I):
                raw_html = None
            continue
        raw = re.search(r'<(pre|code|script|style)\b', line, re.I)
        if raw:
            output.append(line)
            if not re.search(r'</' + raw[1] + r'\s*>', line, re.I):
                raw_html = raw[1]
            continue
        # Отступы кода и определения ссылок должны оставаться буквальными
        if line.startswith(('    ', '\t')) or re.match(r'^ {0,3}\[[^\]]+\]:', line):
            output.append(line)
            continue
        prefix = re.match(r'^(?: {0,3}(?:#{1,6}\s+|>\s*|[-+*]\s+|\d+[.)]\s+))*', line)[0]
        text = line[len(prefix):]
        heading = re.match(r'^ {0,3}#{1,6}\s+(.+?)\s*#*\s*$', line)
        if heading and RUSSIAN.search(heading[1]):
            # Сохраняем исходные якоря, чтобы локальные и внешние ссылки не ломались
            slug = re.sub(r'[^\w\- ]', '', heading[1].lower()).replace(' ', '-')
            count = anchors.get(slug, 0)
            anchors[slug] = count + 1
            anchor = slug + (f'-{count}' if count else '')
            output.append(f'<a id="{anchor}"></a>\n')
        output.append(prefix + inline(text))
    return ''.join(output)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--install-model', action='store_true', help='Download and install the ru→en model, then exit')
    args = parser.parse_args()
    if args.install_model:
        install_model()
        return
    source = Path('README.md').read_text(encoding='utf-8')
    result = build_english(source, local_translator())
    destination = Path('README.en.md')
    temporary = destination.with_suffix('.md.tmp')
    try:
        temporary.write_text(result, encoding='utf-8')
        temporary.replace(destination)
    finally:
        temporary.unlink(missing_ok=True)


if __name__ == '__main__':
    main()
