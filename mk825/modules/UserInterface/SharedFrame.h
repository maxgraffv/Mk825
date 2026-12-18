#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace mk825::ui
{

// Start of the shared memory segment used by Window and the viewer process.
// Pixels follow at kPixelOffset, packed rows without padding.
// seq works as a seqlock: it is odd while the writer is copying a frame.
struct SharedFrameHeader
{
    std::atomic<uint32_t> seq;
    std::atomic<uint32_t> width;
    std::atomic<uint32_t> height;
    std::atomic<uint32_t> channels;
};

constexpr size_t kPixelOffset = 64;

static_assert(sizeof(SharedFrameHeader) <= kPixelOffset);
static_assert(std::atomic<uint32_t>::is_always_lock_free, "atomics must work across processes");

} // namespace mk825::ui
