add_executable(SkerbLightKeysTest
  SkerbLightKeysTest.cpp
)
target_include_directories(SkerbLightKeysTest PRIVATE ${REPO_ROOT}/src/activities/reader)
target_link_libraries(SkerbLightKeysTest PRIVATE crosspoint_test_common GTest::gtest_main)
gtest_discover_tests(SkerbLightKeysTest)
