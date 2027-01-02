# CrossNext changes

## Sticky v2.2.18 (Beta) — 2027-01-02

- Add a Kobo-style bottom progress slider and navigation toolbar in EPUB and XTC readers (`ReaderProgressToolbar`, `ReaderToolbarUi`, `EpubReaderActivity`, `XtcReaderActivity`) with live scrub preview, `|<` / `>|` chapter jumps, starting-position marker dot, and one-tap **Back to page / percent** return.

See [Sticky v2.2.18 release notes](docs/releases/CrossNext-Sticky-v2.2.18.md).

## Sticky v2.2.17 (Beta) — 2026-12-31

- Fix highlight edit handle dragging (`ClipSelectionActivity`, `SelectionGeometry`) and drop the **Done** button from the post-highlight popup (`EpubReaderActivity`; tapping outside dismisses it).
- Show a 2-second `"Touch unlocked"` / `"Đã thoát chặn cảm ứng"` toast when exiting No Touch mode (`ActivityManager`, `main.cpp`, `SettingsActivity`, `FrontlightPanelActivity`).

See [Sticky v2.2.17 release notes](docs/releases/CrossNext-Sticky-v2.2.17.md).

## Sticky v2.2.16 — 2026-12-27

- Public release combining `v2.2.9`, `v2.2.12`, and `v2.2.14` beta features on top of `v2.2.7`.
- Add EPUB Read Aloud and standalone **TTS (LE Audio)** app using eSpeak-NG + Bluetooth LE Audio (`LC3 48 kHz`), including the `espeak_free` `.rodata` crash fix and unique play icon in Shelf.
- Add Plato-style hold-drag-lift auto-save highlights (`ClipSelectionActivity`, `EpubReaderActivity`, `MappedInputManager`, `ClippingsManager`).
- Add PSRAM anti-aliasing gray-layer fallback, reduced ghosting (8 list / 6 Home / 10 reader pages), earlier prefetch, 1.5 s idle CPU delay, and 20/22/24 pt font sizes.
- Restore **Voice Notes** in Apps with offline `.wav` recording in `/notes/` and DC-bias filtering, plus web File Transfer file/folder checkboxes.

See [Sticky v2.2.16 release notes](docs/releases/CrossNext-Sticky-v2.2.16.md).

## Sticky v1.4.11 — 2026-11-11

- Add Plugin Hub support: Settings → System → Plugins offers "Install Plugin Hub" until the Hub is on the SD card, then lists and installs community plugins from it.
- Plugin catalogs can load named lists from a remote `browse.lists_url`, and show a one-time notice before opening a list.
- `/api/status` reports `firmwareFamily`, `pluginApi` and `pluginCapabilities` so browser plugins can check compatibility.
- A plugin folder that was only partly installed (`.installing` marker) is no longer treated as a plugin.
- Fix a crash (`ESP_ERROR_CHECK` abort) when starting the hotspot while Developer Mode was still joining Wi-Fi.
- Book highlights on the sleep screen: choose the font family (including SD fonts) and text alignment.
- Bluetooth keyboard (BLE HID host) build support and Bluetooth settings updates; haptic feedback in shelf folders.

See [v1.4.11 release notes](docs/releases/CrossNext-Sticky-v1.4.11.md).

## Sticky v1.4.10 — 2026-11-10

- Fix overlapping diacritics on Jersey 25: stacked circumflex/breve and tone marks (sắc, huyền, hỏi, ngã) with clear 1px spacing.
- Full Vietnamese diacritics support across all UI fonts (Jersey 25, Noto Sans, Noto Serif, Classic) preventing font mismatch and ugly fallbacks.
- Implement robust system fallback font (`kSystemFallbackFontId`) in `ToyboxFonts.cpp`.
- Restore standard power button behavior (`shortPwrBtn`) and fix Bookshelf theme opening games drawer when drawer is closed.

See [v1.4.10 release notes](docs/releases/CrossNext-Sticky-v1.4.10.md).

## Sticky v1.4.9 — 2026-11-10

- Integrate Baemin Daniel Bold font family (`baemin_10`, `baemin_12`, `baemin_14`, `baemin_18`) with full Vietnamese diacritics.
- Match authentic CrossNext numeral design with Baemin Daniel numerals for reading stats, clocks, and counters.
- Expand battery percentage box from 58px to 76px, preventing 100% truncation.
- Preserve natural mixed-case subtitles in Settings and Quotes lists.
- Smart Home badge fallback ("TIẾP TỤC") preventing truncation dots.
- Configure exact bezel insets for Seeed reTerminal Sticky.
- Touch gesture enhancements for Shelf and Reading Tools.

See [v1.4.9 release notes](docs/releases/CrossNext-Sticky-v1.4.9.md).

## Sticky v1.4.8 — 2026-11-09

- Add Book highlights as a sleep screen, showing a saved passage, book title and author.
- Rotate highlights during deep sleep every 1–240 minutes (default 5); 0 disables rotation.
- Reuse the latest 512 complete saved quote records and honor hidden quotes.
- Avoid immediate repeats and skip empty, incomplete and bookmark records.
- Keep book/app resume state and the frontlight unchanged during scheduled changes;
  skip Bluetooth keyboard reconnection on unattended wakes.
- Add English, Spanish and Vietnamese labels and an empty-collection hint.

See [v1.4.8 release notes](docs/releases/CrossNext-Sticky-v1.4.8.md).

## CrossNext v1.1.0 — 2026-10-25

- Add PET: three companions, reading-based growth, care, four minigames,
  240 decorations and 50 progressively discovered memory types.
- Refresh the album and accessory previews; allow removing furnishings while
  keeping ownership. Fit English/Spanish stage names on one line.
- Store The Intercept artwork on microSD. PET and The Intercept show the same
  missing-content installation guidance as Reading Quest.
- Integrate reader startup/prefetch, EPUB event caching, batched page/index writes,
  idle deadlines, glyph drawing and Home return fixes. No device speed or battery
  figures are claimed without physical measurements.
- Review PET's English/Spanish wording and update the bilingual README with
  the maintainer's PET illustration.
- Prepare X4 Pro application, factory and OTA release files with version 1.1.0.

See [release notes](docs/releases/CrossNext-v1.1.0.md).

## Local release candidate — 2026-10-21

- Replace Words' Anki shortcut and small gear with a full-width Settings bar;
  Anki importing remains in the dedicated Flashcards app.
- Remove the redundant divider before Words' labeled example sentence.
- Prepare high-resolution Anki images at import; open that store and allocate its
  4 KiB read band only after Zoom plus. Normal cards keep their small preview.
- Use the same built-in Latin fonts in Words and Flashcards. Question-side Words
  cards show only the term; answers retain bold Word/Definition/Example labels.
- Smart sizing probes one page before reducing, keeps a readable 12 pt floor for
  ordinary long text and paginates; manual 10 pt and oversized-word fallback remain.
- Queue Counter taps and button presses while rendering, and merge their updates.
- Toggle Calendar, Clock and Anki image rotation between two positions.
- Bold quote title/author metadata; buffer quote scanning and reuse its index.
- Reuse Notes/Tasks page starts, debounce Pomodoro interaction saves, and accelerate
  Habits checksums without changing its verified two-slot persistence.
- Reading Quest resources use a verified index and per-image checksums instead of
  reading the entire artwork pack at startup; history scanning reads eight records
  per SD operation. Install the updated Resources ZIP for the artwork improvement.
- Reserve margins above/below Wallpapers pagination and retain swipes/buttons.
- Build and package this delivery for Xteink X4 Pro only.

- Add separate question/word and content text sizes (10, 12, 14, 16, 18 pt)
  to Flashcards and Words, with Smart sizing enabled by default.
- Label vocabulary word, definition and example clearly, retain full pagination,
  and reuse page positions instead of measuring the complete entry on every turn.
- Make Pomodoro's physical button toggle Start/Pause and simplify timeline arrows.
- Keep Library cover generation off the input path and merge pending selection
  changes before presenting the final cursor position.
- Prepare CrossNext source, device and microSD packages and a populated simulator.

See [the fork summary and upstream credits](docs/crossnext-changes.md) for the
inherited CrossPoint/CrossPlay foundation and other local interface changes.
This candidate still requires physical-device verification before public release.
