#include "WhatsNewJsonParser.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

WhatsNewJsonParser::WhatsNewJsonParser()
    : parser(JsonCallbacks{this, sOnKey, sOnString, sOnNumber, sOnBool, sOnNull, sOnObjectStart, sOnObjectEnd,
                           sOnArrayStart, sOnArrayEnd}) {
  reset();
}

void WhatsNewJsonParser::reset() {
  parser.reset();
  position = Position::ROOT;
  lastKey = LastKey::NONE;
  rootDepth = 0;
  subDepth = 0;
  activeLangIsVi = false;
  resetCurrentRelease();
  releases.clear();
  totalChars = 0;
}

void WhatsNewJsonParser::setVersionRange(const char* currentVer, const char* targetVer) {
  currentVersion = currentVer ? currentVer : "";
  targetVersion = targetVer ? targetVer : "";
}

void WhatsNewJsonParser::setIncludePrereleases(bool include) { includePrereleases = include; }

void WhatsNewJsonParser::setPreferVietnamese(bool preferVi) { preferVietnamese = preferVi; }

void WhatsNewJsonParser::feed(const char* data, size_t len) { parser.feed(data, len); }

bool WhatsNewJsonParser::parseSemver(const char* version, int& major, int& minor, int& patch, bool& isRc) {
  if (!version) return false;
  if (version[0] == 'v' || version[0] == 'V') ++version;
  major = minor = patch = 0;
  isRc = false;
  if (std::sscanf(version, "%d.%d.%d", &major, &minor, &patch) != 3) {
    return false;
  }
  isRc = std::strstr(version, "-rc") != nullptr;
  return true;
}

int WhatsNewJsonParser::compareSemver(const char* a, const char* b) {
  int aMaj = 0, aMin = 0, aPat = 0;
  int bMaj = 0, bMin = 0, bPat = 0;
  bool aRc = false, bRc = false;
  const bool aOk = parseSemver(a, aMaj, aMin, aPat, aRc);
  const bool bOk = parseSemver(b, bMaj, bMin, bPat, bRc);
  if (!aOk && !bOk) return 0;
  if (!aOk) return -1;
  if (!bOk) return 1;
  if (aMaj != bMaj) return aMaj < bMaj ? -1 : 1;
  if (aMin != bMin) return aMin < bMin ? -1 : 1;
  if (aPat != bPat) return aPat < bPat ? -1 : 1;
  if (aRc != bRc) return aRc ? -1 : 1;
  return 0;
}

bool WhatsNewJsonParser::isVersionIncluded(const std::string& version, bool prerelease) const {
  int maj = 0, min = 0, pat = 0;
  bool rc = false;
  if (!parseSemver(version.c_str(), maj, min, pat, rc)) return false;

  if (!currentVersion.empty() && compareSemver(version.c_str(), currentVersion.c_str()) <= 0) {
    return false;
  }
  if (!targetVersion.empty() && compareSemver(version.c_str(), targetVersion.c_str()) > 0) {
    return false;
  }

  const bool isTarget = !targetVersion.empty() && compareSemver(version.c_str(), targetVersion.c_str()) == 0;
  if (prerelease && !includePrereleases && !isTarget) {
    return false;
  }
  return true;
}

void WhatsNewJsonParser::resetCurrentRelease() {
  curVersion.clear();
  curHasVersion = false;
  curPrerelease = false;
  curViItems.clear();
  curEnItems.clear();
}

void WhatsNewJsonParser::endRelease() {
  if (curHasVersion && releases.size() < kMaxEntries && totalChars < kMaxTotalChars &&
      isVersionIncluded(curVersion, curPrerelease)) {
    std::vector<std::string>& chosen =
        preferVietnamese ? (curViItems.empty() ? curEnItems : curViItems)
                         : (curEnItems.empty() ? curViItems : curEnItems);
    if (!chosen.empty()) {
      WhatsNewReleaseEntry entry;
      entry.version = std::move(curVersion);
      if (!entry.version.empty() && (entry.version[0] == 'v' || entry.version[0] == 'V')) {
        entry.version.erase(0, 1);
      }
      entry.prerelease = curPrerelease;
      totalChars += entry.version.size() + 16;
      for (auto& item : chosen) {
        if (totalChars >= kMaxTotalChars) break;
        totalChars += item.size() + 4;
        entry.items.push_back(std::move(item));
      }
      if (!entry.items.empty()) {
        releases.push_back(std::move(entry));
      }
    }
  }
  resetCurrentRelease();
}

std::string WhatsNewJsonParser::formatText() const {
  if (releases.empty()) return {};

  std::vector<const WhatsNewReleaseEntry*> ordered;
  ordered.reserve(releases.size());
  for (const auto& r : releases) ordered.push_back(&r);
  std::sort(ordered.begin(), ordered.end(), [](const WhatsNewReleaseEntry* a, const WhatsNewReleaseEntry* b) {
    return compareSemver(a->version.c_str(), b->version.c_str()) > 0;
  });

  std::string out;
  for (size_t i = 0; i < ordered.size(); ++i) {
    const auto* r = ordered[i];
    if (i > 0) out += "\n";
    out += "v";
    out += r->version;
    if (r->prerelease) out += " (Beta)";
    out += "\n";
    for (const auto& item : r->items) {
      if (item.rfind("  - ", 0) == 0) {
        out += item;
      } else {
        out += "- ";
        out += item;
      }
      out += "\n";
    }
  }
  return out;
}

void WhatsNewJsonParser::sOnKey(void* ctx, const char* key, size_t len) {
  auto* self = static_cast<WhatsNewJsonParser*>(ctx);

  switch (self->position) {
    case Position::ROOT:
      if (self->rootDepth == 1) {
        if (len == 8 && std::memcmp(key, "releases", 8) == 0) {
          self->lastKey = LastKey::RELEASES;
        } else {
          self->lastKey = LastKey::NONE;
        }
      }
      break;
    case Position::IN_RELEASE_OBJECT:
      if (self->subDepth == 0) {
        if (len == 7 && std::memcmp(key, "version", 7) == 0) {
          self->lastKey = LastKey::VERSION;
        } else if (len == 10 && std::memcmp(key, "prerelease", 10) == 0) {
          self->lastKey = LastKey::PRERELEASE;
        } else if (len == 2 && std::memcmp(key, "vi", 2) == 0) {
          self->lastKey = LastKey::VI;
        } else if (len == 2 && std::memcmp(key, "en", 2) == 0) {
          self->lastKey = LastKey::EN;
        } else {
          self->lastKey = LastKey::NONE;
        }
      }
      break;
    default:
      self->lastKey = LastKey::NONE;
      break;
  }
}

void WhatsNewJsonParser::sOnString(void* ctx, const char* value, size_t len) {
  auto* self = static_cast<WhatsNewJsonParser*>(ctx);

  if (self->position == Position::IN_RELEASE_OBJECT && self->subDepth == 0 && self->lastKey == LastKey::VERSION) {
    self->curVersion.assign(value, len);
    self->curHasVersion = !self->curVersion.empty();
  } else if (self->position == Position::IN_LANG_ARRAY && self->subDepth == 0 && len > 0) {
    // Drop non-matching releases early when version/prerelease appeared before vi/en.
    const bool canSkipEarly =
        self->curHasVersion && !self->isVersionIncluded(self->curVersion, self->curPrerelease);
    const bool skipFallbackLang =
        (self->preferVietnamese && !self->activeLangIsVi && !self->curViItems.empty()) ||
        (!self->preferVietnamese && self->activeLangIsVi && !self->curEnItems.empty());
    if (!canSkipEarly && !skipFallbackLang) {
      auto& targetVec = self->activeLangIsVi ? self->curViItems : self->curEnItems;
      targetVec.emplace_back(value, len);
    }
  }
  self->lastKey = LastKey::NONE;
}

void WhatsNewJsonParser::sOnNumber(void* ctx, const char*, size_t) {
  static_cast<WhatsNewJsonParser*>(ctx)->lastKey = LastKey::NONE;
}

void WhatsNewJsonParser::sOnBool(void* ctx, bool value) {
  auto* self = static_cast<WhatsNewJsonParser*>(ctx);
  if (self->position == Position::IN_RELEASE_OBJECT && self->subDepth == 0 && self->lastKey == LastKey::PRERELEASE) {
    self->curPrerelease = value;
  }
  self->lastKey = LastKey::NONE;
}

void WhatsNewJsonParser::sOnNull(void* ctx) { static_cast<WhatsNewJsonParser*>(ctx)->lastKey = LastKey::NONE; }

void WhatsNewJsonParser::sOnObjectStart(void* ctx) {
  auto* self = static_cast<WhatsNewJsonParser*>(ctx);

  switch (self->position) {
    case Position::ROOT:
      self->rootDepth++;
      break;
    case Position::IN_RELEASES_ARRAY:
      self->position = Position::IN_RELEASE_OBJECT;
      self->subDepth = 0;
      self->resetCurrentRelease();
      break;
    case Position::IN_RELEASE_OBJECT:
    case Position::IN_LANG_ARRAY:
      self->subDepth++;
      break;
  }
  self->lastKey = LastKey::NONE;
}

void WhatsNewJsonParser::sOnObjectEnd(void* ctx) {
  auto* self = static_cast<WhatsNewJsonParser*>(ctx);

  switch (self->position) {
    case Position::ROOT:
      if (self->rootDepth > 0) self->rootDepth--;
      break;
    case Position::IN_RELEASES_ARRAY:
      break;
    case Position::IN_RELEASE_OBJECT:
      if (self->subDepth > 0) {
        self->subDepth--;
      } else {
        self->endRelease();
        self->position = Position::IN_RELEASES_ARRAY;
      }
      break;
    case Position::IN_LANG_ARRAY:
      if (self->subDepth > 0) self->subDepth--;
      break;
  }
  self->lastKey = LastKey::NONE;
}

void WhatsNewJsonParser::sOnArrayStart(void* ctx) {
  auto* self = static_cast<WhatsNewJsonParser*>(ctx);

  switch (self->position) {
    case Position::ROOT:
      if (self->rootDepth == 1 && self->lastKey == LastKey::RELEASES) {
        self->position = Position::IN_RELEASES_ARRAY;
      } else {
        self->rootDepth++;
      }
      break;
    case Position::IN_RELEASES_ARRAY:
      self->subDepth++;
      break;
    case Position::IN_RELEASE_OBJECT:
      if (self->subDepth == 0 && (self->lastKey == LastKey::VI || self->lastKey == LastKey::EN)) {
        self->position = Position::IN_LANG_ARRAY;
        self->activeLangIsVi = (self->lastKey == LastKey::VI);
      } else {
        self->subDepth++;
      }
      break;
    case Position::IN_LANG_ARRAY:
      self->subDepth++;
      break;
  }
  self->lastKey = LastKey::NONE;
}

void WhatsNewJsonParser::sOnArrayEnd(void* ctx) {
  auto* self = static_cast<WhatsNewJsonParser*>(ctx);

  switch (self->position) {
    case Position::ROOT:
      if (self->rootDepth > 0) self->rootDepth--;
      break;
    case Position::IN_RELEASES_ARRAY:
      if (self->subDepth > 0) {
        self->subDepth--;
      } else {
        self->position = Position::ROOT;
      }
      break;
    case Position::IN_RELEASE_OBJECT:
      if (self->subDepth > 0) self->subDepth--;
      break;
    case Position::IN_LANG_ARRAY:
      if (self->subDepth > 0) {
        self->subDepth--;
      } else {
        self->position = Position::IN_RELEASE_OBJECT;
      }
      break;
  }
  self->lastKey = LastKey::NONE;
}
