cmake_minimum_required(VERSION 3.20)
project(ignis_qnx LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(IGNIS_BUILD_TESTS "Build portable tests" ON)
option(IGNIS_BUILD_QNX_ADAPTER "Build proprietary QNX Sensor Framework adapter" OFF)

add_library(ignis_core
    common/src/core.cpp
    incident_engine/src/incident_engine.cpp
    stream_service/src/protocol.cpp
)
target_include_directories(ignis_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/common/include
    ${CMAKE_CURRENT_SOURCE_DIR}/incident_engine/include
    ${CMAKE_CURRENT_SOURCE_DIR}/stream_service/include
    ${CMAKE_CURRENT_SOURCE_DIR}/camera_service/include
)
if(MSVC)
    target_compile_options(ignis_core PRIVATE /W4)
else()
    target_compile_options(ignis_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(
    ignis_camera_service
    camera_service/src/main.cpp
    camera_service/src/synthetic_frame_source.cpp
    camera_service/src/qnx_sensor_frame_source.cpp
)

target_link_libraries(ignis_camera_service PRIVATE ignis_core)

if(IGNIS_BUILD_QNX_ADAPTER)
    target_compile_definitions(
        ignis_camera_service
        PRIVATE IGNIS_QNX_SENSOR_ENABLED=1
    )

    target_include_directories(
        ignis_camera_service
        PRIVATE ${QNX_SENSOR_INCLUDE_DIRS}
    )

    target_link_libraries(
        ignis_camera_service
        PRIVATE ${QNX_SENSOR_LIBRARIES}
    )
endif()

add_executable(ignis_inference_service inference_service/src/main.cpp)
target_link_libraries(ignis_inference_service PRIVATE ignis_core)

add_executable(ignis_incident_engine incident_engine/src/main.cpp)
target_link_libraries(ignis_incident_engine PRIVATE ignis_core)

add_executable(ignis_stream_service stream_service/src/main.cpp)
target_link_libraries(ignis_stream_service PRIVATE ignis_core)

add_executable(ignis_watchdog_service watchdog_service/src/main.cpp)
target_link_libraries(ignis_watchdog_service PRIVATE ignis_core)

add_executable(ignis_alarm_service alarm_service/src/main.cpp)
target_link_libraries(ignis_alarm_service PRIVATE ignis_core)

if(IGNIS_BUILD_TESTS)
    enable_testing()
    add_executable(ignis_core_tests tests/core_tests.cpp)
    target_link_libraries(ignis_core_tests PRIVATE ignis_core)
    add_test(NAME ignis_core_tests COMMAND ignis_core_tests)
endif()
