cmake_minimum_required(VERSION 3.20)
project(wml_tests C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(COVERAGE "Build tests with gcov coverage instrumentation" OFF)

set(LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../firmware/components/lib)
set(DRIVERS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../firmware/components/drivers)
set(HAL_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../firmware/components/hal_if)

include(FetchContent)
FetchContent_Declare(
    Unity
    GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
    GIT_TAG v2.6.1
)
FetchContent_MakeAvailable(Unity)

enable_testing()

# add_unit_test(<name> <test_source> [<sources>...])
# Warnings-as-errors apply to test targets only, never to Unity.
function(add_unit_test name test_source)
    add_executable(${name} ${test_source} ${ARGN})
    target_link_libraries(${name} PRIVATE unity)
    target_include_directories(${name} PRIVATE
        ${LIB_DIR}/include
        ${DRIVERS_DIR}/include
        ${HAL_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/mocks
    )
    target_compile_options(${name} PRIVATE -Wall -Wextra -Werror)
    if(COVERAGE)
        target_compile_options(${name} PRIVATE --coverage -O0)
        target_link_options(${name} PRIVATE --coverage)
    endif()
    add_test(NAME ${name} COMMAND ${name})
endfunction()

add_unit_test(test_smoke test_smoke.c)
add_unit_test(test_cli test_cli.c ${LIB_DIR}/cli.c)
add_unit_test(test_hal_headers test_hal_headers.c)
add_unit_test(test_mpu6050 test_mpu6050.c ${DRIVERS_DIR}/mpu6050.c)
add_unit_test(test_fall_detect test_fall_detect.c ${LIB_DIR}/fall_detect.c)
