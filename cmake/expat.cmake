# Expat 2.11.0, built unmodified from its release archive. Its symbols are hidden: a program may load another Expat (a desktop's
# fontconfig uses one). No document type is read here (src/support/xml.cpp refuses them), so neither DTDs nor entities are built.
FetchContent_Declare(expat
    URL      https://github.com/libexpat/libexpat/releases/download/R_2_11_0/expat-2.11.0.tar.gz
    URL_HASH SHA256=b3e3fcbb629e4d357a9cc0af5b146b85959bcf1cefe87e529d2c0a9234be737f
    SOURCE_SUBDIR no-cmake)
FetchContent_MakeAvailable(expat)

file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/expat/expat_config.h.new
     "#pragma once\n#define BYTEORDER 1234\n#define HAVE_GETENTROPY 1\n#define XML_CONTEXT_BYTES 0\n#define XML_GE 0\n#define XML_NS 1\n")
configure_file(${CMAKE_CURRENT_BINARY_DIR}/expat/expat_config.h.new ${CMAKE_CURRENT_BINARY_DIR}/expat/expat_config.h COPYONLY)
set(expat_sources xcs.c xmlparse.c xmlrole.c xmltok.c random_getentropy.c)
list(TRANSFORM expat_sources PREPEND ${expat_SOURCE_DIR}/lib/)
add_library(calculate-plot-expat STATIC ${expat_sources})
target_include_directories(calculate-plot-expat SYSTEM PUBLIC ${expat_SOURCE_DIR}/lib PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/expat)
target_compile_definitions(calculate-plot-expat PUBLIC XML_STATIC)
# (its release notes ask whoever embeds it for -fno-strict-aliasing: without it an optimised build may be wrong)
target_compile_options(calculate-plot-expat PRIVATE -w -fno-strict-aliasing)
set_target_properties(calculate-plot-expat PROPERTIES C_VISIBILITY_PRESET hidden POSITION_INDEPENDENT_CODE ON)
