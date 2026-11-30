#pragma once

#include <cstddef>
#include <cstdint>

namespace fh6::sources {

// Positions are PCM bytes relative to the start of the current stream.
inline std::uint64_t consumed_pcm_bytes(std::uint64_t written, std::size_t buffered) noexcept {
    return written > buffered ? written - buffered : 0;
}

inline bool metadata_due(std::uint64_t offset, std::uint64_t consumed, bool prebuffering) noexcept {
    return !prebuffering && offset <= consumed;
}

} // namespace fh6::sources
