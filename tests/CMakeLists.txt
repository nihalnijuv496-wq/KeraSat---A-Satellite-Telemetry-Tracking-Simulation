include(FetchContent)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(googletest)

add_executable(groundCoreTests
    crc16Test.cpp
)
target_link_libraries(groundCoreTests PRIVATE groundCore GTest::gtest_main)

target_compile_definitions(groundCoreTests PRIVATE
    SYSTEM_JSON_PATH="${PROJECT_SOURCE_DIR}/MissionDef/mission.json")

include(GoogleTest)
gtest_discover_tests(groundCoreTests)