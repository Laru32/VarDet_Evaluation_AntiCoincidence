#ifndef SPECTRA_HPP
#define SPECTRA_HPP

#include "event.hpp"
#include "TH1D.h"

struct Spectra {
    TH1D* h_raw = nullptr;
    TH1D* h_cc_Full_acs = nullptr;
    TH1D* h_cc_inMPL_acs = nullptr;
    TH1D* h_acs_MPL = nullptr;
    TH1D* h_vibration = nullptr;
    TH1D* h_pileup = nullptr;
};

void InitSpectra(Spectra& S);
void AccumulateSpectra(Spectra& S, const Event& ev);

#endif
