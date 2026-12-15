#ifndef SPECTRA_HPP
#define SPECTRA_HPP

#include "event.hpp"
#include "TH1D.h"

#include <cstdint>
#include <map>

struct Spectra {
    TH1D* h_raw = nullptr;
    TH1D* h_cc_Full_acs = nullptr;
    TH1D* h_cc_inMPL_acs = nullptr;
    TH1D* h_acs_MPL = nullptr;
    TH1D* h_vibration = nullptr;
    TH1D* h_pileup = nullptr;
    TH1D* h_t = nullptr;

    bool hasTimeEvents = false;
    std::uint64_t firstTimestamp = 0;
    std::uint64_t lastTimestamp = 0;
    std::uint64_t detectorEventCount = 0;
    std::map<std::uint64_t, std::uint64_t> eventsPerTenSeconds;
};

void InitSpectra(Spectra& S);
void AccumulateSpectra(Spectra& S, const Event& ev);

#endif
