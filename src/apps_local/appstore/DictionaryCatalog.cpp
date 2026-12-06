#include "DictionaryCatalog.h"

#include <ArduinoJson.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>
#include <WiFi.h>
#include <mbedtls/sha256.h>

#include <cstdio>
#include <cstring>

#include "../../network/HttpDownloader.h"

namespace {

constexpr const char* TAG = "DictCat";

bool isValidFolderName(const char* name) {
  if (!name || name[0] == '\0' || name[0] == '.') return false;
  if (std::strlen(name) > 31) return false;
  return std::strpbrk(name, "/\\") == nullptr;
}

bool isValidFileName(const char* name) {
  if (!name || name[0] == '\0' || name[0] == '.') return false;
  if (std::strcmp(name, "..") == 0) return false;
  return std::strpbrk(name, "/\\") == nullptr;
}

int hexNibble(const char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

bool parseSha256Hex(const char* hex, uint8_t out[32]) {
  if (!hex || std::strlen(hex) != 64) return false;
  for (int i = 0; i < 32; ++i) {
    const int hi = hexNibble(hex[i * 2]);
    const int lo = hexNibble(hex[i * 2 + 1]);
    if (hi < 0 || lo < 0) return false;
    out[i] = static_cast<uint8_t>((hi << 4) | lo);
  }
  return true;
}

std::string buildSubtitle(const std::string& desc, const std::string& sizeStr) {
  if (desc.empty()) return sizeStr;
  return sizeStr + " - " + desc;
}

bool parseManifestFile(const char* path, std::string& baseUrlOut, std::vector<RemoteDictLang>& langsOut,
                       std::vector<RemoteDictEntry>& entriesOut) {
  HalFile file;
  if (!Storage.openFileForRead(TAG, path, file)) return false;

  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, file);
  file.close();
  if (err) {
    LOG_ERR(TAG, "JSON parse error in %s: %s", path, err.c_str());
    return false;
  }

  const int version = doc["version"] | 0;
  if (version != DictionaryCatalog::kManifestVersion) {
    LOG_ERR(TAG, "Unsupported dictionary manifest version %d", version);
    return false;
  }

  const char* base = doc["baseUrl"] | "";
  if (base[0] == '\0') return false;

  std::vector<RemoteDictLang> parsedLangs;
  JsonArray langsArr = doc["languages"].as<JsonArray>();
  if (!langsArr.isNull()) {
    parsedLangs.reserve(langsArr.size());
    for (JsonObject lObj : langsArr) {
      const char* code = lObj["code"] | "";
      const char* name = lObj["name"] | "";
      if (code[0] == '\0' || name[0] == '\0') continue;
      RemoteDictLang lang;
      lang.code = code;
      lang.name = name;
      lang.viName = lObj["viName"] | name;
      parsedLangs.push_back(std::move(lang));
    }
  }

  JsonArray arr = doc["dictionaries"].as<JsonArray>();
  if (arr.isNull()) return false;

  std::vector<RemoteDictEntry> parsed;
  parsed.reserve(arr.size());

  for (JsonObject obj : arr) {
    const char* folder = obj["folder"] | "";
    if (!isValidFolderName(folder)) continue;

    JsonArray filesArr = obj["files"].as<JsonArray>();
    if (filesArr.isNull() || filesArr.size() == 0) continue;

    RemoteDictEntry entry;
    entry.id = obj["id"] | folder;
    entry.folder = folder;
    entry.name = obj["name"] | folder;
    entry.viName = obj["viName"] | entry.name.c_str();
    entry.desc = obj["desc"] | "";
    entry.viDesc = obj["viDesc"] | entry.desc.c_str();
    entry.sizeBytes = obj["size"] | static_cast<uint64_t>(0);

    JsonArray entryLangs = obj["langs"].as<JsonArray>();
    if (!entryLangs.isNull()) {
      entry.langs.reserve(entryLangs.size());
      for (JsonVariant lv : entryLangs) {
        const char* lc = lv.as<const char*>();
        if (lc && lc[0] != '\0') entry.langs.emplace_back(lc);
      }
    }

    bool validFiles = true;
    uint64_t computedTotal = 0;
    entry.files.reserve(filesArr.size());
    for (JsonObject fObj : filesArr) {
      const char* fname = fObj["name"] | "";
      const char* asset = fObj["asset"] | "";
      const uint32_t fsize = fObj["size"] | 0u;
      const char* sha = fObj["sha256"] | "";
      if (!isValidFileName(fname) || asset[0] == '\0' || fsize == 0) {
        validFiles = false;
        break;
      }
      RemoteDictFile rf;
      rf.name = fname;
      rf.asset = asset;
      rf.size = fsize;
      if (!parseSha256Hex(sha, rf.sha256)) {
        validFiles = false;
        break;
      }
      computedTotal += fsize;
      entry.files.push_back(std::move(rf));
    }
    if (!validFiles || entry.files.empty()) continue;
    if (entry.sizeBytes == 0) entry.sizeBytes = computedTotal;
    entry.subtitleEn = buildSubtitle(entry.desc, DictionaryCatalog::formatSize(entry.sizeBytes));
    entry.subtitleVi = buildSubtitle(entry.viDesc, DictionaryCatalog::formatSize(entry.sizeBytes));
    parsed.push_back(std::move(entry));
  }

  baseUrlOut = base;
  langsOut = std::move(parsedLangs);
  entriesOut = std::move(parsed);
  return true;
}

std::string resolveExistingDir(const RemoteDictEntry& entry) {
  const std::string visible = "/dictionaries/" + entry.folder;
  if (Storage.exists(visible.c_str())) return visible;
  const std::string hidden = "/.dictionaries/" + entry.folder;
  if (Storage.exists(hidden.c_str())) return hidden;
  return visible;
}

}  // namespace

void DictionaryCatalog::clear() {
  baseUrl.clear();
  languages.clear();
  entries.clear();
  loaded = false;
  fetchedFromNetwork = false;
}

bool DictionaryCatalog::loadFromCache() {
  if (!Storage.exists(kCachePath)) return false;
  std::string parsedBase;
  std::vector<RemoteDictLang> parsedLangs;
  std::vector<RemoteDictEntry> parsedEntries;
  if (!parseManifestFile(kCachePath, parsedBase, parsedLangs, parsedEntries)) return false;
  baseUrl = std::move(parsedBase);
  languages = std::move(parsedLangs);
  entries = std::move(parsedEntries);
  loaded = true;
  return true;
}

bool DictionaryCatalog::fetchAndSave(const bool isViFallback, std::string* errorMsg) {
  auto pick = [isViFallback](StrId id, const char* viText) -> const char* {
    return isViFallback ? viText : I18N.get(id);
  };
  if (WiFi.status() != WL_CONNECTED) {
    if (errorMsg) *errorMsg = pick(StrId::STR_DICT_ERR_NO_WIFI, "Chưa kết nối Wi-Fi.");
    return false;
  }
  if (ESP.getFreeHeap() < HttpDownloader::MIN_TLS_FREE_HEAP ||
      ESP.getMaxAllocHeap() < HttpDownloader::MIN_TLS_MAX_ALLOC) {
    if (errorMsg) {
      *errorMsg = pick(StrId::STR_APPSTORE_LOW_MEMORY_TLS,
                       "Thiết bị thiếu RAM để tải danh sách. Vui lòng thử lại.");
    }
    return false;
  }

  Storage.ensureDirectoryExists("/.crosspoint");
  Storage.remove(kTmpPath);
  const HttpDownloader::DownloadError err = HttpDownloader::downloadToFile(kManifestUrl, kTmpPath, nullptr);
  if (err != HttpDownloader::OK) {
    Storage.remove(kTmpPath);
    if (errorMsg) {
      *errorMsg = pick(StrId::STR_DICT_ERR_LOAD_FAILED,
                       "Không tải được danh sách từ điển. Kiểm tra Wi-Fi rồi thử lại.");
    }
    return false;
  }

  std::string parsedBase;
  std::vector<RemoteDictLang> parsedLangs;
  std::vector<RemoteDictEntry> parsedEntries;
  if (!parseManifestFile(kTmpPath, parsedBase, parsedLangs, parsedEntries)) {
    Storage.remove(kTmpPath);
    if (errorMsg) {
      *errorMsg = pick(StrId::STR_DICT_ERR_INVALID_FORMAT, "Danh sách từ điển không hợp lệ.");
    }
    return false;
  }

  Storage.replaceFile(kTmpPath, kCachePath);
  baseUrl = std::move(parsedBase);
  languages = std::move(parsedLangs);
  entries = std::move(parsedEntries);
  loaded = true;
  fetchedFromNetwork = true;
  return true;
}

bool DictionaryCatalog::matchesLang(const RemoteDictEntry& entry, const std::string& langCode) {
  if (langCode.empty()) return true;
  for (const auto& lc : entry.langs) {
    if (lc == langCode) return true;
  }
  return false;
}

std::string DictionaryCatalog::installDir(const RemoteDictEntry& entry) { return "/dictionaries/" + entry.folder; }

bool DictionaryCatalog::filePresent(const RemoteDictEntry& entry, const RemoteDictFile& file) {
  const std::string dir = resolveExistingDir(entry);
  const std::string path = dir + "/" + file.name;
  HalFile f;
  if (!Storage.exists(path.c_str()) || !Storage.openFileForRead(TAG, path.c_str(), f)) return false;
  return f.fileSize64() == file.size;
}

bool DictionaryCatalog::isInstalled(const RemoteDictEntry& entry) {
  if (entry.files.empty()) return false;
  for (const auto& file : entry.files) {
    if (!filePresent(entry, file)) return false;
  }
  return true;
}

bool DictionaryCatalog::removeInstalled(const RemoteDictEntry& entry) {
  bool removed = false;
  const std::string visible = "/dictionaries/" + entry.folder;
  if (Storage.exists(visible.c_str())) removed |= Storage.removeDir(visible.c_str());
  const std::string hidden = "/.dictionaries/" + entry.folder;
  if (Storage.exists(hidden.c_str())) removed |= Storage.removeDir(hidden.c_str());
  return removed;
}

bool DictionaryCatalog::verifyFileSha256(const char* path, const uint8_t expected[32]) {
  HalFile f;
  if (!Storage.openFileForRead(TAG, path, f)) return false;
  mbedtls_sha256_context ctx;
  mbedtls_sha256_init(&ctx);
  mbedtls_sha256_starts(&ctx, 0);
  uint8_t buffer[2048];
  int n;
  while ((n = f.read(buffer, sizeof(buffer))) > 0) {
    mbedtls_sha256_update(&ctx, buffer, static_cast<size_t>(n));
  }
  uint8_t digest[32];
  mbedtls_sha256_finish(&ctx, digest);
  mbedtls_sha256_free(&ctx);
  return n == 0 && std::memcmp(digest, expected, 32) == 0;
}

std::string DictionaryCatalog::formatSize(const uint64_t bytes) {
  char buf[32];
  if (bytes >= 1024ULL * 1024ULL) {
    std::snprintf(buf, sizeof(buf), "%.1f MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
  } else {
    std::snprintf(buf, sizeof(buf), "%u KB", static_cast<unsigned>((bytes + 1023ULL) / 1024ULL));
  }
  return buf;
}
