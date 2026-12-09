#!/usr/bin/env python3
"""Translate Russian prose while preserving README Markdown and markup verbatim."""

import json
import os
import re
import urllib.error
import urllib.request

API_URL = os.environ.get("LIBRETRANSLATE_URL", "https://libretranslate.com/translate")
MARKER = re.compile(r"ZXQSEGMENT(\d{4})QXZ\s*(.*?)(?=ZXQSEGMENT\d{4}QXZ|$)", re.S)


def translate(text: str) -> str:
    payload = json.dumps({"q": text, "source": "ru", "target": "en", "format": "text"}).encode()
    request = urllib.request.Request(API_URL, data=payload, headers={"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(request, timeout=60) as response:
            result = json.load(response)
    except (urllib.error.URLError, TimeoutError, json.JSONDecodeError) as error:
        raise RuntimeError(f"Translation request failed: {error}") from error
    translated = result.get("translatedText")
    if not isinstance(translated, str) or not translated.strip():
        raise RuntimeError("Translation service returned no translated text")
    return translated


def translate_document(source: str, translator=translate) -> str:
    # Every non-prose segment is copied literally, including Markdown syntax and links.
    token_pattern = re.compile(r"```[\s\S]*?```|`[^`]*`|<[^>]*>|!?\[[^]]*\]\([^)]*\)|https?://\S+|\b[A-Za-z][A-Za-z0-9_./-]*\b|\b(?:English|Русский)\b")
    lines = []
    for line in source.splitlines(keepends=True):
        if line.lstrip().startswith("```"):
            lines.append(line)
            continue
        segments = []
        cursor = 0
        for match in token_pattern.finditer(line):
            segments.append((line[cursor:match.start()], True))
            segments.append((match.group(), False))
            cursor = match.end()
        segments.append((line[cursor:], True))
        translatable = [i for i, (value, prose) in enumerate(segments) if prose and re.search(r"[А-Яа-яЁё]", value)]
        if not translatable:
            lines.append(line)
            continue
        marker_text = " ".join(f"ZXQSEGMENT{i:04d}QXZ {segments[i][0]}" for i in translatable)
        result = translator(marker_text)
        found = {int(number): text for number, text in MARKER.findall(result)}
        if set(found) != set(translatable):
            raise RuntimeError("Translation service altered or omitted segment markers")
        for i in translatable:
            segments[i] = (found[i].strip(), True)
        lines.append("".join(value for value, _ in segments))
    output = "".join(lines)
    # Russian words may remain in protected labels (for example the language switcher).
    return output


def main() -> None:
    with open("README.ru.md", encoding="utf-8") as source_file:
        translated = translate_document(source_file.read())
    with open("README.md", "w", encoding="utf-8", newline="") as output_file:
        output_file.write(translated)


if __name__ == "__main__":
    main()
