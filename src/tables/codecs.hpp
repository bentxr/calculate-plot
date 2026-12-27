#pragma once
// What the pages of Parquet files and the buffers of Arrow files are compressed with.

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace calculate_plot::tables {

enum class Codec { None, Snappy, Gzip, Brotli, Zstandard, Lz4Block, Lz4Frame, Lz4Hadoop };

// The `size` bytes that were compressed; nothing when it does not hold just as many, or is damaged.
std::optional<std::string> decompressed(Codec codec, std::string_view bytes, std::size_t size);

}  // namespace calculate_plot::tables
