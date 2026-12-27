# The decompressor of Brotli 1.2.1, built unmodified from its release archive
FetchContent_Declare(brotli
    URL      https://github.com/google/brotli/archive/refs/tags/v1.2.1.tar.gz
    URL_HASH SHA256=98d35d11a78dc453aebb7d10c3748f3f73ff78c8267c0dc697b8631f67bf7e8f
    SOURCE_SUBDIR no-cmake)
FetchContent_MakeAvailable(brotli)
set(brotli_sources common/constants.c common/context.c common/dictionary.c common/platform.c common/shared_dictionary.c common/transform.c
    dec/bit_reader.c dec/decode.c dec/huffman.c dec/prefix.c dec/state.c dec/static_init.c)
list(TRANSFORM brotli_sources PREPEND ${brotli_SOURCE_DIR}/c/)
add_library(calculate-plot-brotli STATIC ${brotli_sources})
target_include_directories(calculate-plot-brotli SYSTEM PUBLIC ${brotli_SOURCE_DIR}/c/include)
target_compile_options(calculate-plot-brotli PRIVATE -w)
set_target_properties(calculate-plot-brotli PROPERTIES C_VISIBILITY_PRESET hidden POSITION_INDEPENDENT_CODE ON)
