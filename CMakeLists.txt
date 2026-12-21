cmake_minimum_required(VERSION 3.25)

project(market_making_simulator
    VERSION 0.1.0
    DESCRIPTION "Market-making simulator on Rohan's C++20 order book"
    LANGUAGES CXX)

get_property(is_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT is_multi_config AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(MM_BUILD_TESTS "Build the unit tests" ON)
option(MM_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(MM_ENABLE_SANITIZERS "Build Debug configurations with ASan and UBSan" ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
# Namespaced filenames so FetchContent'ing order-book can still include its own
# CompilerWarnings.cmake / Sanitizers.cmake without picking ours up first.
include(MmCompilerWarnings)
include(MmSanitizers)
include(FetchOrderBook)

mm_enable_sanitizers()

add_library(mmsim_core
    src/mmr.cpp
    src/convert.cpp
    src/book_view.cpp
    src/exchange.cpp
    src/fill.cpp
    src/account.cpp
    src/strategy.cpp
    src/sim.cpp
    src/eval.cpp)
add_library(mmsim::core ALIAS mmsim_core)
target_include_directories(mmsim_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(mmsim_core PUBLIC orderbook::core)
target_compile_features(mmsim_core PUBLIC cxx_std_20)
mm_set_warnings(mmsim_core)

option(MM_BUILD_TOOLS "Build CLI tools" ON)
if(MM_BUILD_TOOLS)
    add_executable(mmsim_mmr_to_messages tools/mmr_to_messages_main.cpp)
    target_link_libraries(mmsim_mmr_to_messages PRIVATE mmsim::core)
    mm_set_warnings(mmsim_mmr_to_messages)

    add_executable(mmsim_replay_mmr tools/replay_mmr_main.cpp)
    target_link_libraries(mmsim_replay_mmr PRIVATE mmsim::core)
    mm_set_warnings(mmsim_replay_mmr)

    add_executable(mmsim_replay_market tools/replay_market_main.cpp)
    target_link_libraries(mmsim_replay_market PRIVATE mmsim::core)
    mm_set_warnings(mmsim_replay_market)

    add_executable(mmsim_run_baseline tools/run_baseline_main.cpp)
    target_link_libraries(mmsim_run_baseline PRIVATE mmsim::core)
    mm_set_warnings(mmsim_run_baseline)

    add_executable(mmsim_compare tools/compare_main.cpp)
    target_link_libraries(mmsim_compare PRIVATE mmsim::core)
    mm_set_warnings(mmsim_compare)

    add_executable(mmsim_eval tools/eval_main.cpp)
    target_link_libraries(mmsim_eval PRIVATE mmsim::core)
    mm_set_warnings(mmsim_eval)

    add_executable(mmsim_quote_bench tools/quote_bench_main.cpp)
    target_link_libraries(mmsim_quote_bench PRIVATE mmsim::core)
    mm_set_warnings(mmsim_quote_bench)
endif()

if(MM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
