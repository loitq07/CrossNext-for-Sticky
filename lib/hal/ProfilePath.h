#pragma once

#include <cstddef>
#include <cstring>
#include <string_view>

namespace profilepath {

inline constexpr size_t kMaxProfileIdLen = 16;

namespace detail {
inline char g_activeProfile[kMaxProfileIdLen + 1] = {};

inline bool isDigit(char c) { return c >= '0' && c <= '9'; }

inline bool isBookCacheLeafPerProfile(std::string_view leaf) {
  return leaf == "progress.bin" || leaf == "progress.bin.tmp" || leaf == "text.0.bin" || leaf == "text.1.bin" ||
         leaf == "text.0.bin.tmp" || leaf == "text.1.bin.tmp";
}

inline bool isSharedBookCacheSubpath(std::string_view sub) {
  const size_t prefix = sub.starts_with("epub_") ? 5 : sub.starts_with("xtc_") ? 4 : 0;
  if (!prefix || sub.size() <= prefix) return false;
  size_t pos = prefix;
  while (pos < sub.size() && isDigit(sub[pos])) ++pos;
  if (pos == prefix) return false;
  if (pos == sub.size()) return true;  // Directory "/.crosspoint/epub_<id>" itself is shared.
  if (sub[pos] != '/') return false;
  const std::string_view leaf = sub.substr(pos + 1);
  if (leaf.empty()) return true;
  return !isBookCacheLeafPerProfile(leaf);
}

inline bool isSharedCrosspointSubpath(std::string_view sub) {
  if (sub == "profiles" || sub.starts_with("profiles/")) return true;
  if (sub == "profiles.json" || sub == "profiles.json.tmp" || sub == "profiles.json.bak") return true;
  if (sub == "wifi.json" || sub == "wifi.json.tmp" || sub == "wifi.json.bak") return true;
  if (sub == "plugins" || sub.starts_with("plugins/")) return true;
  if (sub == "wikipedia" || sub.starts_with("wikipedia/")) return true;
  if (sub == "library.idx" || sub == "library.new" || sub == "library.bak" || sub == "library.stage" ||
      sub == "library.dirty") {
    return true;
  }
  if (sub.starts_with("library-grid-") && sub.ends_with(".pack")) return true;
  if (sub == "dictionaries-catalog.json" || sub == "dictionaries-catalog.json.tmp") return true;
  if (sub == "modules-prompted.txt") return true;
  if (sub.find('/') == std::string_view::npos && sub.ends_with(".abi")) return true;
  if (isSharedBookCacheSubpath(sub)) return true;
  return false;
}

inline bool formatPrefixed(const char* id, std::string_view suffix, char* out, size_t outSize) {
  static constexpr std::string_view kRoot = "/.crosspoint/profiles/";
  const size_t idLen = std::strlen(id);
  const size_t slashLen = suffix.empty() ? 0 : 1;
  const size_t total = kRoot.size() + idLen + slashLen + suffix.size();
  if (total + 1 > outSize) return false;
  char* p = out;
  std::memcpy(p, kRoot.data(), kRoot.size());
  p += kRoot.size();
  std::memcpy(p, id, idLen);
  p += idLen;
  if (!suffix.empty()) {
    *p++ = '/';
    std::memcpy(p, suffix.data(), suffix.size());
    p += suffix.size();
  }
  *p = '\0';
  return true;
}
}  // namespace detail

inline bool isValidId(std::string_view id) {
  if (id.empty() || id.size() > kMaxProfileIdLen) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
    if (!ok) return false;
  }
  return true;
}

inline void setActiveProfile(const char* id) {
  if (!id || id[0] == '\0' || std::strcmp(id, "default") == 0 || !isValidId(id)) {
    detail::g_activeProfile[0] = '\0';
    return;
  }
  const size_t len = std::strlen(id);
  std::memcpy(detail::g_activeProfile, id, len);
  detail::g_activeProfile[len] = '\0';
}

inline const char* activeProfile() {
  return detail::g_activeProfile[0] ? detail::g_activeProfile : "default";
}

inline bool isActive() { return detail::g_activeProfile[0] != '\0'; }

/**
 * Resolve a logical SD path into the active profile's physical path if it
 * belongs to per-profile state. Returns true and writes into `out` when mapped;
 * returns false when the logical path should be used unchanged (either default
 * profile is active, or the path is shared across all profiles).
 */
inline bool resolve(const char* logicalPath, char* out, size_t outSize) {
  if (!isActive() || !logicalPath || logicalPath[0] != '/' || !out || outSize == 0) return false;

  std::string_view path(logicalPath);
  while (path.size() > 1 && path[1] == '/') path.remove_prefix(1);

  if (path == "/notes" || path.starts_with("/notes/")) {
    return detail::formatPrefixed(detail::g_activeProfile, path.substr(1), out, outSize);
  }

  if (path == "/.crosspoint") {
    return detail::formatPrefixed(detail::g_activeProfile, {}, out, outSize);
  }

  constexpr std::string_view kCrosspointSlash = "/.crosspoint/";
  if (!path.starts_with(kCrosspointSlash)) return false;

  std::string_view sub = path.substr(kCrosspointSlash.size());
  while (!sub.empty() && sub.front() == '/') sub.remove_prefix(1);
  if (sub.empty()) {
    return detail::formatPrefixed(detail::g_activeProfile, {}, out, outSize);
  }

  if (detail::isSharedCrosspointSubpath(sub)) return false;
  return detail::formatPrefixed(detail::g_activeProfile, sub, out, outSize);
}

}  // namespace profilepath
