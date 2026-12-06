#include "ProfileCore.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace profiles {
namespace {

constexpr uint32_t kSha256K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};

uint32_t rotr(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }

void compress(uint32_t h[8], const uint8_t block[64]) {
  uint32_t w[64];
  for (int i = 0; i < 16; ++i) {
    w[i] = (uint32_t(block[4 * i]) << 24) | (uint32_t(block[4 * i + 1]) << 16) |
           (uint32_t(block[4 * i + 2]) << 8) | uint32_t(block[4 * i + 3]);
  }
  for (int i = 16; i < 64; ++i) {
    const uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
    const uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
    w[i] = w[i - 16] + s0 + w[i - 7] + s1;
  }
  uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
  for (int i = 0; i < 64; ++i) {
    const uint32_t s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
    const uint32_t ch = (e & f) ^ ((~e) & g);
    const uint32_t t1 = hh + s1 + ch + kSha256K[i] + w[i];
    const uint32_t s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
    const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
    const uint32_t t2 = s0 + maj;
    hh = g;
    g = f;
    f = e;
    e = d + t1;
    d = c;
    c = b;
    b = a;
    a = t1 + t2;
  }
  h[0] += a;
  h[1] += b;
  h[2] += c;
  h[3] += d;
  h[4] += e;
  h[5] += f;
  h[6] += g;
  h[7] += hh;
}

void sha256(const uint8_t* data, size_t len, uint8_t out[32]) {
  uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
  size_t done = 0;
  for (; done + 64 <= len; done += 64) compress(h, data + done);
  uint8_t block[64];
  size_t rem = len - done;
  if (rem > 0) std::memcpy(block, data + done, rem);
  block[rem++] = 0x80;
  if (rem > 56) {
    std::memset(block + rem, 0, 64 - rem);
    compress(h, block);
    rem = 0;
  }
  std::memset(block + rem, 0, 56 - rem);
  const uint64_t bits = static_cast<uint64_t>(len) * 8;
  for (int i = 0; i < 8; ++i) block[56 + i] = static_cast<uint8_t>(bits >> (56 - 8 * i));
  compress(h, block);
  for (int i = 0; i < 8; ++i) {
    out[4 * i] = static_cast<uint8_t>(h[i] >> 24);
    out[4 * i + 1] = static_cast<uint8_t>(h[i] >> 16);
    out[4 * i + 2] = static_cast<uint8_t>(h[i] >> 8);
    out[4 * i + 3] = static_cast<uint8_t>(h[i]);
  }
}

void toHex(const uint8_t* bytes, size_t len, char* out) {
  static constexpr char kHex[] = "0123456789abcdef";
  for (size_t i = 0; i < len; ++i) {
    out[2 * i] = kHex[(bytes[i] >> 4) & 0xf];
    out[2 * i + 1] = kHex[bytes[i] & 0xf];
  }
  out[len * 2] = '\0';
}

}  // namespace

bool isValidPin(const char* pin) {
  if (!pin || std::strlen(pin) != kPinLength) return false;
  for (size_t i = 0; i < kPinLength; ++i) {
    if (pin[i] < '0' || pin[i] > '9') return false;
  }
  return true;
}

bool sanitizeName(const char* raw, char* out, size_t outSize) {
  if (!raw || !out || outSize < 2) return false;
  while (*raw == ' ' || *raw == '\t' || *raw == '\r' || *raw == '\n') ++raw;
  size_t len = std::strlen(raw);
  while (len > 0 && (raw[len - 1] == ' ' || raw[len - 1] == '\t' || raw[len - 1] == '\r' || raw[len - 1] == '\n')) {
    --len;
  }
  if (len == 0) {
    out[0] = '\0';
    return false;
  }
  size_t cap = std::min(len, outSize - 1);
  // Avoid cutting inside a multi-byte UTF-8 sequence.
  while (cap > 0 && cap < len && (static_cast<uint8_t>(raw[cap]) & 0xC0) == 0x80) {
    --cap;
  }
  if (cap == 0) {
    out[0] = '\0';
    return false;
  }
  std::memcpy(out, raw, cap);
  out[cap] = '\0';
  return true;
}

void computePinHash(const char* salt, const char* pin, char outHex[65]) {
  std::string input;
  input.reserve(32);
  if (salt) input.append(salt);
  input.push_back(':');
  if (pin) input.append(pin);
  uint8_t digest[32];
  sha256(reinterpret_cast<const uint8_t*>(input.data()), input.size(), digest);
  toHex(digest, sizeof(digest), outHex);
}

void setPin(ProfileEntry& entry, const char* pin, uint64_t entropy) {
  if (!pin || pin[0] == '\0') {
    entry.pinSalt[0] = '\0';
    entry.pinHash[0] = '\0';
    return;
  }
  if (!isValidPin(pin)) return;
  uint8_t saltBytes[8];
  for (size_t i = 0; i < 8; ++i) {
    saltBytes[i] = static_cast<uint8_t>((entropy >> (i * 8)) & 0xff);
  }
  toHex(saltBytes, sizeof(saltBytes), entry.pinSalt);
  computePinHash(entry.pinSalt, pin, entry.pinHash);
}

bool verifyPin(const ProfileEntry& entry, const char* pin) {
  if (!entry.hasPin()) return true;
  if (!isValidPin(pin)) return false;
  char candidate[65];
  computePinHash(entry.pinSalt, pin, candidate);
  uint8_t diff = 0;
  for (size_t i = 0; i < 64; ++i) {
    diff |= static_cast<uint8_t>(candidate[i] ^ entry.pinHash[i]);
  }
  return diff == 0 && entry.pinHash[64] == '\0';
}

std::string nextProfileId(const ProfileRegistry& reg) {
  for (int n = 2; n < 100; ++n) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "p%d", n);
    if (!findById(reg, buf)) return buf;
  }
  return "p_alt";
}

void ensureDefault(ProfileRegistry& reg) {
  if (!findById(reg, "default")) {
    ProfileEntry def;
    std::snprintf(def.id, sizeof(def.id), "%s", "default");
    std::snprintf(def.name, sizeof(def.name), "%s", "Default");
    reg.profiles.insert(reg.profiles.begin(), def);
  }
  if (reg.profiles.size() > kMaxProfiles) {
    reg.profiles.resize(kMaxProfiles);
  }
  if (!findById(reg, reg.activeId)) {
    std::snprintf(reg.activeId, sizeof(reg.activeId), "%s", reg.profiles.front().id);
  }
}

const ProfileEntry* findById(const ProfileRegistry& reg, const char* id) {
  if (!id) return nullptr;
  for (const auto& entry : reg.profiles) {
    if (std::strcmp(entry.id, id) == 0) return &entry;
  }
  return nullptr;
}

ProfileEntry* findByIdMutable(ProfileRegistry& reg, const char* id) {
  if (!id) return nullptr;
  for (auto& entry : reg.profiles) {
    if (std::strcmp(entry.id, id) == 0) return &entry;
  }
  return nullptr;
}

}  // namespace profiles
