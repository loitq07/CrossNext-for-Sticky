#pragma once

#include <StreamingJsonParser.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct WhatsNewReleaseEntry {
  std::string version;
  bool prerelease = false;
  std::vector<std::string> items;
};

class WhatsNewJsonParser {
 public:
  static constexpr size_t kMaxEntries = 24;
  static constexpr size_t kMaxTotalChars = 24576;

  WhatsNewJsonParser();

  WhatsNewJsonParser(const WhatsNewJsonParser&) = delete;
  WhatsNewJsonParser& operator=(const WhatsNewJsonParser&) = delete;

  void reset();
  void feed(const char* data, size_t len);

  void setVersionRange(const char* currentVersion, const char* targetVersion);
  void setIncludePrereleases(bool include);
  void setPreferVietnamese(bool preferVi);

  bool hasError() const { return parser.hasError(); }
  const std::vector<WhatsNewReleaseEntry>& getReleases() const { return releases; }
  std::string formatText() const;

  static bool parseSemver(const char* version, int& major, int& minor, int& patch, bool& isRc);
  static int compareSemver(const char* a, const char* b);

 private:
  enum class Position : uint8_t {
    ROOT,
    IN_RELEASES_ARRAY,
    IN_RELEASE_OBJECT,
    IN_LANG_ARRAY,
  };

  enum class LastKey : uint8_t {
    NONE,
    RELEASES,
    VERSION,
    PRERELEASE,
    VI,
    EN,
  };

  static void sOnKey(void* ctx, const char* key, size_t len);
  static void sOnString(void* ctx, const char* value, size_t len);
  static void sOnNumber(void* ctx, const char* value, size_t len);
  static void sOnBool(void* ctx, bool value);
  static void sOnNull(void* ctx);
  static void sOnObjectStart(void* ctx);
  static void sOnObjectEnd(void* ctx);
  static void sOnArrayStart(void* ctx);
  static void sOnArrayEnd(void* ctx);

  void resetCurrentRelease();
  void endRelease();
  bool isVersionIncluded(const std::string& version, bool prerelease) const;

  StreamingJsonParser parser;

  std::string currentVersion;
  std::string targetVersion;
  bool includePrereleases = false;
  bool preferVietnamese = false;

  Position position = Position::ROOT;
  LastKey lastKey = LastKey::NONE;
  uint8_t rootDepth = 0;
  uint8_t subDepth = 0;
  bool activeLangIsVi = false;

  std::string curVersion;
  bool curHasVersion = false;
  bool curPrerelease = false;
  std::vector<std::string> curViItems;
  std::vector<std::string> curEnItems;

  std::vector<WhatsNewReleaseEntry> releases;
  size_t totalChars = 0;
};
