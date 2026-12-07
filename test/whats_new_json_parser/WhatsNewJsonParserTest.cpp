#include <gtest/gtest.h>

#include <cstring>
#include <string>

#include "lib/JsonParser/WhatsNewJsonParser.h"

namespace {

const char* kSampleManifest = R"({
  "schema": 1,
  "releases": [
    {
      "version": "2.1.3",
      "prerelease": true,
      "vi": ["Bản thử nghiệm tương lai"],
      "en": ["Future beta release"]
    },
    {
      "version": "2.1.2",
      "prerelease": true,
      "vi": ["Popup Footnote EPUB", "Hồ sơ nhiều người dùng"],
      "en": ["EPUB Footnote Popup", "Multi-user Profiles"]
    },
    {
      "version": "2.1.1",
      "prerelease": false,
      "vi": ["BookOrbit sync", "Quotes mới"],
      "en": ["BookOrbit sync", "Quotes redesign"]
    },
    {
      "version": "2.1.0",
      "prerelease": false,
      "vi": ["22 app mới", "54 từ điển StarDict"],
      "en": ["22 new apps", "54 StarDict dictionaries"]
    },
    {
      "version": "2.0.17",
      "prerelease": true,
      "vi": ["Bản beta trung gian"],
      "en": ["Intermediate beta"]
    },
    {
      "version": "2.0.9",
      "prerelease": false,
      "vi": ["Phiên bản hiện tại"],
      "en": ["Current version"]
    }
  ]
})";

void feedChunked(WhatsNewJsonParser& parser, const char* json, size_t chunkSize) {
  const size_t len = std::strlen(json);
  for (size_t off = 0; off < len; off += chunkSize) {
    const size_t n = std::min(chunkSize, len - off);
    parser.feed(json + off, n);
  }
}

TEST(WhatsNewJsonParserTest, FiltersIntermediateStableReleasesInEnglish) {
  WhatsNewJsonParser parser;
  parser.setVersionRange("2.0.9", "2.1.1");
  parser.setIncludePrereleases(false);
  parser.setPreferVietnamese(false);

  feedChunked(parser, kSampleManifest, 17);
  ASSERT_FALSE(parser.hasError());

  const auto& releases = parser.getReleases();
  ASSERT_EQ(releases.size(), 2u);
  EXPECT_EQ(releases[0].version, "2.1.1");
  EXPECT_FALSE(releases[0].prerelease);
  ASSERT_EQ(releases[0].items.size(), 2u);
  EXPECT_EQ(releases[0].items[0], "BookOrbit sync");

  EXPECT_EQ(releases[1].version, "2.1.0");
  EXPECT_FALSE(releases[1].prerelease);
  EXPECT_EQ(releases[1].items[1], "54 StarDict dictionaries");
}

TEST(WhatsNewJsonParserTest, IncludesIntermediatePrereleasesWhenBetaEnabled) {
  WhatsNewJsonParser parser;
  parser.setVersionRange("2.0.9", "2.1.2");
  parser.setIncludePrereleases(true);
  parser.setPreferVietnamese(true);

  feedChunked(parser, kSampleManifest, 13);
  ASSERT_FALSE(parser.hasError());

  const auto& releases = parser.getReleases();
  ASSERT_EQ(releases.size(), 4u);
  EXPECT_EQ(releases[0].version, "2.1.2");
  EXPECT_TRUE(releases[0].prerelease);
  EXPECT_EQ(releases[0].items[0], "Popup Footnote EPUB");
  EXPECT_EQ(releases[1].version, "2.1.1");
  EXPECT_EQ(releases[2].version, "2.1.0");
  EXPECT_EQ(releases[3].version, "2.0.17");
  EXPECT_TRUE(releases[3].prerelease);
}

TEST(WhatsNewJsonParserTest, HandlesOutOfOrderKeysAndRcCurrentVersion) {
  const char* kReversed = R"({
    "releases": [
      {
        "en": ["Final release"],
        "vi": [],
        "prerelease": false,
        "version": "v2.1.2",
        "extra": {"nested": [1, 2, 3]}
      }
    ]
  })";

  WhatsNewJsonParser parser;
  parser.setVersionRange("2.1.2-rc1", "2.1.2");
  parser.setPreferVietnamese(true);

  feedChunked(parser, kReversed, 5);
  ASSERT_FALSE(parser.hasError());
  ASSERT_EQ(parser.getReleases().size(), 1u);
  EXPECT_EQ(parser.getReleases()[0].version, "2.1.2");
  // Falls back to English when Vietnamese array is empty.
  EXPECT_EQ(parser.getReleases()[0].items[0], "Final release");

  const std::string formatted = parser.formatText();
  EXPECT_NE(formatted.find("v2.1.2\n- Final release\n"), std::string::npos);
}

}  // namespace
