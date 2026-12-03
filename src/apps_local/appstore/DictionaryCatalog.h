#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct RemoteDictFile {
  std::string name;
  std::string asset;
  uint32_t size = 0;
  uint8_t sha256[32]{};
};

struct RemoteDictLang {
  std::string code;
  std::string name;
  std::string viName;
};

struct RemoteDictEntry {
  std::string id;
  std::string folder;
  std::string name;
  std::string viName;
  std::string desc;
  std::string viDesc;
  std::string sizeStr;
  std::string subtitleEn;
  std::string subtitleVi;
  uint64_t sizeBytes = 0;
  std::vector<std::string> langs;
  std::vector<RemoteDictFile> files;
};

// Dynamic StarDict dictionary catalog backed by dictionaries.json on appstore-branch
// and cached locally at /.crosspoint/dictionaries-catalog.json.
class DictionaryCatalog {
 public:
  static constexpr const char* kManifestUrl =
      "https://raw.githubusercontent.com/loitq07/CrossNext-for-Sticky/appstore/dictionaries.json";
  static constexpr const char* kCachePath = "/.crosspoint/dictionaries-catalog.json";
  static constexpr const char* kTmpPath = "/.crosspoint/dictionaries-catalog.json.tmp";
  static constexpr int kManifestVersion = 1;

  std::string baseUrl;
  std::vector<RemoteDictLang> languages;
  std::vector<RemoteDictEntry> entries;
  bool loaded = false;
  bool fetchedFromNetwork = false;

  void clear();
  bool loadFromCache();
  bool fetchAndSave(bool isVi, std::string* errorMsg = nullptr);

  static bool matchesLang(const RemoteDictEntry& entry, const std::string& langCode);
  static bool filePresent(const RemoteDictEntry& entry, const RemoteDictFile& file);
  static bool isInstalled(const RemoteDictEntry& entry);
  static std::string installDir(const RemoteDictEntry& entry);
  static bool removeInstalled(const RemoteDictEntry& entry);
  static bool verifyFileSha256(const char* path, const uint8_t expected[32]);
  static std::string formatSize(uint64_t bytes);
};
