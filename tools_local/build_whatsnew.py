#!/usr/bin/env python3
"""Build whatsnew.json for the App Store branch from Sticky release notes.

Reads CrossNext-build/docs/releases/CrossNext-Sticky-v*.md, extracts the
Vietnamese and English highlights for each version, and writes a compact JSON
manifest suitable for streaming on ESP32 (every string stays well below
StreamingJsonParser::TOKEN_BUF_SIZE = 2048 bytes).

Usage:
    python tools_local/build_whatsnew.py
    python tools_local/build_whatsnew.py --output ../appstore-branch/whatsnew.json --sync-gh
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import re
import subprocess
import sys

REPO = "loitq07/CrossNext-for-Sticky"
HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
DEFAULT_RELEASES_DIR = ROOT / "docs" / "releases"
DEFAULT_OUTPUT = ROOT.parent / "appstore-branch" / "whatsnew.json"

FILENAME_RE = re.compile(r"^CrossNext-Sticky-v(\d+)\.(\d+)\.(\d+)\.md$")
MAX_ITEM_CHARS = 360
MAX_ITEMS_PER_LANG = 12


def clean_markdown(text: str) -> str:
    """Strip inline Markdown formatting for plain-text e-ink rendering."""
    # Replace markdown links [label](url) -> label
    text = re.sub(r"\[([^\]]+)\]\([^)]+\)", r"\1", text)
    # Strip bold/italic/code markers
    text = re.sub(r"\*\*([^*]+)\*\*", r"\1", text)
    text = re.sub(r"__([^_]+)__", r"\1", text)
    text = re.sub(r"`([^`]+)`", r"\1", text)
    text = re.sub(r"(?<!\w)\*([^*]+)\*(?!\w)", r"\1", text)
    # Collapse internal whitespace
    text = re.sub(r"\s+", " ", text).strip()
    return text


def truncate_text(text: str, limit: int = MAX_ITEM_CHARS) -> str:
    if len(text) <= limit:
        return text
    cut = text[: limit - 3].rsplit(" ", 1)[0].rstrip(" ,;:-")
    return (cut if cut else text[: limit - 3]) + "..."


def parse_section_items(lines: list[str]) -> list[str]:
    """Extract concise bullet/paragraph items from a language section."""
    items: list[str] = []
    current: str | None = None
    in_bullets = False

    def flush() -> None:
        nonlocal current
        if current:
            cleaned = clean_markdown(current)
            if cleaned:
                items.append(truncate_text(cleaned))
        current = None

    for raw in lines:
        stripped = raw.strip()
        if not stripped or stripped == "---":
            flush()
            continue

        # Subheadings inside a language section:
        # Skip redundant "What's New in vX.Y.Z:" / "Có gì mới ở vX.Y.Z:" titles,
        # keep meaningful secondary section headings like "Sticky-specific fixes".
        if stripped.startswith("### "):
            flush()
            heading = clean_markdown(stripped[4:].rstrip(":"))
            low = heading.lower()
            if any(
                k in low
                for k in (
                    "what's new",
                    "highlights in",
                    "có gì mới",
                    "điểm mới",
                    "tính năng mới & cải tiến",
                )
            ):
                continue
            if heading:
                items.append(f"[{heading}]")
            continue

        # Bold standalone sub-header line e.g. "**Sticky-specific fixes in this beta**"
        if re.match(r"^\*\*[^*]+\*\*:?$", stripped) and not stripped.startswith("- "):
            flush()
            heading = clean_markdown(stripped.rstrip(":"))
            if heading:
                items.append(f"[{heading}]")
            continue

        # Top-level bullet
        m_top = re.match(r"^[-*]\s+(.+)$", raw)
        if m_top:
            flush()
            in_bullets = True
            current = m_top.group(1)
            continue

        # Nested sub-bullet
        m_sub = re.match(r"^\s{2,}[-*]\s+(.+)$", raw)
        if m_sub:
            sub_clean = clean_markdown(m_sub.group(1))
            if current is not None:
                # Append concise sub-detail onto current item if short enough;
                # otherwise emit as an indented sub-bullet.
                if len(clean_markdown(current)) + len(sub_clean) + 3 <= MAX_ITEM_CHARS:
                    base = current.rstrip()
                    if base.endswith(":"):
                        current = base + " " + sub_clean
                    else:
                        current = base.rstrip(".") + "; " + sub_clean
                else:
                    flush()
                    items.append(truncate_text("  - " + sub_clean))
            else:
                items.append(truncate_text("  - " + sub_clean))
            continue

        # Continuation line of a wrapped bullet or intro paragraph
        if current is not None:
            current += " " + stripped
        elif not in_bullets:
            # Intro paragraph before bullets (e.g. v2.0.0)
            cleaned = clean_markdown(stripped)
            if cleaned:
                items.append(truncate_text(cleaned))

    flush()
    if len(items) > MAX_ITEMS_PER_LANG:
        items = items[:MAX_ITEMS_PER_LANG]
    return items


def parse_release_markdown(path: Path) -> dict | None:
    m = FILENAME_RE.match(path.name)
    if not m:
        return None
    major, minor, patch = int(m.group(1)), int(m.group(2)), int(m.group(3))
    version = f"{major}.{minor}.{patch}"

    text = path.read_text(encoding="utf-8")
    lines = text.splitlines()

    title_line = next((l for l in lines if l.startswith("# ")), "")
    is_beta_title = "(beta)" in title_line.lower() or "prerelease" in title_line.lower()

    sections: dict[str, list[str]] = {"vi": [], "en": []}
    active: str | None = None

    for line in lines:
        s = line.strip()
        if s.startswith("## "):
            heading = s[3:].strip().lower()
            if heading.startswith("tiếng việt"):
                active = "vi"
            elif heading.startswith("english"):
                active = "en"
            else:
                active = None
            continue
        if active is not None:
            sections[active].append(line)

    vi_items = parse_section_items(sections["vi"])
    en_items = parse_section_items(sections["en"])
    if not vi_items and not en_items:
        return None

    return {
        "_sort": (major, minor, patch),
        "version": version,
        "prerelease": is_beta_title,
        "vi": vi_items,
        "en": en_items,
    }


def fetch_gh_release_flags() -> dict[str, dict[str, bool]]:
    """Return {version: {'prerelease': bool, 'draft': bool}} from GitHub."""
    proc = subprocess.run(
        [
            "gh",
            "release",
            "list",
            "--repo",
            REPO,
            "--limit",
            "100",
            "--json",
            "tagName,isPrerelease,isDraft",
        ],
        capture_output=True,
        text=True,
    )
    if proc.returncode != 0:
        print(f"Warning: gh release list failed ({proc.stderr.strip()}); using markdown titles", file=sys.stderr)
        return {}
    out: dict[str, dict[str, bool]] = {}
    for row in json.loads(proc.stdout):
        tag = row.get("tagName", "")
        if tag.startswith(("v", "V")):
            tag = tag[1:]
        out[tag] = {
            "prerelease": bool(row.get("isPrerelease", False)),
            "draft": bool(row.get("isDraft", False)),
        }
    return out


def build_manifest(
    releases_dir: Path,
    sync_gh: bool = False,
    mark_prerelease: set[str] | None = None,
    mark_stable: set[str] | None = None,
) -> dict:
    entries: list[dict] = []
    for path in releases_dir.glob("CrossNext-Sticky-v*.md"):
        parsed = parse_release_markdown(path)
        if parsed is not None:
            entries.append(parsed)

    gh_flags = fetch_gh_release_flags() if sync_gh else {}
    mark_prerelease = {t.lstrip("vV") for t in (mark_prerelease or set())}
    mark_stable = {t.lstrip("vV") for t in (mark_stable or set())}

    entries.sort(key=lambda e: e["_sort"], reverse=True)
    result_releases = []
    for e in entries:
        ver = e["version"]
        prerelease = e["prerelease"]
        if ver in gh_flags:
            if gh_flags[ver]["draft"]:
                continue
            prerelease = gh_flags[ver]["prerelease"]
        if ver in mark_prerelease:
            prerelease = True
        if ver in mark_stable:
            prerelease = False
        result_releases.append(
            {
                "version": ver,
                "prerelease": prerelease,
                "vi": e["vi"],
                "en": e["en"],
            }
        )

    return {"schema": 1, "releases": result_releases}


def main() -> int:
    parser = argparse.ArgumentParser(description="Generate whatsnew.json from CrossNext-Sticky release notes.")
    parser.add_argument("--releases-dir", type=Path, default=DEFAULT_RELEASES_DIR)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument("--sync-gh", action="store_true", help="Sync prerelease/draft flags from GitHub Releases")
    parser.add_argument("--mark-prerelease", action="append", default=[], help="Force version as prerelease")
    parser.add_argument("--mark-stable", action="append", default=[], help="Force version as stable")
    args = parser.parse_args()

    manifest = build_manifest(
        args.releases_dir,
        sync_gh=args.sync_gh,
        mark_prerelease=set(args.mark_prerelease),
        mark_stable=set(args.mark_stable),
    )
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    size = args.output.stat().st_size
    print(f"Wrote {args.output} ({len(manifest['releases'])} releases, {size:,} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
