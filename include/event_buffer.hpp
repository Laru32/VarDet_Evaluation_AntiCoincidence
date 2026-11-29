#pragma once

#include <array>
#include <deque>

#include "binreader.hh"
#include "event.hpp"

bool GetNextEvent(CompassBinReader& reader,
                  std::array<std::deque<Event>, 8>& buffers,
                  bool* isDetectorEvent = nullptr);
