#include <cassert>
#include <iostream>
#include <vector>

#include "driver/Uc8279cA4Driver.h"
#include "lut/Uc8279cA4Luts.h"

int main() {
  using namespace freeink;
  // Verify the overlay gray LUT starts with an active Group 0 and leaves WW
  // undriven while WB/BB lift light/dark gray pixels toward white.
  static_assert(A4_UC8279C_GRAY_LUT[0] == 0x01, "VCOM LUT must start with an active group");
  static_assert(A4_UC8279C_GRAY_LUT[A4_UC8279C_GRAY_RECORD_LENGTH + 0] == 0x01, "WW LUT must be active");
  static_assert((A4_UC8279C_GRAY_LUT[A4_UC8279C_GRAY_RECORD_LENGTH + 1] & 0xC0) == 0x00 &&
                    (A4_UC8279C_GRAY_LUT[A4_UC8279C_GRAY_RECORD_LENGTH + 2] & 0xC0) == 0x00,
                "WW LUT must stay undriven for white/black/border");
  static_assert((A4_UC8279C_GRAY_LUT[3 * A4_UC8279C_GRAY_RECORD_LENGTH + 1] & 0xC0) == 0x80 &&
                    (A4_UC8279C_GRAY_LUT[3 * A4_UC8279C_GRAY_RECORD_LENGTH + 2] & 0xC0) == 0x80,
                "WB LUT must drive light gray toward white");
  static_assert((A4_UC8279C_GRAY_LUT[4 * A4_UC8279C_GRAY_RECORD_LENGTH + 2] & 0xC0) == 0x80,
                "BB LUT must drive dark gray slightly toward white");
  constexpr size_t bytes = 768 / 8 * 552;
  std::vector<uint8_t> bw(bytes, 0xff), gray(bytes, 0xaa);
  EpdBus bus;
  auto& driver = uc8279cA4Driver();
  driver.begin(bus);

  // A real reader AA turn: base -> gray masks -> restore base -> different page.
  // The target differs from both the old base and the gray selector planes.
  for (size_t i = 0; i < bytes; ++i) bw[i] = static_cast<uint8_t>(i * 37);
  driver.display(bus, bw.data(), nullptr, RefreshMode::Full, false);
  driver.copyGrayscaleLsb(bus, gray.data());
  driver.copyGrayscaleMsb(bus, gray.data());
  driver.displayGray(bus, bw.data(), false, nullptr, false);
  driver.cleanupGrayscaleBuffers(bus, bw.data());
  for (auto& b : bw) b = static_cast<uint8_t>(~b);
  driver.display(bus, bw.data(), nullptr, RefreshMode::Fast, false);
  assert(bus.interval == 0xd7 && bus.lutBytes == 42);
  // X4's post-AA FAST path drives every target pixel, including old text to white.
  for (size_t i = 0; i < bytes; ++i) {
    const auto physical = (551 - i / 96) * 96 + i % 96;
    assert(bus.newAtRefresh[physical] == bw[i]);
    assert(bus.oldAtRefresh[physical] == static_cast<uint8_t>(~bw[i]) &&
           "post-AA FAST leaves white target pixels without a clearing transition");
  }
  assert(bus.oldPlane == bus.newPlane && "displayed B/W frame was not retained as the next baseline");
  // The next ordinary FAST paint must diff against the displayed frame.
  const auto previous = bus.newAtRefresh;
  for (auto& b : bw) b = static_cast<uint8_t>(b ^ 0x5a);
  driver.display(bus, bw.data(), nullptr, RefreshMode::Fast, true);
  assert(bus.oldAtRefresh == previous && "ordinary FAST diff lost its previous displayed frame");
  assert(bus.oldPlane == bus.newPlane);
  driver.begin(bus);

  // Unknown glass after boot still gets a full first paint.
  driver.display(bus, bw.data(), nullptr, RefreshMode::Fast, false);
  assert(bus.interval == 0x97 && bus.lutBytes == 49);

  // Menu moves do not acquire an independent periodic-full cadence.
  for (int move = 0; move < 20; ++move) {
    driver.display(bus, bw.data(), nullptr, RefreshMode::Fast, false);
    assert(bus.interval == 0xd7 && bus.lutBytes == 42 && "menu FAST request was promoted to FULL");
  }

  // Each AA page may be followed by a fast B/W base, including after cleanup.
  for (bool cleanup : {false, true}) {
    for (int page = 0; page < 3; ++page) {
      driver.copyGrayscaleLsb(bus, gray.data());
      driver.copyGrayscaleMsb(bus, gray.data());
      const auto before = bus.refreshes;
      driver.displayGray(bus, bw.data(), false, nullptr, false);
      assert(bus.refreshes == before + 1 && bus.lutBytes == 49 && bus.interval == 0x97);
      if (cleanup) driver.cleanupGrayscaleBuffers(bus, bw.data());
      for (auto& b : bw) b = static_cast<uint8_t>(b ^ 0x33);
      driver.display(bus, bw.data(), nullptr, RefreshMode::Fast, page == 2);
      assert(bus.interval == 0xd7 && bus.lutBytes == 42 && "post-AA FAST request was promoted to FULL");
      for (size_t i = 0; i < bytes; ++i) {
        const auto physical = (551 - i / 96) * 96 + i % 96;
        assert(bus.newAtRefresh[physical] == bw[i]);
        assert(bus.oldAtRefresh[physical] == static_cast<uint8_t>(~bw[i]));
      }
      assert(bus.oldPlane == bus.newPlane);
    }
  }

  // The caller still controls scheduled/manual cleanup.
  for (auto mode : {RefreshMode::Half, RefreshMode::Full}) {
    driver.display(bus, bw.data(), nullptr, mode, false);
    assert(bus.interval == 0x97 && bus.lutBytes == 49);
    driver.display(bus, bw.data(), nullptr, RefreshMode::Fast, false);
    assert(bus.interval == 0xd7 && bus.lutBytes == 42);
  }

  driver.deepSleep(bus);
  driver.begin(bus);
  driver.display(bus, bw.data(), nullptr, RefreshMode::Fast, false);
  assert(bus.interval == 0x97 && bus.lutBytes == 49);
  driver.display(bus, bw.data(), nullptr, RefreshMode::Fast, false);
  assert(bus.interval == 0xd7 && bus.lutBytes == 42);
  std::cout << "PASS: A4 FAST cadence, post-AA pixel transitions, retained baseline, explicit cleanup and wake\n";
}
