add_executable(WhatsNewJsonParserTest
  WhatsNewJsonParserTest.cpp
  ${REPO_ROOT}/lib/JsonParser/WhatsNewJsonParser.cpp
  ${REPO_ROOT}/freeink-sdk/libs/network/JsonSax/src/StreamingJsonParser.cpp
)

target_include_directories(WhatsNewJsonParserTest PRIVATE
  ${REPO_ROOT}/lib/JsonParser
  ${REPO_ROOT}/freeink-sdk/libs/network/JsonSax/include
)

target_link_libraries(WhatsNewJsonParserTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(WhatsNewJsonParserTest)
