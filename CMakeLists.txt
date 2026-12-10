cmake_minimum_required(VERSION 3.10)
project(ModularAnalysis)

find_package(ROOT REQUIRED COMPONENTS Tree Hist RIO)

include_directories(${ROOT_INCLUDE_DIRS})
add_definitions(${ROOT_CXX_FLAGS})

add_executable(analysis
    src/analyze.cpp
    src/binreader.cpp
    src/export.cpp
    src/cuts.cpp
    src/spectra.cpp
    src/event_buffer.cpp
    src/MonteCarloRebin.cpp
    src/process_monitor.cpp
)

target_include_directories(analysis PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(analysis ${ROOT_LIBRARIES})
