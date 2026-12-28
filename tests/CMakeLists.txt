include(FetchContent)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(googletest)

add_executable(groundCoreTests
    crc16Test.cpp
    decoderTest.cpp
)
target_link_libraries(groundCoreTests PRIVATE groundCore GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(groundCoreTests)
