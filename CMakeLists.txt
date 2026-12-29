cmake_minimum_required(VERSION 3.20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(miniGroundControl CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(json)


# Add source files for the groundCore library, files without main() function
add_library(groundCore
    src/CRC/crc16.cpp
    src/Encoder/encoder.cpp
    src/Encoder/helper.cpp
    src/SubSystemLoader/loader.cpp
    src/Decoder/decoder.cpp
    src/Decoder/serviceType.cpp
)

if(MSVC)
    target_compile_options(groundCore PRIVATE /W4)
else()
    target_compile_options(groundCore PRIVATE -Wall -Wextra -pedantic)
endif()

target_include_directories(groundCore PUBLIC src)
target_link_libraries(groundCore PUBLIC nlohmann_json::nlohmann_json)
target_compile_definitions(groundCore PUBLIC
    SYSTEM_JSON_PATH="${PROJECT_SOURCE_DIR}/MissionDef/mission.json")

enable_testing()
add_subdirectory(tests)

#[[
for files with main() function

add_executable(satelliteSim apps/satelliteSim.cpp)
target_link_libraries(satelliteSim PRIVATE groundCore)

add_executable(groundStation apps/groundStation.cpp)
target_link_libraries(groundStation PRIVATE groundCore)
]]

# cmake -S . -B build
# cmake --build build
# ctest --test-dir build --output-on-failure