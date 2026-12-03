#!/usr/bin/env python3
"""Build dictionaries.json and flat GitHub Release assets for the App Store.

Usage:
    python tools_local/build_dict_catalog.py --assets-dir .pio/dict-release-assets --manifest ../appstore-branch/dictionaries.json
"""
from __future__ import annotations

import argparse
import gzip
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
import urllib.request
import zipfile

UPSTREAM_VERSION = "2.0.4"
UPSTREAM_URL = (
    "https://github.com/manuelx900/CrossNext/releases/download/"
    f"{UPSTREAM_VERSION}/CrossNext-Resources.zip"
)
UPSTREAM_SHA256 = "a830be351ed9d4c24126e76a7e85c452f09d34aa4cd551c64b6c1ef815a1ad2a"

RELEASE_TAG = "dictionaries-v1"
RELEASE_BASE_URL = f"https://github.com/loitq07/CrossNext-for-Sticky/releases/download/{RELEASE_TAG}/"

CATUSF_BASE = "https://github.com/catusf/tudien/releases/download/v4.4/"
WIKDICT_BASE = "https://download.wikdict.com/dictionaries/stardict/"
XXYZZ_BASE = "https://github.com/xxyzz/wiktionary_stardict/releases/download/20261128/"
FREEDICT_BASE = "https://download.freedict.org/dictionaries/"

LANGUAGES = [
    {"code": "en", "name": "English", "viName": "Tiếng Anh"},
    {"code": "vi", "name": "Vietnamese", "viName": "Tiếng Việt"},
    {"code": "ar", "name": "Arabic", "viName": "Tiếng Ả Rập"},
    {"code": "zh", "name": "Chinese", "viName": "Tiếng Trung"},
    {"code": "fr", "name": "French", "viName": "Tiếng Pháp"},
    {"code": "de", "name": "German", "viName": "Tiếng Đức"},
    {"code": "ja", "name": "Japanese", "viName": "Tiếng Nhật"},
    {"code": "ko", "name": "Korean", "viName": "Tiếng Hàn"},
    {"code": "es", "name": "Spanish", "viName": "Tiếng Tây Ban Nha"},
    {"code": "it", "name": "Italian", "viName": "Tiếng Ý"},
    {"code": "pt", "name": "Portuguese", "viName": "Tiếng Bồ Đào Nha"},
    {"code": "ru", "name": "Russian", "viName": "Tiếng Nga"},
    {"code": "nl", "name": "Dutch", "viName": "Tiếng Hà Lan"},
    {"code": "pl", "name": "Polish", "viName": "Tiếng Ba Lan"},
    {"code": "tr", "name": "Turkish", "viName": "Tiếng Thổ Nhĩ Kỳ"},
    {"code": "sv", "name": "Swedish", "viName": "Tiếng Thụy Điển"},
    {"code": "cs", "name": "Czech", "viName": "Tiếng Séc"},
    {"code": "el", "name": "Greek", "viName": "Tiếng Hy Lạp"},
    {"code": "th", "name": "Thai", "viName": "Tiếng Thái"},
    {"code": "id", "name": "Indonesian", "viName": "Tiếng Indonesia"},
    {"code": "hi", "name": "Hindi", "viName": "Tiếng Hindi"},
]

# (id, folder, en_name, vi_name, en_desc, vi_desc, langs, kind, src_arg, extra_ifo)
DICTIONARIES = [
    # --- Featured diverse languages first so "All" starts balanced ---
    (
        "en-simple",
        "English Simple",
        "ENGLISH SIMPLE",
        "Anh - Anh (English Simple)",
        "Simple English definitions (Wiktionary)",
        "Giải nghĩa tiếng Anh đơn giản (Wiktionary)",
        ["en"],
        "upstream",
        "dictionaries/English Simple/",
        None,
    ),
    (
        "en-vi",
        "English-Vietnamese",
        "ENGLISH - VIETNAMESE",
        "Anh - Việt (386k từ)",
        "English to Vietnamese (386k entries, OVDP)",
        "Từ điển Anh - Việt (386k từ, Hồ Ngọc Đức)",
        ["en", "vi"],
        "zip_url",
        CATUSF_BASE + "star_anhviet.stardict.zip",
        "lang_from=en\n",
    ),
    (
        "en-ar",
        "FreeDict EN-AR",
        "ENGLISH - ARABIC",
        "Anh - Ả Rập",
        "English to Arabic (87k entries, FreeDict)",
        "Từ điển Anh - Ả Rập (87k từ, FreeDict)",
        ["en", "ar"],
        "tar_url",
        FREEDICT_BASE + "eng-ara/0.6.3/freedict-eng-ara-0.6.3.stardict.tar.xz",
        "lang_from=en\n",
    ),
    (
        "en-es",
        "WikDict EN-ES",
        "ENGLISH - SPANISH",
        "Anh - Tây Ban Nha",
        "English to Spanish (WikDict)",
        "Từ điển Anh - Tây Ban Nha (WikDict)",
        ["en", "es"],
        "upstream",
        "dictionaries/WikDict EN-ES/",
        None,
    ),
    (
        "en-fr",
        "WikDict EN-FR",
        "ENGLISH - FRENCH",
        "Anh - Pháp",
        "English to French (WikDict)",
        "Từ điển Anh - Pháp (WikDict)",
        ["en", "fr"],
        "upstream",
        "dictionaries/WikDict EN-FR/",
        None,
    ),
    (
        "en-de",
        "WikDict EN-DE",
        "ENGLISH - GERMAN",
        "Anh - Đức",
        "English to German (WikDict)",
        "Từ điển Anh - Đức (WikDict)",
        ["en", "de"],
        "upstream",
        "dictionaries/WikDict EN-DE/",
        None,
    ),
    (
        "en-ja",
        "WikDict EN-JA",
        "ENGLISH - JAPANESE",
        "Anh - Nhật",
        "English to Japanese (WikDict)",
        "Từ điển Anh - Nhật (WikDict)",
        ["en", "ja"],
        "zip_url",
        WIKDICT_BASE + "wikdict-en-ja.zip",
        None,
    ),
    (
        "en-zh",
        "WikDict EN-ZH",
        "ENGLISH - CHINESE",
        "Anh - Trung",
        "English to Chinese (WikDict)",
        "Từ điển Anh - Trung (WikDict)",
        ["en", "zh"],
        "zip_url",
        WIKDICT_BASE + "wikdict-en-zh.zip",
        None,
    ),
    (
        "ko-en",
        "Wiktionary KO-EN",
        "KOREAN - ENGLISH",
        "Hàn - Anh",
        "Korean to English (56k entries, Wiktionary)",
        "Từ điển Hàn - Anh (56k từ, Wiktionary)",
        ["ko", "en"],
        "tar_url",
        XXYZZ_BASE + "ko-en.tar.zst",
        None,
    ),
    (
        "en-it",
        "WikDict EN-IT",
        "ENGLISH - ITALIAN",
        "Anh - Ý",
        "English to Italian (WikDict)",
        "Từ điển Anh - Ý (WikDict)",
        ["en", "it"],
        "zip_url",
        WIKDICT_BASE + "wikdict-en-it.zip",
        None,
    ),
    (
        "en-pt",
        "WikDict EN-PT",
        "ENGLISH - PORTUGUESE",
        "Anh - Bồ Đào Nha",
        "English to Portuguese (WikDict)",
        "Từ điển Anh - Bồ Đào Nha (WikDict)",
        ["en", "pt"],
        "upstream",
        "dictionaries/WikDict EN-PT/",
        None,
    ),
    (
        "en-ru",
        "WikDict EN-RU",
        "ENGLISH - RUSSIAN",
        "Anh - Nga",
        "English to Russian (WikDict)",
        "Từ điển Anh - Nga (WikDict)",
        ["en", "ru"],
        "zip_url",
        WIKDICT_BASE + "wikdict-en-ru.zip",
        None,
    ),
    # --- Monolingual global dictionaries ---
    (
        "es-es",
        "Spanish Wiktionary",
        "SPANISH MONOLINGUAL",
        "Đơn ngữ Tây Ban Nha",
        "Spanish monolingual definitions (Wiktionary)",
        "Từ điển đơn ngữ tiếng Tây Ban Nha",
        ["es"],
        "upstream",
        "dictionaries/Spanish Wiktionary/",
        None,
    ),
    (
        "fr-fr",
        "French Wiktionary",
        "FRENCH MONOLINGUAL",
        "Đơn ngữ Pháp",
        "French monolingual definitions (546k, Wiktionary)",
        "Từ điển đơn ngữ tiếng Pháp (546k từ)",
        ["fr"],
        "tar_url",
        XXYZZ_BASE + "fr-fr.tar.zst",
        None,
    ),
    (
        "de-de",
        "German Wiktionary",
        "GERMAN MONOLINGUAL",
        "Đơn ngữ Đức",
        "German monolingual definitions (186k, Wiktionary)",
        "Từ điển đơn ngữ tiếng Đức (186k từ)",
        ["de"],
        "tar_url",
        XXYZZ_BASE + "de-de.tar.zst",
        None,
    ),
    (
        "it-it",
        "Italian Wiktionary",
        "ITALIAN MONOLINGUAL",
        "Đơn ngữ Ý",
        "Italian monolingual definitions (302k, Wiktionary)",
        "Từ điển đơn ngữ tiếng Ý (302k từ)",
        ["it"],
        "tar_url",
        XXYZZ_BASE + "it-it.tar.zst",
        None,
    ),
    (
        "pt-pt",
        "Portuguese Wiktionary",
        "PORTUGUESE MONOLINGUAL",
        "Đơn ngữ Bồ Đào Nha",
        "Portuguese monolingual definitions (96k, Wiktionary)",
        "Từ điển đơn ngữ tiếng Bồ Đào Nha (96k từ)",
        ["pt"],
        "tar_url",
        XXYZZ_BASE + "pt-pt.tar.zst",
        None,
    ),
    (
        "ja-ja",
        "Japanese Wiktionary",
        "JAPANESE MONOLINGUAL",
        "Đơn ngữ Nhật",
        "Japanese monolingual definitions (118k, Wiktionary)",
        "Từ điển đơn ngữ tiếng Nhật (118k từ)",
        ["ja"],
        "tar_url",
        XXYZZ_BASE + "ja-ja.tar.zst",
        None,
    ),
    (
        "zh-zh",
        "Chinese Wiktionary",
        "CHINESE MONOLINGUAL",
        "Đơn ngữ Trung",
        "Chinese monolingual definitions (65k, Wiktionary)",
        "Từ điển đơn ngữ tiếng Trung (65k từ)",
        ["zh"],
        "tar_url",
        XXYZZ_BASE + "zh-zh.tar.zst",
        None,
    ),
    (
        "nl-nl",
        "Dutch Wiktionary",
        "DUTCH MONOLINGUAL",
        "Đơn ngữ Hà Lan",
        "Dutch monolingual definitions (Wiktionary)",
        "Từ điển đơn ngữ tiếng Hà Lan",
        ["nl"],
        "tar_url",
        XXYZZ_BASE + "nl-nl.tar.zst",
        None,
    ),
    (
        "pl-pl",
        "Polish Wiktionary",
        "POLISH MONOLINGUAL",
        "Đơn ngữ Ba Lan",
        "Polish monolingual definitions (Wiktionary)",
        "Từ điển đơn ngữ tiếng Ba Lan",
        ["pl"],
        "tar_url",
        XXYZZ_BASE + "pl-pl.tar.zst",
        None,
    ),
    (
        "vi-vi",
        "Vietnamese",
        "VIETNAMESE MONOLINGUAL",
        "Từ điển Tiếng Việt",
        "Vietnamese monolingual (23.8k entries)",
        "Từ điển Tiếng Việt (23.8k từ, Hồ Ngọc Đức)",
        ["vi"],
        "zip_url",
        CATUSF_BASE + "star_vietviet.stardict.zip",
        None,
    ),
    # --- Reverse & additional bilingual global dictionaries ---
    (
        "ar-en",
        "Wiktionary AR-EN",
        "ARABIC - ENGLISH",
        "Ả Rập - Anh",
        "Arabic to English (151k entries, Wiktionary)",
        "Từ điển Ả Rập - Anh (151k từ, Wiktionary)",
        ["ar", "en"],
        "tar_url",
        XXYZZ_BASE + "ar-en.tar.zst",
        None,
    ),
    (
        "es-en",
        "WikDict ES-EN",
        "SPANISH - ENGLISH",
        "Tây Ban Nha - Anh",
        "Spanish to English (WikDict)",
        "Từ điển Tây Ban Nha - Anh (WikDict)",
        ["es", "en"],
        "upstream",
        "dictionaries/WikDict ES-EN/",
        None,
    ),
    (
        "fr-en",
        "WikDict FR-EN",
        "FRENCH - ENGLISH",
        "Pháp - Anh",
        "French to English (WikDict)",
        "Từ điển Pháp - Anh (WikDict)",
        ["fr", "en"],
        "upstream",
        "dictionaries/WikDict FR-EN/",
        None,
    ),
    (
        "de-en",
        "WikDict DE-EN",
        "GERMAN - ENGLISH",
        "Đức - Anh",
        "German to English (WikDict)",
        "Từ điển Đức - Anh (WikDict)",
        ["de", "en"],
        "upstream",
        "dictionaries/WikDict DE-EN/",
        None,
    ),
    (
        "it-en",
        "WikDict IT-EN",
        "ITALIAN - ENGLISH",
        "Ý - Anh",
        "Italian to English (WikDict)",
        "Từ điển Ý - Anh (WikDict)",
        ["it", "en"],
        "zip_url",
        WIKDICT_BASE + "wikdict-it-en.zip",
        None,
    ),
    (
        "pt-en",
        "WikDict PT-EN",
        "PORTUGUESE - ENGLISH",
        "Bồ Đào Nha - Anh",
        "Portuguese to English (WikDict)",
        "Từ điển Bồ Đào Nha - Anh (WikDict)",
        ["pt", "en"],
        "upstream",
        "dictionaries/WikDict PT-EN/",
        None,
    ),
    (
        "ru-en",
        "WikDict RU-EN",
        "RUSSIAN - ENGLISH",
        "Nga - Anh",
        "Russian to English (WikDict)",
        "Từ điển Nga - Anh (WikDict)",
        ["ru", "en"],
        "zip_url",
        WIKDICT_BASE + "wikdict-ru-en.zip",
        None,
    ),
    (
        "ja-en",
        "WikDict JA-EN",
        "JAPANESE - ENGLISH",
        "Nhật - Anh",
        "Japanese to English (WikDict)",
        "Từ điển Nhật - Anh (WikDict)",
        ["ja", "en"],
        "zip_url",
        WIKDICT_BASE + "wikdict-ja-en.zip",
        None,
    ),
    (
        "zh-en",
        "WikDict ZH-EN",
        "CHINESE - ENGLISH",
        "Trung - Anh",
        "Chinese to English (WikDict)",
        "Từ điển Trung - Anh (WikDict)",
        ["zh", "en"],
        "zip_url",
        WIKDICT_BASE + "wikdict-zh-en.zip",
        None,
    ),
    (
        "en-nl",
        "WikDict EN-NL",
        "ENGLISH - DUTCH",
        "Anh - Hà Lan",
        "English to Dutch (WikDict)",
        "Từ điển Anh - Hà Lan (WikDict)",
        ["en", "nl"],
        "zip_url",
        WIKDICT_BASE + "wikdict-en-nl.zip",
        None,
    ),
    (
        "nl-en",
        "WikDict NL-EN",
        "DUTCH - ENGLISH",
        "Hà Lan - Anh",
        "Dutch to English (WikDict)",
        "Từ điển Hà Lan - Anh (WikDict)",
        ["nl", "en"],
        "zip_url",
        WIKDICT_BASE + "wikdict-nl-en.zip",
        None,
    ),
    (
        "en-pl",
        "WikDict EN-PL",
        "ENGLISH - POLISH",
        "Anh - Ba Lan",
        "English to Polish (WikDict)",
        "Từ điển Anh - Ba Lan (WikDict)",
        ["en", "pl"],
        "zip_url",
        WIKDICT_BASE + "wikdict-en-pl.zip",
        None,
    ),
    (
        "pl-en",
        "WikDict PL-EN",
        "POLISH - ENGLISH",
        "Ba Lan - Anh",
        "Polish to English (WikDict)",
        "Từ điển Ba Lan - Anh (WikDict)",
        ["pl", "en"],
        "zip_url",
        WIKDICT_BASE + "wikdict-pl-en.zip",
        None,
    ),
    (
        "en-tr",
        "WikDict EN-TR",
        "ENGLISH - TURKISH",
        "Anh - Thổ Nhĩ Kỳ",
        "English to Turkish (WikDict)",
        "Từ điển Anh - Thổ Nhĩ Kỳ (WikDict)",
        ["en", "tr"],
        "zip_url",
        WIKDICT_BASE + "wikdict-en-tr.zip",
        None,
    ),
    (
        "tr-en",
        "WikDict TR-EN",
        "TURKISH - ENGLISH",
        "Thổ Nhĩ Kỳ - Anh",
        "Turkish to English (WikDict)",
        "Từ điển Thổ Nhĩ Kỳ - Anh (WikDict)",
        ["tr", "en"],
        "zip_url",
        WIKDICT_BASE + "wikdict-tr-en.zip",
        None,
    ),
    (
        "en-sv",
        "WikDict EN-SV",
        "ENGLISH - SWEDISH",
        "Anh - Thụy Điển",
        "English to Swedish (WikDict)",
        "Từ điển Anh - Thụy Điển (WikDict)",
        ["en", "sv"],
        "zip_url",
        WIKDICT_BASE + "wikdict-en-sv.zip",
        None,
    ),
    (
        "sv-en",
        "WikDict SV-EN",
        "SWEDISH - ENGLISH",
        "Thụy Điển - Anh",
        "Swedish to English (WikDict)",
        "Từ điển Thụy Điển - Anh (WikDict)",
        ["sv", "en"],
        "zip_url",
        WIKDICT_BASE + "wikdict-sv-en.zip",
        None,
    ),
    (
        "en-cs",
        "WikDict EN-CS",
        "ENGLISH - CZECH",
        "Anh - Séc",
        "English to Czech (WikDict)",
        "Từ điển Anh - Séc (WikDict)",
        ["en", "cs"],
        "zip_url",
        WIKDICT_BASE + "wikdict-en-cs.zip",
        None,
    ),
    (
        "cs-en",
        "WikDict CS-EN",
        "CZECH - ENGLISH",
        "Séc - Anh",
        "Czech to English (WikDict)",
        "Từ điển Séc - Anh (WikDict)",
        ["cs", "en"],
        "zip_url",
        WIKDICT_BASE + "wikdict-cs-en.zip",
        None,
    ),
    (
        "en-el",
        "WikDict EN-EL",
        "ENGLISH - GREEK",
        "Anh - Hy Lạp",
        "English to Greek (WikDict)",
        "Từ điển Anh - Hy Lạp (WikDict)",
        ["en", "el"],
        "zip_url",
        WIKDICT_BASE + "wikdict-en-el.zip",
        None,
    ),
    (
        "el-en",
        "WikDict EL-EN",
        "GREEK - ENGLISH",
        "Hy Lạp - Anh",
        "Greek to English (WikDict)",
        "Từ điển Hy Lạp - Anh (WikDict)",
        ["el", "en"],
        "zip_url",
        WIKDICT_BASE + "wikdict-el-en.zip",
        None,
    ),
    (
        "en-th",
        "Wiktionary EN-TH",
        "ENGLISH - THAI",
        "Anh - Thái",
        "English to Thai (Wiktionary)",
        "Từ điển Anh - Thái (Wiktionary)",
        ["en", "th"],
        "tar_url",
        XXYZZ_BASE + "en-th.tar.zst",
        "lang_from=en\n",
    ),
    (
        "th-en",
        "Wiktionary TH-EN",
        "THAI - ENGLISH",
        "Thái - Anh",
        "Thai to English (Wiktionary)",
        "Từ điển Thái - Anh (Wiktionary)",
        ["th", "en"],
        "tar_url",
        XXYZZ_BASE + "th-en.tar.zst",
        None,
    ),
    (
        "en-id",
        "WikDict EN-ID",
        "ENGLISH - INDONESIAN",
        "Anh - Indonesia",
        "English to Indonesian (WikDict)",
        "Từ điển Anh - Indonesia (WikDict)",
        ["en", "id"],
        "zip_url",
        WIKDICT_BASE + "wikdict-en-id.zip",
        None,
    ),
    (
        "id-en",
        "Wiktionary ID-EN",
        "INDONESIAN - ENGLISH",
        "Indonesia - Anh",
        "Indonesian to English (Wiktionary)",
        "Từ điển Indonesia - Anh (Wiktionary)",
        ["id", "en"],
        "tar_url",
        XXYZZ_BASE + "id-en.tar.zst",
        None,
    ),
    (
        "hi-en",
        "Wiktionary HI-EN",
        "HINDI - ENGLISH",
        "Hindi - Anh",
        "Hindi to English (Wiktionary)",
        "Từ điển Hindi - Anh (Wiktionary)",
        ["hi", "en"],
        "tar_url",
        XXYZZ_BASE + "hi-en.tar.zst",
        None,
    ),
    # --- Additional Vietnamese bilingual dictionaries ---
    (
        "vi-en",
        "Vietnamese-English",
        "VIETNAMESE - ENGLISH",
        "Việt - Anh (42k từ)",
        "Vietnamese to English (42k entries, OVDP)",
        "Từ điển Việt - Anh (42k từ, Hồ Ngọc Đức)",
        ["vi", "en"],
        "zip_url",
        CATUSF_BASE + "star_vietanh.stardict.zip",
        None,
    ),
    (
        "ja-vi",
        "Japanese-Vietnamese",
        "JAPANESE - VIETNAMESE",
        "Nhật - Việt (172k từ)",
        "Japanese to Vietnamese (172k entries, OVDP)",
        "Từ điển Nhật - Việt (172k từ, OVDP)",
        ["ja", "vi"],
        "zip_url",
        CATUSF_BASE + "star_nhatviet.stardict.zip",
        None,
    ),
    (
        "zh-vi",
        "Chinese-Vietnamese",
        "CHINESE - VIETNAMESE",
        "Trung - Việt (161k từ)",
        "Chinese to Vietnamese (161k entries, OVDP)",
        "Từ điển Trung - Việt (161k từ, OVDP)",
        ["zh", "vi"],
        "zip_url",
        CATUSF_BASE + "star_trungviet.stardict.zip",
        None,
    ),
    (
        "ko-vi",
        "Korean-Vietnamese",
        "KOREAN - VIETNAMESE",
        "Hàn - Việt (49.8k từ)",
        "Korean to Vietnamese (49.8k entries, OVDP)",
        "Từ điển Hàn - Việt (49.8k từ, OVDP)",
        ["ko", "vi"],
        "zip_url",
        CATUSF_BASE + "star_hanviet.stardict.zip",
        None,
    ),
    (
        "vi-ko",
        "Vietnamese-Korean",
        "VIETNAMESE - KOREAN",
        "Việt - Hàn (22.1k từ)",
        "Vietnamese to Korean (22.1k entries, OVDP)",
        "Từ điển Việt - Hàn (22.1k từ, OVDP)",
        ["vi", "ko"],
        "zip_url",
        CATUSF_BASE + "star_viethan.stardict.zip",
        None,
    ),
    (
        "fr-vi",
        "French-Vietnamese",
        "FRENCH - VIETNAMESE",
        "Pháp - Việt (47.4k từ)",
        "French to Vietnamese (47.4k entries, OVDP)",
        "Từ điển Pháp - Việt (47.4k từ, OVDP)",
        ["fr", "vi"],
        "zip_url",
        CATUSF_BASE + "star_phapviet.stardict.zip",
        None,
    ),
]


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def fetch_cached(url: str, dest: Path, expected_sha256: str | None = None) -> Path:
    dest.parent.mkdir(parents=True, exist_ok=True)
    if dest.exists():
        if expected_sha256 is None or sha256_file(dest) == expected_sha256:
            return dest
    print(f"Downloading {url} ...", flush=True)
    part = dest.with_suffix(dest.suffix + ".part")
    req = urllib.request.Request(url, headers={"User-Agent": "CrossNext-DictBuilder/1.0"})
    with urllib.request.urlopen(req, timeout=180) as resp, open(part, "wb") as out:
        while True:
            chunk = resp.read(1 << 16)
            if not chunk:
                break
            out.write(chunk)
    if expected_sha256 is not None and sha256_file(part) != expected_sha256:
        sys.exit(f"SHA-256 mismatch for {url}")
    part.replace(dest)
    return dest


def asset_name(dict_id: str, filename: str) -> str:
    clean = "".join(c if c.isalnum() or c in "._-" else "-" for c in filename)
    return f"{dict_id}--{clean}"


def validate_dictionary(folder: str, files_map: dict[str, bytes]) -> None:
    if len(folder.encode("utf-8")) > 31:
        sys.exit(f"Folder name exceeds 31 UTF-8 bytes: {folder}")
    if folder.startswith(".") or "/" in folder or "\\" in folder:
        sys.exit(f"Invalid folder name: {folder}")
    stems = [name[:-4] for name in files_map if name.endswith(".idx") and not name.startswith("._")]
    if len(stems) != 1:
        sys.exit(f"{folder}: expected exactly 1 .idx stem, found {stems}")
    stem = stems[0]
    if f"{stem}.dict" not in files_map and f"{stem}.dict.dz" not in files_map:
        sys.exit(f"{folder}: missing {stem}.dict or {stem}.dict.dz")
    ifo_name = f"{stem}.ifo"
    if ifo_name in files_map:
        ifo_text = files_map[ifo_name].decode("utf-8", errors="replace")
        if "idxoffsetbits=64" in ifo_text:
            sys.exit(f"{folder}: unsupported idxoffsetbits=64")
    longest = len(f"/dictionaries/{folder}/{stem}.dict.dz")
    if longest >= 150:
        sys.exit(f"{folder}: path too long ({longest} chars)")


def extract_upstream(upstream_zip: zipfile.ZipFile, prefix: str) -> dict[str, bytes]:
    out: dict[str, bytes] = {}
    for info in upstream_zip.infolist():
        if info.is_dir() or not info.filename.startswith(prefix):
            continue
        rel = info.filename[len(prefix) :]
        if "/" in rel or rel.startswith("._"):
            continue
        out[rel] = upstream_zip.read(info.filename)
    return out


def normalize_extracted_files(raw_files: dict[str, bytes]) -> dict[str, bytes]:
    """Decompress .idx.gz/.syn.gz and keep only StarDict + license files."""
    out: dict[str, bytes] = {}
    for base, data in raw_files.items():
        if base.startswith("._") or base.endswith(".syn.dz"):
            continue
        if base.endswith(".idx.gz"):
            out[base[:-3]] = gzip.decompress(data)
        elif base.endswith(".syn.gz"):
            out[base[:-3]] = gzip.decompress(data)
        elif base.endswith((".ifo", ".idx", ".dict", ".dict.dz", ".syn")) or base.startswith(
            ("LICENSE", "COPYING", "ATTRIBUTION")
        ):
            out[base] = data
    return out


def extract_zip_url(url: str, cache_dir: Path) -> dict[str, bytes]:
    filename = url.rsplit("/", 1)[1]
    zip_path = fetch_cached(url, cache_dir / filename)
    raw: dict[str, bytes] = {}
    with zipfile.ZipFile(zip_path) as z:
        for info in z.infolist():
            if info.is_dir():
                continue
            base = info.filename.rsplit("/", 1)[-1]
            if base:
                raw[base] = z.read(info.filename)
    return normalize_extracted_files(raw)


def extract_tar_url(url: str, cache_dir: Path, dict_id: str) -> dict[str, bytes]:
    filename = url.rsplit("/", 1)[1]
    tar_path = fetch_cached(url, cache_dir / filename)
    ext_dir = cache_dir / f"_ext_{dict_id}"
    if ext_dir.exists():
        shutil.rmtree(ext_dir)
    ext_dir.mkdir(parents=True)
    subprocess.run(
        [
            "tar",
            "-xf",
            str(tar_path),
            "-C",
            str(ext_dir),
            "--include=*.ifo",
            "--include=*.idx",
            "--include=*.idx.gz",
            "--include=*.dict",
            "--include=*.dict.dz",
            "--include=*.syn",
            "--include=*.syn.gz",
            "--include=*LICENSE*",
            "--include=*COPYING*",
            "--include=*ATTRIBUTION*",
        ],
        capture_output=True,
    )
    raw: dict[str, bytes] = {}
    for p in ext_dir.rglob("*"):
        if p.is_file():
            raw[p.name] = p.read_bytes()
    shutil.rmtree(ext_dir, ignore_errors=True)
    return normalize_extracted_files(raw)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--assets-dir", type=Path, required=True)
    parser.add_argument("--manifest", type=Path, required=True)
    parser.add_argument(
        "--cache",
        type=Path,
        default=Path(__file__).resolve().parents[1] / ".pio" / "upstream-resources",
    )
    args = parser.parse_args()

    upstream_path = fetch_cached(
        UPSTREAM_URL,
        args.cache / f"CrossNext-Resources-{UPSTREAM_VERSION}.zip",
        UPSTREAM_SHA256,
    )

    if args.assets_dir.exists():
        shutil.rmtree(args.assets_dir)
    args.assets_dir.mkdir(parents=True, exist_ok=True)
    args.manifest.parent.mkdir(parents=True, exist_ok=True)

    manifest_entries = []
    used_langs: set[str] = set()
    with zipfile.ZipFile(upstream_path) as upstream_zip:
        for dict_id, folder, en_name, vi_name, en_desc, vi_desc, langs, kind, src_arg, extra_ifo in DICTIONARIES:
            if kind == "upstream":
                files_map = extract_upstream(upstream_zip, src_arg)
            elif kind == "zip_url":
                files_map = extract_zip_url(src_arg, args.cache / "dict-zips")
            elif kind == "tar_url":
                files_map = extract_tar_url(src_arg, args.cache / "dict-tars", dict_id)
            else:
                sys.exit(f"Unknown source kind: {kind}")

            if extra_ifo:
                for fname in list(files_map):
                    if fname.endswith(".ifo"):
                        text = files_map[fname].decode("utf-8", errors="replace")
                        if not text.endswith("\n"):
                            text += "\n"
                        if extra_ifo.strip() not in text:
                            text += extra_ifo
                        files_map[fname] = text.encode("utf-8")

            validate_dictionary(folder, files_map)

            file_records = []
            total_bytes = 0
            for fname in sorted(files_map):
                data = files_map[fname]
                aname = asset_name(dict_id, fname)
                (args.assets_dir / aname).write_bytes(data)
                file_records.append(
                    {
                        "name": fname,
                        "asset": aname,
                        "size": len(data),
                        "sha256": sha256_bytes(data),
                    }
                )
                total_bytes += len(data)

            used_langs.update(langs)
            manifest_entries.append(
                {
                    "id": dict_id,
                    "folder": folder,
                    "name": en_name,
                    "viName": vi_name,
                    "desc": en_desc,
                    "viDesc": vi_desc,
                    "langs": langs,
                    "size": total_bytes,
                    "files": file_records,
                }
            )
            print(
                f"  {dict_id:10s} -> /dictionaries/{folder}/ "
                f"({len(file_records)} files, {total_bytes / (1024 * 1024):.2f} MB)"
            )

    manifest = {
        "version": 1,
        "baseUrl": RELEASE_BASE_URL,
        "languages": [l for l in LANGUAGES if l["code"] in used_langs],
        "dictionaries": manifest_entries,
    }
    args.manifest.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"Wrote {args.manifest} ({args.manifest.stat().st_size:,} bytes, {len(manifest_entries)} dictionaries)")


if __name__ == "__main__":
    main()
