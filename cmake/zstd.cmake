# The decompressor of Zstandard 1.6.0, built unmodified from its release archive
FetchContent_Declare(zstd
    URL      https://github.com/facebook/zstd/releases/download/v1.6.0/zstd-1.6.0.tar.gz
    URL_HASH SHA256=2ba599ae2a257976278e7e71e998433a387bfd18aa7b78678229fd5d84f5e9b8
    SOURCE_SUBDIR no-cmake)
FetchContent_MakeAvailable(zstd)
set(zstd_sources common/debug.c common/entropy_common.c common/error_private.c common/fse_decompress.c common/xxhash.c common/zstd_common.c
    decompress/huf_decompress.c decompress/zstd_ddict.c decompress/zstd_decompress.c decompress/zstd_decompress_block.c)
list(TRANSFORM zstd_sources PREPEND ${zstd_SOURCE_DIR}/lib/)
add_library(calculate-plot-zstd STATIC ${zstd_sources})
target_include_directories(calculate-plot-zstd SYSTEM PUBLIC ${zstd_SOURCE_DIR}/lib)
target_compile_definitions(calculate-plot-zstd PRIVATE ZSTD_DISABLE_ASM ZSTD_LEGACY_SUPPORT=0)
target_compile_definitions(calculate-plot-zstd PUBLIC ZSTDLIB_VISIBLE=)
target_compile_options(calculate-plot-zstd PRIVATE -w)
set_target_properties(calculate-plot-zstd PROPERTIES C_VISIBILITY_PRESET hidden POSITION_INDEPENDENT_CODE ON)
