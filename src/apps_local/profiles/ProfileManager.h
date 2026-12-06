#pragma once

#include <cstring>
#include <string>

#include "ProfileCore.h"

namespace profiles {

inline constexpr const char* kRegistryPath = "/.crosspoint/profiles.json";

class Manager {
 public:
  static Manager& getInstance();

  bool begin();
  bool save();

  const ProfileRegistry& registry() const { return registry_; }
  const ProfileEntry& activeProfile() const;
  const ProfileEntry* findProfile(const char* id) const { return findById(registry_, id); }
  bool hasMultipleProfiles() const { return registry_.profiles.size() > 1; }
  bool needsBootGate(bool isSleepWake) const;

  bool createProfile(const char* name, const char* pinOrEmpty, std::string& outId);
  bool renameProfile(const char* id, const char* newName);
  bool setProfilePin(const char* id, const char* pinOrEmpty);
  bool deleteProfile(const char* id);
  bool setPromptOnBoot(bool enabled);
  bool setLockOnWake(bool enabled);

  // Switch activeId, persist registry, and restart into the selected profile.
  bool switchToProfile(const char* id);

 private:
  Manager() = default;
  ProfileRegistry registry_;
  bool loaded_ = false;
  bool ensureProfileDirs(const char* id);
};

inline bool isLockScreenActivity(const char* name) {
  if (!name) return false;
  return std::strcmp(name, "ProfileSelect") == 0 || std::strcmp(name, "PinEntry") == 0;
}

const char* displayName(const ProfileEntry& entry);

}  // namespace profiles
