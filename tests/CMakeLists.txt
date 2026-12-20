include(FetchContent)

FetchContent_Declare(googletest
    URL https://github.com/google/googletest/releases/download/v1.15.2/googletest-1.15.2.tar.gz
    URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

include(GoogleTest)

add_executable(mmsim_tests
    mmr_test.cpp
    convert_test.cpp
    engine_wire_test.cpp
    book_view_test.cpp
    queue_test.cpp
    exchange_test.cpp
    fill_test.cpp
    account_test.cpp
    baseline_test.cpp
    inventory_test.cpp
    eval_test.cpp
    property_account_test.cpp)
target_compile_definitions(mmsim_tests PRIVATE
    MM_FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/fixtures")
target_link_libraries(mmsim_tests PRIVATE mmsim::core GTest::gtest_main)
mm_set_warnings(mmsim_tests)
gtest_discover_tests(mmsim_tests)
