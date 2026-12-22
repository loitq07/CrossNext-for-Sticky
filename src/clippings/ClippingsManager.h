#pragma once

#include <string>

class ClippingsManager {
 public:
  static bool saveClipping(const std::string& bookTitle, const std::string& author, const std::string& chapterTitle,
                           int pageNumber, const std::string& selectedText);

  // Where one saveClipping() append landed, so an immediate "remove highlight"
  // can take it back out of the export file.
  struct Appended {
    size_t start = 0;
    size_t end = 0;
    bool valid() const { return end > start; }
  };
  static bool saveClipping(const std::string& bookTitle, const std::string& author, const std::string& chapterTitle,
                           int pageNumber, const std::string& selectedText, Appended* appended);
  // Truncates the export back to `appended.start`, but only while that append is
  // still the file's tail -- never drops anything written after it.
  static bool undoClipping(const Appended& appended);

  static constexpr const char* CLIPPINGS_PATH = "/My Clippings.txt";
};
