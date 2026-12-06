#include "event_buffer.hpp"

#include <cstdint>

bool GetNextEvent(CompassBinReader& reader,
                  std::array<std::deque<Event>, 8>& buffers,
                  bool* isDetectorEvent)
{
    if (isDetectorEvent) {
        *isDetectorEvent = false;
    }

    std::uint16_t channel;
    std::uint64_t timestamp;
    std::uint16_t energy;
    std::uint32_t flags;
    char waveformCode;
    std::uint32_t numSamples;

    if (reader.GetEvent(&channel, &timestamp, &energy, &flags,
                        &waveformCode, &numSamples)) {
        if (isDetectorEvent) {
            *isDetectorEvent = channel == 0;
        }

        Event ev{};
        ev.det = channel;
        ev.time = timestamp;
        ev.adc = energy;
        ev.extra = flags;
        ev.pileup = (flags & 0x8000) != 0;

        buffers[channel].push_back(ev);
        return true;
    }
    return false;
}
