add_executable(OpfDescriptionReaderTest
  OpfDescriptionReaderTest.cpp
  ${REPO_ROOT}/lib/Epub/Epub/OpfDescriptionReader.cpp
  ${REPO_ROOT}/lib/Epub/Epub/htmlEntities.cpp
  ${REPO_ROOT}/lib/Utf8/Utf8.cpp
)
target_include_directories(OpfDescriptionReaderTest PRIVATE
  ${REPO_ROOT}/test/content_opf_parser/stubs
  ${REPO_ROOT}/lib/Epub/Epub
  ${REPO_ROOT}/lib/Utf8
)
target_link_libraries(OpfDescriptionReaderTest PRIVATE crosspoint_test_common GTest::gtest_main)
gtest_discover_tests(OpfDescriptionReaderTest)
