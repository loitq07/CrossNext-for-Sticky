#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace profiles {

inline constexpr size_t kMaxProfiles = 8;
inline constexpr size_t kMaxIdLen = 16;
inline constexpr size_t kMaxNameLen = 24;
inline constexpr size_t kPinLength = 4;
inline constexpr int kMaxPinAttempts = 5;
inline constexpr uint32_t kPinCooldownMs = 15000;

struct ProfileEntry {
  char id[kMaxIdLen + 1]{};
  char name[kMaxNameLen + 1]{};
  char pinSalt[17]{};
  char pinHash[65]{};

  bool hasPin() const { return pinHash[0] != '\0'; }
};

struct ProfileRegistry {
  char activeId[kMaxIdLen + 1] = "default";
  bool promptOnBoot = true;
  bool lockOnWake = true;
  std::vector<ProfileEntry> profiles;
};

bool isValidPin(const char* pin);
bool sanitizeName(const char* raw, char* out, size_t outSize);
void computePinHash(const char* salt, const char* pin, char outHex[65]);
void setPin(ProfileEntry& entry, const char* pin, uint64_t entropy);
bool verifyPin(const ProfileEntry& entry, const char* pin);
std::string nextProfileId(const ProfileRegistry& reg);
void ensureDefault(ProfileRegistry& reg);
const ProfileEntry* findById(const ProfileRegistry& reg, const char* id);
ProfileEntry* findByIdMutable(ProfileRegistry& reg, const char* id);

}  // namespace profiles
