cmake_minimum_required(VERSION 3.25)
project(calculate-plot VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Numerical correctness: no FMA contraction, so every target computes the same doubles.
add_compile_options(-ffp-contract=off)

# A program built with threads for the browser (Qt's wasm_multithread kit) needs every object
# compiled with -pthread, ours and the libraries we build.
option(CALCULATE_PLOT_THREADS "Compile with -pthread under Emscripten" OFF)
if(EMSCRIPTEN AND CALCULATE_PLOT_THREADS)
    add_compile_options(-pthread)
endif()

include(FetchContent)
include(cmake/text-libraries.cmake)
include(cmake/zlib.cmake)
include(cmake/expat.cmake)
include(cmake/zstd.cmake)
include(cmake/brotli.cmake)
include(cmake/qhull.cmake)
include(cmake/agg.cmake)

add_library(calculate-plot-warnings INTERFACE)
target_compile_options(calculate-plot-warnings INTERFACE -Wall -Wextra -Wpedantic -Wshadow)
if(PROJECT_IS_TOP_LEVEL)  # warnings are errors here, but never break a project that includes this one
    target_compile_options(calculate-plot-warnings INTERFACE -Werror)
endif()

include(cmake/notices.cmake)
calculate_plot_notice_files(notice_files)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/licensing/manifest.json)
list(TRANSFORM notice_files PREPEND "${PROJECT_SOURCE_DIR}/" OUTPUT_VARIABLE notice_paths)
add_custom_command(
    OUTPUT  ${PROJECT_BINARY_DIR}/generated/notices.cpp
    COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${PROJECT_SOURCE_DIR} "-DFILES=${notice_files}"
            -DOUTPUT=${PROJECT_BINARY_DIR}/generated/notices.cpp -P ${PROJECT_SOURCE_DIR}/cmake/notices.cmake
    DEPENDS ${notice_paths} ${PROJECT_SOURCE_DIR}/cmake/notices.cmake ${PROJECT_SOURCE_DIR}/licensing/manifest.json
    COMMENT "Embedding the third-party notices"
    VERBATIM)

# Data files compiled into the library.
set(embedded_files data/rcdefaults.json data/colors.json data/fonts.json data/marker_paths.json data/tex2uni.json data/colormaps.json
    data/mathtext_data.json data/unicode_letters.json data/styles.json data/styles_solarized.json
    data/color_sequences.json data/color_sequences_colorbrewer.json data/schema.json)
list(TRANSFORM embedded_files PREPEND "${PROJECT_SOURCE_DIR}/" OUTPUT_VARIABLE embedded_paths)
add_custom_command(
    OUTPUT  ${PROJECT_BINARY_DIR}/generated/embedded.cpp
    COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${PROJECT_SOURCE_DIR} "-DFILES=${embedded_files}"
            -DOUTPUT=${PROJECT_BINARY_DIR}/generated/embedded.cpp -P ${PROJECT_SOURCE_DIR}/cmake/embed.cmake
    DEPENDS ${embedded_paths} ${PROJECT_SOURCE_DIR}/cmake/embed.cmake
    COMMENT "Embedding data files"
    VERBATIM)

add_library(calculate-plot STATIC
    ${PROJECT_BINARY_DIR}/generated/embedded.cpp
    ${PROJECT_BINARY_DIR}/generated/notices.cpp
    src/api.cpp
    src/api_edit.cpp
    src/version.cpp
    src/agg/agg_hooks.cpp
    src/axes/log_ticker.cpp
    src/axes/more_tickers.cpp
    src/axes/dates.cpp
    src/axes/dateutil.cpp
    src/axes/ticker.cpp
    src/colors/colormap.cpp
    src/colors/multivariate.cpp
    src/colors/norms.cpp
    src/colors/colors.cpp
    src/engine/artist.cpp
    src/engine/axes.cpp
    src/engine/axes_divider.cpp
    src/engine/axis_artist.cpp
    src/engine/grid_finder.cpp
    src/engine/grid_helper.cpp
    src/engine/collections.cpp
    src/engine/engine.cpp
    src/engine/figure.cpp
    src/engine/tight_layout.cpp
    src/engine/constrained_layout.cpp
    src/engine/gc.cpp
    src/engine/gridspec.cpp
    src/engine/navigation.cpp
    src/engine/navigation3d.cpp
    src/engine/picking.cpp
    src/engine/hatch.cpp
    src/engine/legend.cpp
    src/engine/lines.cpp
    src/engine/offsetbox.cpp
    src/engine/units.cpp
    src/engine/path.cpp
    src/engine/path_effects.cpp
    src/engine/text.cpp
    src/engine/tickers.cpp
    src/engine/text_path.cpp
    src/engine/annotation.cpp
    src/engine/violin.cpp
    src/engine/bezier.cpp
    src/engine/arrows.cpp
    src/engine/patches.cpp
    src/engine/inset.cpp
    src/engine/image.cpp
    src/engine/colorbar.cpp
    src/engine/contour_labels.cpp
    src/engine/contour_set.cpp
    src/engine/quiver.cpp
    src/engine/streamplot.cpp
    src/engine/table.cpp
    src/engine/spectral.cpp
    src/engine/artist3d.cpp
    src/engine/axes3d.cpp
    src/engine/polar.cpp
    src/engine/proj3d.cpp
    src/engine/light_source.cpp
    src/engine/sankey.cpp
    src/tables/columns.cpp
    src/tables/convert.cpp
    src/tables/csv.cpp
    src/tables/csv_writer.cpp
    src/tables/evaluate.cpp
    src/tables/expression.cpp
    src/tables/project.cpp
    src/tables/rows.cpp
    src/tables/script.cpp
    src/tables/statistics.cpp
    src/tables/fit.cpp
    src/tables/match.cpp
    src/tables/subsets.cpp
    src/tables/table.cpp
    src/tables/text_file.cpp
    src/tables/values.cpp
    src/tables/file_tables.cpp
    src/tables/fits.cpp
    src/tables/votable.cpp
    src/tables/codecs.cpp
    src/tables/column_builder.cpp
    src/tables/parquet.cpp
    src/tables/arrow.cpp
    src/tables/workbook.cpp
    src/tables/gzip.cpp
    src/tables/zip.cpp
    src/tri/delaunay.cpp
    src/tri/triangulation.cpp
    src/tri/tri_contour.cpp
    src/contour/contour.cpp
    src/contour/mpl2014.cpp
    src/engine/trace_renderer.cpp
    src/agg/backend_agg.cpp
    src/model/figure_model.cpp
    src/model/tables_in_figures.cpp
    src/model/time_values.cpp
    src/png/png.cpp
    src/png/pillow_png.cpp
    src/rc/cycler.cpp
    src/rc/cycler_text.cpp
    src/rc/rc_params.cpp
    src/rc/rc_validate.cpp
    src/rc/styles.cpp
    src/render/replay.cpp
    src/render/resample.cpp
    src/render/svg_replay.cpp
    src/render/pdf_replay.cpp
    src/pdf/pdf_file.cpp
    src/pdf/pdf_fonts.cpp
    src/ps/ps_file.cpp
    src/text/truetype_subset.cpp
    src/render/ps_replay.cpp
    src/support/base64.cpp
    src/transforms/transforms.cpp
    src/svg/svg_renderer.cpp
    src/svg/xml_writer.cpp
    src/text/font_manager.cpp
    src/text/ft2font.cpp
    src/text/mathtext.cpp
    src/text/mathtext_fonts.cpp
    src/text/text_render.cpp
    src/support/fontconfig_pattern.cpp
    src/support/glob.cpp
    src/support/pyparse.cpp
    src/support/pyliteral.cpp
    src/support/json.cpp
    src/support/xml.cpp
    src/support/json_writer.cpp
    src/support/pyformat.cpp
    src/support/blas_dot.cpp
    src/support/histogram.cpp
    src/support/pynum.cpp
    src/support/log10.cpp
    src/support/npy_complex.cpp
    src/support/npy_correlate.cpp
    src/support/npy_fft.cpp
    src/support/npy_logf.cpp
    src/support/numpy_str.cpp
    src/support/pylambda.cpp
    src/support/fstring.cpp
    src/support/pyformat_round.cpp
    src/support/pysum.cpp
    src/support/sha256.cpp)
target_include_directories(calculate-plot
    PUBLIC  ${PROJECT_SOURCE_DIR}/include
    PRIVATE ${PROJECT_SOURCE_DIR}/src)
# Matplotlib's renderer, ported: its headers keep upstream's style, so they are system headers here,
target_include_directories(calculate-plot SYSTEM PRIVATE ${PROJECT_SOURCE_DIR}/src/agg ${PROJECT_SOURCE_DIR}/extern/kiwi)
set_source_files_properties(src/agg/backend_agg.cpp src/render/replay.cpp src/render/resample.cpp src/text/ft2font.cpp src/text/text_render.cpp
    src/svg/svg_renderer.cpp src/render/svg_replay.cpp src/pdf/pdf_file.cpp src/pdf/pdf_fonts.cpp src/render/pdf_replay.cpp src/ps/ps_file.cpp src/render/ps_replay.cpp
    PROPERTIES COMPILE_OPTIONS
    "-Wno-unused-parameter;-Wno-shadow;-Wno-sign-compare;-Wno-missing-field-initializers")
# pocketfft's header, vendored unmodified: GCC 13 takes a complex value it builds for unset ("may be used uninitialized")
set_source_files_properties(src/support/npy_fft.cpp PROPERTIES COMPILE_OPTIONS "$<$<CXX_COMPILER_ID:GNU>:-Wno-maybe-uninitialized>")
target_compile_definitions(calculate-plot PRIVATE CALCULATE_PLOT_VERSION="${PROJECT_VERSION}")
target_compile_options(calculate-plot PRIVATE -fno-exceptions)
target_link_libraries(calculate-plot PUBLIC calculate-plot-raqm calculate-plot-zlib calculate-plot-expat calculate-plot-zstd calculate-plot-brotli calculate-plot-qhull calculate-plot-agg PRIVATE calculate-plot-warnings)

add_library(cplot-cli STATIC cli/cli.cpp)
target_include_directories(cplot-cli PUBLIC ${PROJECT_SOURCE_DIR}/cli PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_compile_options(cplot-cli PRIVATE -fno-exceptions)
target_link_libraries(cplot-cli PUBLIC calculate-plot PRIVATE calculate-plot-warnings)

add_executable(cplot cli/main.cpp)
target_link_libraries(cplot PRIVATE cplot-cli calculate-plot-warnings)
if(EMSCRIPTEN)
    target_link_options(cplot PRIVATE -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1048576 -sNODERAWFS=1)
endif()

include(CTest)
if(BUILD_TESTING AND PROJECT_IS_TOP_LEVEL)
    add_subdirectory(tests)
endif()
