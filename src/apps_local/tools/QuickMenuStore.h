#pragma once

#include "../ui/QuickMenuCore.h"

namespace quickmenu {

class Store {
 public:
  static Store& instance();
  void load();
  const Config& get() const { return current; }
  bool save(const Config& next);
  bool prune(ShortcutExistsFn exists);

 private:
  Config current;
  Config scratch;
  uint8_t buffer[kSaveBytes]{};
  uint32_t generation = 0;
  int slot = -1;
  bool loaded = false;
  bool readOnly = false;
  bool read(int index);
};

const Config& config();

}  // namespace quickmenu
