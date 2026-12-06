#include <cstdio>
#include <cstring>
#include <string>

#include "ProfilePath.h"
#include "apps_local/profiles/ProfileCore.h"

namespace {
int checks = 0;
int failures = 0;

void check(bool ok, const char* msg) {
  ++checks;
  if (!ok) {
    ++failures;
    std::printf("FAIL: %s\n", msg);
  }
}

std::string resolvePath(const char* path) {
  char buf[512];
  if (profilepath::resolve(path, buf, sizeof(buf))) return buf;
  return path;
}
}  // namespace

int main() {
  // 1. Default profile leaves every path unmapped.
  profilepath::setActiveProfile("default");
  check(!profilepath::isActive(), "default profile is unmapped");
  check(resolvePath("/.crosspoint/settings.json") == "/.crosspoint/settings.json",
        "default profile keeps settings at root");
  check(resolvePath("/notes/todo.md") == "/notes/todo.md", "default profile keeps notes at root");

  // 2. Non-default profile maps personal data and isolates notes & per-book progress.
  profilepath::setActiveProfile("p2");
  check(profilepath::isActive(), "p2 activates path virtualization");
  check(resolvePath("/.crosspoint") == "/.crosspoint/profiles/p2", "/.crosspoint maps to profile dir");
  check(resolvePath("/.crosspoint/settings.json") == "/.crosspoint/profiles/p2/settings.json",
        "settings.json maps to p2");
  check(resolvePath("//.crosspoint/state.json") == "/.crosspoint/profiles/p2/state.json",
        "duplicate leading slash cannot bypass mapping");
  check(resolvePath("/.crosspoint/vocabulary/words/abc.dat") == "/.crosspoint/profiles/p2/vocabulary/words/abc.dat",
        "vocabulary maps to p2");
  check(resolvePath("/.crosspoint/reading-history/sessions.bin") ==
            "/.crosspoint/profiles/p2/reading-history/sessions.bin",
        "reading history maps to p2");
  check(resolvePath("/notes") == "/.crosspoint/profiles/p2/notes", "/notes maps to p2/notes");
  check(resolvePath("/notes/Diary.md") == "/.crosspoint/profiles/p2/notes/Diary.md", "note file maps to p2/notes");
  check(resolvePath("/.crosspoint/epub_12345/progress.bin") ==
            "/.crosspoint/profiles/p2/epub_12345/progress.bin",
        "epub progress maps to p2");
  check(resolvePath("/.crosspoint/xtc_987/progress.bin.tmp") ==
            "/.crosspoint/profiles/p2/xtc_987/progress.bin.tmp",
        "xtc temp progress maps to p2");
  check(resolvePath("/.crosspoint/epub_12345/text.0.bin") ==
            "/.crosspoint/profiles/p2/epub_12345/text.0.bin",
        "per-book text preferences map to p2");

  // 3. Shared resources remain at physical root even when p2 is active.
  check(resolvePath("/Books/novel.epub") == "/Books/novel.epub", "books stay shared");
  check(resolvePath("/games/chess.elf") == "/games/chess.elf", "games stay shared");
  check(resolvePath("/FLASHCARDS/deck.apkg") == "/FLASHCARDS/deck.apkg", "source flashcard decks stay shared");
  check(resolvePath("/.crosspoint/wifi.json") == "/.crosspoint/wifi.json", "wifi credentials stay shared");
  check(resolvePath("/.crosspoint/profiles.json") == "/.crosspoint/profiles.json", "profiles registry stays shared");
  check(resolvePath("/.crosspoint/profiles/p2/settings.json") == "/.crosspoint/profiles/p2/settings.json",
        "physical profile path is not double-prefixed");
  check(resolvePath("/.crosspoint/plugins/hub/device.json") == "/.crosspoint/plugins/hub/device.json",
        "installed plugins stay shared");
  check(resolvePath("/.crosspoint/library.idx") == "/.crosspoint/library.idx", "library index stays shared");
  check(resolvePath("/.crosspoint/epub_12345/sections/0.bin") == "/.crosspoint/epub_12345/sections/0.bin",
        "epub rendered sections stay shared");
  check(resolvePath("/.crosspoint/epub_12345/thumb_120.bmp") == "/.crosspoint/epub_12345/thumb_120.bmp",
        "epub cover thumbnails stay shared");

  // 4. ProfileCore PIN hashing & verification & name sanitization.
  check(profiles::isValidPin("0429"), "4 digits is valid PIN");
  check(!profiles::isValidPin("123"), "3 digits rejected");
  check(!profiles::isValidPin("12a4"), "non-digit rejected");

  profiles::ProfileEntry entry;
  std::snprintf(entry.id, sizeof(entry.id), "%s", "p2");
  std::snprintf(entry.name, sizeof(entry.name), "%s", "Alice");
  check(!entry.hasPin(), "new profile has no PIN initially");
  check(profiles::verifyPin(entry, ""), "empty PIN verifies when no PIN is set");

  profiles::setPin(entry, "2580", 0x123456789abcdef0ULL);
  check(entry.hasPin(), "setPin populates hash");
  check(profiles::verifyPin(entry, "2580"), "correct PIN verifies");
  check(!profiles::verifyPin(entry, "2581"), "wrong PIN rejected");
  check(!profiles::verifyPin(entry, ""), "empty PIN rejected when locked");

  profiles::setPin(entry, "", 0);
  check(!entry.hasPin(), "clearing PIN removes hash");

  char nameBuf[profiles::kMaxNameLen + 1];
  check(profiles::sanitizeName("  Minh Anh  ", nameBuf, sizeof(nameBuf)) && std::strcmp(nameBuf, "Minh Anh") == 0,
        "sanitizeName trims spaces");
  check(!profiles::sanitizeName("   \t ", nameBuf, sizeof(nameBuf)), "blank name rejected");

  profiles::ProfileRegistry reg;
  profiles::ensureDefault(reg);
  check(reg.profiles.size() == 1 && std::strcmp(reg.activeId, "default") == 0, "ensureDefault seeds default profile");
  check(profiles::nextProfileId(reg) == "p2", "first extra profile id is p2");

  std::printf("profiles: %d checks, %d failed\n", checks, failures);
  return failures ? 1 : 0;
}
