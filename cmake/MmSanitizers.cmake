# mm_enable_sanitizers()
#
# AddressSanitizer + UndefinedBehaviorSanitizer on Debug builds only.
# Release stays clean so later quoting-loop benchmarks are meaningful.
function(mm_enable_sanitizers)
    if(NOT MM_ENABLE_SANITIZERS)
        return()
    endif()
    if(MSVC)
        message(STATUS "Sanitizers: skipped (only GCC and Clang are configured)")
        return()
    endif()

    set(sanitizer_flags
        -fsanitize=address,undefined
        -fno-sanitize-recover=all
        -fno-omit-frame-pointer)

    add_compile_options("$<$<CONFIG:Debug>:${sanitizer_flags}>")
    add_link_options("$<$<CONFIG:Debug>:-fsanitize=address,undefined>")
    message(STATUS "Sanitizers: ASan + UBSan enabled for Debug builds")
endfunction()
