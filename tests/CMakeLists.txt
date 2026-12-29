cmake_minimum_required(VERSION 3.13)
project(picade-max-midi-tests CXX)
set(CMAKE_CXX_STANDARD 20)

set(FIRMWARE ${CMAKE_CURRENT_LIST_DIR}/../firmware)
add_executable(engine_test engine_test.cpp
    ${FIRMWARE}/config.cpp ${FIRMWARE}/engine.cpp ${FIRMWARE}/sysex.cpp)
target_include_directories(engine_test PRIVATE ${FIRMWARE})
if(MSVC)
    target_compile_options(engine_test PRIVATE /W3 /D_CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(engine_test PRIVATE -Wall -Wextra)
endif()

enable_testing()
add_test(NAME engine COMMAND engine_test)
