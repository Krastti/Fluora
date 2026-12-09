#!/usr/bin/env python3
"""Translate the Russian root README into English using LibreTranslate."""

import json
import os
import re
import urllib.request

API_URL = os.environ.get("LIBRETRANSLATE_URL", "https://libretranslate.com/translate")


def translate(text: str) -> str:
    request = urllib.request.Request(
        API_URL,
        data=json.dumps({"q": text, "source": "ru", "target": "en", "format": "text"}).encode(),
        headers={"Content-Type": "application/json"},
    )
    with urllib.request.urlopen(request, timeout=60) as response:
        return json.load(response)["translatedText"]


def main() -> None:
    source = open("README.ru.md", encoding="utf-8").read()
    # Protect Markdown links, inline code, HTML, and fenced code from translation.
    pattern = re.compile(r"```[\s\S]*?```|`[^`]+`|\[[^]]+\]\([^)]*\)|<[^>]+>")
    protected: list[str] = []
    def hold(match: re.Match[str]) -> str:
        protected.append(match.group(0))
        return f"ZXQPROTECTED{len(protected)-1}QXZ"
    masked = pattern.sub(hold, source)
    translated = translate(masked)
    for index, value in enumerate(protected):
        translated = translated.replace(f"ZXQPROTECTED{index}QXZ", value)
    open("README.md", "w", encoding="utf-8").write(translated)


if __name__ == "__main__":
    main()
