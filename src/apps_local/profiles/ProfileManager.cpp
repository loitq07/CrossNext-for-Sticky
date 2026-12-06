#include "ProfileManager.h"

#include <ArduinoJson.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>
#include <PersistableStore.h>
#include <ProfilePath.h>
#ifndef SIMULATOR
#include <esp_random.h>
#endif

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "SilentRestart.h"

namespace profiles {
namespace {

uint64_t nextEntropy() {
#ifndef SIMULATOR
  return (static_cast<uint64_t>(esp_random()) << 32) | esp_random();
#else
  return 0xA5A55A5A12345678ULL;
#endif
}

}  // namespace

Manager& Manager::getInstance() {
  static Manager instance;
  return instance;
}

bool Manager::begin() {
  registry_ = ProfileRegistry{};
  JsonDocument doc;
  if (PersistableStoreBase::readDocFromFile(kRegistryPath, doc)) {
    const char* active = doc["activeId"] | "default";
    std::snprintf(registry_.activeId, sizeof(registry_.activeId), "%s", active);
    registry_.promptOnBoot = doc["promptOnBoot"] | true;
    registry_.lockOnWake = doc["lockOnWake"] | true;

    JsonArrayConst arr = doc["profiles"].as<JsonArrayConst>();
    if (!arr.isNull()) {
      for (JsonObjectConst obj : arr) {
        if (registry_.profiles.size() >= kMaxProfiles) break;
        const char* id = obj["id"] | "";
        const char* name = obj["name"] | "";
        if (!profilepath::isValidId(id)) continue;
        if (findById(registry_, id)) continue;
        ProfileEntry entry;
        std::snprintf(entry.id, sizeof(entry.id), "%s", id);
        if (!sanitizeName(name, entry.name, sizeof(entry.name))) {
          std::snprintf(entry.name, sizeof(entry.name), "%s", id);
        }
        const char* salt = obj["pinSalt"] | "";
        const char* hash = obj["pinHash"] | "";
        if (std::strlen(salt) <= 16 && std::strlen(hash) == 64) {
          std::snprintf(entry.pinSalt, sizeof(entry.pinSalt), "%s", salt);
          std::snprintf(entry.pinHash, sizeof(entry.pinHash), "%s", hash);
        }
        registry_.profiles.push_back(entry);
      }
    }
  }

  ensureDefault(registry_);
  profilepath::setActiveProfile(registry_.activeId);
  if (profilepath::isActive()) {
    ensureProfileDirs(registry_.activeId);
  }
  loaded_ = true;
  LOG_INF("PROF", "Active profile: %s (%zu total)", registry_.activeId, registry_.profiles.size());
  return true;
}

bool Manager::save() {
  ensureDefault(registry_);
  JsonDocument doc;
  doc["version"] = 1;
  doc["activeId"] = registry_.activeId;
  doc["promptOnBoot"] = registry_.promptOnBoot;
  doc["lockOnWake"] = registry_.lockOnWake;
  JsonArray arr = doc["profiles"].to<JsonArray>();
  for (const auto& entry : registry_.profiles) {
    JsonObject obj = arr.add<JsonObject>();
    obj["id"] = entry.id;
    obj["name"] = entry.name;
    if (entry.hasPin()) {
      obj["pinSalt"] = entry.pinSalt;
      obj["pinHash"] = entry.pinHash;
    }
  }
  return PersistableStoreBase::writeDocToFile(kRegistryPath, doc, /*onlyIfChanged=*/true);
}

const ProfileEntry& Manager::activeProfile() const {
  const ProfileEntry* found = findById(registry_, registry_.activeId);
  if (found) return *found;
  static const ProfileEntry kFallback = {"default", "Default", {}, {}};
  return registry_.profiles.empty() ? kFallback : registry_.profiles.front();
}

const char* displayName(const ProfileEntry& entry) {
  if (std::strcmp(entry.id, "default") == 0 && std::strcmp(entry.name, "Default") == 0) {
    return tr(STR_DEFAULT_VALUE);
  }
  return entry.name;
}

bool Manager::needsBootGate(const bool isSleepWake) const {
  if (isSleepWake) {
    return activeProfile().hasPin() && registry_.lockOnWake;
  }
  return (registry_.profiles.size() > 1 && registry_.promptOnBoot) || activeProfile().hasPin();
}

bool Manager::ensureProfileDirs(const char* id) {
  if (!id || std::strcmp(id, "default") == 0) {
    return Storage.ensureDirectoryExists("/.crosspoint");
  }
  if (!profilepath::isValidId(id)) return false;
  char dir[64];
  std::snprintf(dir, sizeof(dir), "/.crosspoint/profiles/%s", id);
  char notesDir[80];
  std::snprintf(notesDir, sizeof(notesDir), "/.crosspoint/profiles/%s/notes", id);
  return Storage.ensureDirectoryExists("/.crosspoint") &&
         Storage.ensureDirectoryExists("/.crosspoint/profiles") && Storage.ensureDirectoryExists(dir) &&
         Storage.ensureDirectoryExists(notesDir);
}

bool Manager::createProfile(const char* name, const char* pinOrEmpty, std::string& outId) {
  if (registry_.profiles.size() >= kMaxProfiles) return false;
  char cleanName[kMaxNameLen + 1];
  if (!sanitizeName(name, cleanName, sizeof(cleanName))) return false;
  if (pinOrEmpty && pinOrEmpty[0] != '\0' && !isValidPin(pinOrEmpty)) return false;

  const std::string id = nextProfileId(registry_);
  if (!ensureProfileDirs(id.c_str())) return false;

  ProfileEntry entry;
  std::snprintf(entry.id, sizeof(entry.id), "%s", id.c_str());
  std::snprintf(entry.name, sizeof(entry.name), "%s", cleanName);
  setPin(entry, pinOrEmpty, nextEntropy());

  registry_.profiles.push_back(entry);
  if (!save()) {
    registry_.profiles.pop_back();
    return false;
  }
  outId = id;
  return true;
}

bool Manager::renameProfile(const char* id, const char* newName) {
  ProfileEntry* entry = findByIdMutable(registry_, id);
  if (!entry) return false;
  char cleanName[kMaxNameLen + 1];
  if (!sanitizeName(newName, cleanName, sizeof(cleanName))) return false;
  std::snprintf(entry->name, sizeof(entry->name), "%s", cleanName);
  return save();
}

bool Manager::setProfilePin(const char* id, const char* pinOrEmpty) {
  ProfileEntry* entry = findByIdMutable(registry_, id);
  if (!entry) return false;
  if (pinOrEmpty && pinOrEmpty[0] != '\0' && !isValidPin(pinOrEmpty)) return false;
  setPin(*entry, pinOrEmpty, nextEntropy());
  return save();
}

bool Manager::deleteProfile(const char* id) {
  if (!id || std::strcmp(id, "default") == 0) return false;
  auto it = std::find_if(registry_.profiles.begin(), registry_.profiles.end(),
                         [id](const ProfileEntry& p) { return std::strcmp(p.id, id) == 0; });
  if (it == registry_.profiles.end()) return false;

  const bool deletingActive = std::strcmp(registry_.activeId, id) == 0;
  char dir[64];
  std::snprintf(dir, sizeof(dir), "/.crosspoint/profiles/%s", id);
  if (Storage.exists(dir)) {
    Storage.removeDir(dir);
  }
  registry_.profiles.erase(it);
  if (deletingActive) {
    std::snprintf(registry_.activeId, sizeof(registry_.activeId), "%s", "default");
  }
  if (!save()) return false;
  if (deletingActive) {
    switchToProfile("default");
  }
  return true;
}

bool Manager::setPromptOnBoot(const bool enabled) {
  registry_.promptOnBoot = enabled;
  return save();
}

bool Manager::setLockOnWake(const bool enabled) {
  registry_.lockOnWake = enabled;
  return save();
}

bool Manager::switchToProfile(const char* id) {
  const ProfileEntry* target = findById(registry_, id);
  if (!target) return false;
  if (std::strcmp(registry_.activeId, target->id) != 0) {
    std::snprintf(registry_.activeId, sizeof(registry_.activeId), "%s", target->id);
    if (!save()) return false;
  }
  ensureProfileDirs(target->id);
  profilepath::setActiveProfile(target->id);
  restartAfterProfileSwitch();
  return true;
}

}  // namespace profiles
