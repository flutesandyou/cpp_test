cmake_minimum_required(VERSION 3.15)
project(word_freq_sha256 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(Threads REQUIRED)

# Внешняя реализация SHA-256: zedwood.com (Modified BSD, на базе кода Olivier Gay).
add_library(zedwood_sha256 STATIC
    third_party/zedwood/sha256.cpp
)
target_include_directories(zedwood_sha256 PUBLIC third_party/zedwood)
# Подавляем MSVC-предупреждение об устаревшем sprintf в чужом коде.
if(MSVC)
    target_compile_definitions(zedwood_sha256 PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

add_library(wfcore STATIC
    src/word_counter.cpp
    src/io.cpp
)
target_include_directories(wfcore PUBLIC src)
target_link_libraries(wfcore PUBLIC Threads::Threads zedwood_sha256)

add_executable(word_freq src/main.cpp)
target_link_libraries(word_freq PRIVATE wfcore)

enable_testing()
add_executable(wf_tests tests/test_main.cpp)
target_link_libraries(wf_tests PRIVATE wfcore)
add_test(NAME wf_tests COMMAND wf_tests)
