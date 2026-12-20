# Fetches Rohan's P4 order-book engine at a pinned commit and exposes
# orderbook::core. The pin is both the Git commit and the tarball SHA-256.
#
# Decision (see docs/WALKTHROUGH_M1.md): this repo depends on P4 rather than
# extending the P4 repo, so market-making code stays separate from the engine
# and the engine version is an explicit, reviewable pin.

include(FetchContent)

set(MM_ORDERBOOK_GIT_COMMIT "cac0dde9a4d6709fc221e6bd3510c7d252977d47")
set(MM_ORDERBOOK_URL
    "https://github.com/Rohankeshav/order-book/archive/${MM_ORDERBOOK_GIT_COMMIT}.tar.gz")
set(MM_ORDERBOOK_SHA256 "09345774bfb56c3181c3c98beddb63e18ce9b353298fde40640eca35e2e6c406")

FetchContent_Declare(orderbook_engine
    URL "${MM_ORDERBOOK_URL}"
    URL_HASH "SHA256=${MM_ORDERBOOK_SHA256}"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)

# Consume the engine as a library only. Our parent build owns tests, tools,
# sanitizers, and Python bindings for this project.
set(OB_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(OB_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(OB_BUILD_PYTHON OFF CACHE BOOL "" FORCE)
set(OB_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
set(OB_ENABLE_SANITIZERS OFF CACHE BOOL "" FORCE)
set(OB_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(orderbook_engine)

message(STATUS "order-book engine pinned at commit ${MM_ORDERBOOK_GIT_COMMIT}")
