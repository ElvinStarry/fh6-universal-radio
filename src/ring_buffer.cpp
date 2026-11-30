#include "fh6/ring_buffer.hpp"

#include <algorithm>
#include <cstring>

namespace fh6 {

std::size_t RingBuffer::aligned_capacity(std::size_t n) noexcept {
    if (n < 4096) n = 4096;
    return (n + 3) & ~std::size_t{3};
}

RingBuffer::RingBuffer(std::size_t capacity_bytes)
    : data_{std::make_unique<std::byte[]>(aligned_capacity(capacity_bytes))},
      capacity_{aligned_capacity(capacity_bytes)} {}

std::size_t RingBuffer::readable() const noexcept {
    if (hold_.load(std::memory_order_acquire)) return 0;
    const auto read = read_pos_.load(std::memory_order_acquire);
    const auto written = write_pos_.load(std::memory_order_acquire);
    return std::min(capacity_, written - read);
}

std::size_t RingBuffer::writable() const noexcept {
    const auto read = read_pos_.load(std::memory_order_acquire);
    const auto written = write_pos_.load(std::memory_order_acquire);
    return capacity_ - std::min(capacity_, written - read);
}

std::size_t RingBuffer::write(const void* src, std::size_t n) noexcept {
    if (!src || n == 0) return 0;
    const auto w     = write_pos_.load(std::memory_order_relaxed);
    const auto r     = read_pos_.load(std::memory_order_acquire);
    const auto space = capacity_ - (w - r);
    if (space < n) return 0;

    const auto off  = w % capacity_;
    const auto tail = std::min(n, capacity_ - off);
    std::memcpy(data_.get() + off, src, tail);
    if (tail < n) std::memcpy(data_.get(), static_cast<const std::byte*>(src) + tail, n - tail);

    write_pos_.store(w + n, std::memory_order_release);
    return n;
}

std::size_t RingBuffer::read(void* dst, std::size_t n) noexcept {
    if (!dst || n == 0) return 0;
    if (hold_.load(std::memory_order_acquire)) return 0;
    if (consumer_.test_and_set(std::memory_order_acquire)) return 0;

    const auto r     = read_pos_.load(std::memory_order_relaxed);
    const auto w     = write_pos_.load(std::memory_order_acquire);
    const auto avail = w - r;
    if (avail == 0) {
        consumer_.clear(std::memory_order_release);
        return 0;
    }
    if (n > avail) n = avail;

    const auto off  = r % capacity_;
    const auto tail = std::min(n, capacity_ - off);
    std::memcpy(dst, data_.get() + off, tail);
    if (tail < n) std::memcpy(static_cast<std::byte*>(dst) + tail, data_.get(), n - tail);

    read_pos_.store(r + n, std::memory_order_release);
    consumer_.clear(std::memory_order_release);
    return n;
}

void RingBuffer::drain() noexcept {
    while (consumer_.test_and_set(std::memory_order_acquire)) {}
    read_pos_.store(write_pos_.load(std::memory_order_acquire), std::memory_order_release);
    consumer_.clear(std::memory_order_release);
}

} // namespace fh6
