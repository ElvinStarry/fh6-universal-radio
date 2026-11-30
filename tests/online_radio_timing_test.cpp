#include "fh6/online_radio_timing.hpp"
#include "fh6/ring_buffer.hpp"

#include <cassert>
#include <cstddef>
#include <vector>

int main() {
    constexpr std::size_t second = 192000;
    fh6::RingBuffer ring(3 * second);
    std::vector<std::byte> pcm(2 * second);
    std::vector<std::byte> output(second);
    std::uint64_t written = 0;
    const auto consumed = [&] { return fh6::sources::consumed_pcm_bytes(written, ring.readable()); };
    const auto due = [&](std::uint64_t offset) {
        return fh6::sources::metadata_due(offset, consumed(), ring.held());
    };

    ring.set_hold(true);
    assert(!due(0)); // An initial title waits until prebuffering ends.
    assert(ring.write(pcm.data(), pcm.size()) == pcm.size());
    written += pcm.size();
    assert(!due(0));
    assert(!due(second));
    ring.set_hold(false);
    assert(due(0));
    assert(!due(second));
    assert(ring.read(output.data(), second / 2) == second / 2);
    assert(!due(second));

    ring.set_hold(true); // A network stall must not advance a title at the boundary.
    assert(!due(second / 2));
    assert(ring.read(output.data(), second / 2) == 0);
    ring.set_hold(false);
    assert(due(second / 2));
    assert(ring.read(output.data(), second / 2) == second / 2);
    assert(due(second));
}
