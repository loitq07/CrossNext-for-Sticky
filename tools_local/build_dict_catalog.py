#!/usr/bin/env python3
"""Build dictionaries.json and flat GitHub Release assets for the App Store.

Usage:
    python tools_local/build_dict_catalog.py --assets-dir .pio/dict-release-assets --manifest ../appstore-branch/dictionaries.json

Sources:
1. Local cached CrossNext-Resources-2.0.4.zip (or downloaded if missing) for the
   10 curated CrossNext dictionaries (English Simple, Spanish Wiktionary, EN<->ES/FR/DE/PT).
2. Open Vietnamese Dictionary Project (OVDP / Ho Ngoc Duc) StarDict archives
   from catusf/tudien v4.4 for Vietnamese dictionaries (EN-VI, VI-EN, VI, JA-VI,
   ZH-VI, KO-VI, VI-KO, FR-VI).
3. WikDict StarDict archives (CC BY-SA 4.0) for EN<->IT/RU/JA/ZH.
"""
from __future__ import annotations

import argparse
import hashlib
import io
import json
from pathlib import Path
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

# (id, folder, en_name, vi_name, en_desc, vi_desc, source_kind, source_arg, extra_ifo_line)
DICTIONARIES = [
    # --- Vietnamese & Vietnam-focused bilingual ---
    (
        "en-vi",
        "English-Vietnamese",
        "ENGLISH - VIETNAMESE",
        "Anh - Việt",
        "English to Vietnamese (386k entries, OVDP)",
        "Từ điển Anh - Việt (386k từ, Hồ Ngọc Đức)",
        "zip_url",
        CATUSF_BASE + "star_anhviet.stardict.zip",
        "lang_from=en\n",
    ),
    (
        "vi-en",
        "Vietnamese-English",
        "VIETNAMESE - ENGLISH",
        "Việt - Anh",
        "Vietnamese to English (42k entries, OVDP)",
        "Từ điển Việt - Anh (42k từ, Hồ Ngọc Đức)",
        "zip_url",
        CATUSF_BASE + "star_vietanh.stardict.zip",
        None,
    ),
    (
        "vi-vi",
        "Vietnamese",
        "VIETNAMESE",
        "Từ điển Tiếng Việt",
        "Vietnamese monolingual (23.8k entries)",
        "Từ điển Tiếng Việt (23.8k từ, Hồ Ngọc Đức)",
        "zip_url",
        CATUSF_BASE + "star_vietviet.stardict.zip",
        None,
    ),
    (
        "ja-vi",
        "Japanese-Vietnamese",
        "JAPANESE - VIETNAMESE",
        "Nhật - Việt",
        "Japanese to Vietnamese (172k entries, OVDP)",
        "Từ điển Nhật - Việt (172k từ, OVDP)",
        "zip_url",
        CATUSF_BASE + "star_nhatviet.stardict.zip",
        None,
    ),
    (
        "zh-vi",
        "Chinese-Vietnamese",
        "CHINESE - VIETNAMESE",
        "Trung - Việt",
        "Chinese to Vietnamese (161k entries, OVDP)",
        "Từ điển Trung - Việt (161k từ, OVDP)",
        "zip_url",
        CATUSF_BASE + "star_trungviet.stardict.zip",
        None,
    ),
    (
        "ko-vi",
        "Korean-Vietnamese",
        "KOREAN - VIETNAMESE",
        "Hàn - Việt",
        "Korean to Vietnamese (49.8k entries, OVDP)",
        "Từ điển Hàn - Việt (49.8k từ, OVDP)",
        "zip_url",
        CATUSF_BASE + "star_hanviet.stardict.zip",
        None,
    ),
    (
        "vi-ko",
        "Vietnamese-Korean",
        "VIETNAMESE - KOREAN",
        "Việt - Hàn",
        "Vietnamese to Korean (22.1k entries, OVDP)",
        "Từ điển Việt - Hàn (22.1k từ, OVDP)",
        "zip_url",
        CATUSF_BASE + "star_viethan.stardict.zip",
        None,
    ),
    (
        "fr-vi",
        "French-Vietnamese",
        "FRENCH - VIETNAMESE",
        "Pháp - Việt",
        "French to Vietnamese (47.4k entries, OVDP)",
        "Từ điển Pháp - Việt (47.4k từ, OVDP)",
        "zip_url",
        CATUSF_BASE + "star_phapviet.stardict.zip",
        None,
    ),
    # --- Monolingual ---
    (
        "en-simple",
        "English Simple",
        "ENGLISH SIMPLE",
        "Từ điển Anh - Anh",
        "Simple English definitions (Wiktionary)",
        "Giải nghĩa tiếng Anh đơn giản (Wiktionary)",
        "upstream",
        "dictionaries/English Simple/",
        None,
    ),
    (
        "es-es",
        "Spanish Wiktionary",
        "SPANISH WIKTIONARY",
        "Từ điển Tây Ban Nha",
        "Spanish monolingual definitions",
        "Từ điển đơn ngữ tiếng Tây Ban Nha",
        "upstream",
        "dictionaries/Spanish Wiktionary/",
        None,
    ),
    # --- Major European & Asian pairs (WikDict / CrossNext) ---
    (
        "en-es",
        "WikDict EN-ES",
        "ENGLISH - SPANISH",
        "Anh - Tây Ban Nha",
        "English to Spanish (WikDict)",
        "Từ điển Anh - Tây Ban Nha (WikDict)",
        "upstream",
        "dictionaries/WikDict EN-ES/",
        None,
    ),
    (
        "es-en",
        "WikDict ES-EN",
        "SPANISH - ENGLISH",
        "Tây Ban Nha - Anh",
        "Spanish to English (WikDict)",
        "Từ điển Tây Ban Nha - Anh (WikDict)",
        "upstream",
        "dictionaries/WikDict ES-EN/",
        None,
    ),
    (
        "en-fr",
        "WikDict EN-FR",
        "ENGLISH - FRENCH",
        "Anh - Pháp",
        "English to French (WikDict)",
        "Từ điển Anh - Pháp (WikDict)",
        "upstream",
        "dictionaries/WikDict EN-FR/",
        None,
    ),
    (
        "fr-en",
        "WikDict FR-EN",
        "FRENCH - ENGLISH",
        "Pháp - Anh",
        "French to English (WikDict)",
        "Từ điển Pháp - Anh (WikDict)",
        "upstream",
        "dictionaries/WikDict FR-EN/",
        None,
    ),
    (
        "en-de",
        "WikDict EN-DE",
        "ENGLISH - GERMAN",
        "Anh - Đức",
        "English to German (WikDict)",
        "Từ điển Anh - Đức (WikDict)",
        "upstream",
        "dictionaries/WikDict EN-DE/",
        None,
    ),
    (
        "de-en",
        "WikDict DE-EN",
        "GERMAN - ENGLISH",
        "Đức - Anh",
        "German to English (WikDict)",
        "Từ điển Đức - Anh (WikDict)",
        "upstream",
        "dictionaries/WikDict DE-EN/",
        None,
    ),
    (
        "en-pt",
        "WikDict EN-PT",
        "ENGLISH - PORTUGUESE",
        "Anh - Bồ Đào Nha",
        "English to Portuguese (WikDict)",
        "Từ điển Anh - Bồ Đào Nha (WikDict)",
        "upstream",
        "dictionaries/WikDict EN-PT/",
        None,
    ),
    (
        "pt-en",
        "WikDict PT-EN",
        "PORTUGUESE - ENGLISH",
        "Bồ Đào Nha - Anh",
        "Portuguese to English (WikDict)",
        "Từ điển Bồ Đào Nha - Anh (WikDict)",
        "upstream",
        "dictionaries/WikDict PT-EN/",
        None,
    ),
    (
        "en-it",
        "WikDict EN-IT",
        "ENGLISH - ITALIAN",
        "Anh - Ý",
        "English to Italian (WikDict)",
        "Từ điển Anh - Ý (WikDict)",
        "zip_url",
        WIKDICT_BASE + "wikdict-en-it.zip",
        None,
    ),
    (
        "it-en",
        "WikDict IT-EN",
        "ITALIAN - ENGLISH",
        "Ý - Anh",
        "Italian to English (WikDict)",
        "Từ điển Ý - Anh (WikDict)",
        "zip_url",
        WIKDICT_BASE + "wikdict-it-en.zip",
        None,
    ),
    (
        "en-ru",
        "WikDict EN-RU",
        "ENGLISH - RUSSIAN",
        "Anh - Nga",
        "English to Russian (WikDict)",
        "Từ điển Anh - Nga (WikDict)",
        "zip_url",
        WIKDICT_BASE + "wikdict-en-ru.zip",
        None,
    ),
    (
        "ru-en",
        "WikDict RU-EN",
        "RUSSIAN - ENGLISH",
        "Nga - Anh",
        "Russian to English (WikDict)",
        "Từ điển Nga - Anh (WikDict)",
        "zip_url",
        WIKDICT_BASE + "wikdict-ru-en.zip",
        None,
    ),
    (
        "en-ja",
        "WikDict EN-JA",
        "ENGLISH - JAPANESE",
        "Anh - Nhật",
        "English to Japanese (WikDict)",
        "Từ điển Anh - Nhật (WikDict)",
        "zip_url",
        WIKDICT_BASE + "wikdict-en-ja.zip",
        None,
    ),
    (
        "ja-en",
        "WikDict JA-EN",
        "JAPANESE - ENGLISH",
        "Nhật - Anh",
        "Japanese to English (WikDict)",
        "Từ điển Nhật - Anh (WikDict)",
        "zip_url",
        WIKDICT_BASE + "wikdict-ja-en.zip",
        None,
    ),
    (
        "en-zh",
        "WikDict EN-ZH",
        "ENGLISH - CHINESE",
        "Anh - Trung",
        "English to Chinese (WikDict)",
        "Từ điển Anh - Trung (WikDict)",
        "zip_url",
        WIKDICT_BASE + "wikdict-en-zh.zip",
        None,
    ),
    (
        "zh-en",
        "WikDict ZH-EN",
        "CHINESE - ENGLISH",
        "Trung - Anh",
        "Chinese to English (WikDict)",
        "Từ điển Trung - Anh (WikDict)",
        "zip_url",
        WIKDICT_BASE + "wikdict-zh-en.zip",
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
    with urllib.request.urlopen(req, timeout=120) as resp, open(part, "wb") as out:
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


def extract_zip_url(url: str, cache_dir: Path) -> dict[str, bytes]:
    filename = url.rsplit("/", 1)[1]
    zip_path = fetch_cached(url, cache_dir / filename)
    out: dict[str, bytes] = {}
    with zipfile.ZipFile(zip_path) as z:
        for info in z.infolist():
            if info.is_dir():
                continue
            base = info.filename.rsplit("/", 1)[-1]
            # Skip macOS metadata and compressed .syn.dz (firmware reads uncompressed .syn only)
            if not base or base.startswith("._") or base.endswith(".syn.dz"):
                continue
            out[base] = z.read(info.filename)
    return out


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

    args.assets_dir.mkdir(parents=True, exist_ok=True)
    args.manifest.parent.mkdir(parents=True, exist_ok=True)

    manifest_entries = []
    with zipfile.ZipFile(upstream_path) as upstream_zip:
        for dict_id, folder, en_name, vi_name, en_desc, vi_desc, kind, src_arg, extra_ifo in DICTIONARIES:
            if kind == "upstream":
                files_map = extract_upstream(upstream_zip, src_arg)
            elif kind == "zip_url":
                files_map = extract_zip_url(src_arg, args.cache / "dict-zips")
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

            manifest_entries.append(
                {
                    "id": dict_id,
                    "folder": folder,
                    "name": en_name,
                    "viName": vi_name,
                    "desc": en_desc,
                    "viDesc": vi_desc,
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
        "dictionaries": manifest_entries,
    }
    args.manifest.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"Wrote {args.manifest} ({args.manifest.stat().st_size:,} bytes, {len(manifest_entries)} dictionaries)")


if __name__ == "__main__":
    main()
