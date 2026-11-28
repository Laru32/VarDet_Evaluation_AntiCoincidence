#ifndef CUTS_HPP
#define CUTS_HPP

#include "event.hpp"
#include "binreader.hh"

int NChargeClouds(const Event& ev, int numSamples, CompassBinReader& reader);

double AE(const Event& ev, int numSamples, CompassBinReader& reader);

#endif
