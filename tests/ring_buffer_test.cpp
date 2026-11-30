#include "fh6/ring_buffer.hpp"

#include <array>
#include <cassert>
#include <cstddef>
#include <vector>

int main() {
    fh6::RingBuffer ring(10001);
    assert(ring.capacity() == 10004);
    std::vector<std::byte> input(9000);
    for (std::size_t i = 0; i < input.size(); ++i) input[i] = std::byte(i % 251);
    assert(ring.write(input.data(), input.size()) == input.size());
    std::vector<std::byte> first(8000);
    assert(ring.read(first.data(), first.size()) == first.size());
    for (std::size_t i = 0; i < first.size(); ++i) assert(first[i] == input[i]);
    assert(ring.write(input.data(), 8000) == 8000);
    std::vector<std::byte> wrapped(9000);
    assert(ring.read(wrapped.data(), wrapped.size()) == wrapped.size());
    for (std::size_t i = 0; i < 1000; ++i) assert(wrapped[i] == input[i + 8000]);
    for (std::size_t i = 0; i < 8000; ++i) assert(wrapped[i + 1000] == input[i]);
    assert(ring.write(input.data(), 4000) == 4000);
    ring.set_hold(true);
    assert(ring.readable() == 4000);
    assert(ring.read(first.data(), 1000) == 0);
    assert(ring.readable() == 4000);
    ring.set_hold(false);
    assert(ring.read(first.data(), 1000) == 1000);
    assert(ring.readable() == 3000);
    ring.drain();
    assert(ring.readable() == 0);
}
