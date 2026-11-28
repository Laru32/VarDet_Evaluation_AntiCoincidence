#ifndef SPECTRA_HPP
#define SPECTRA_HPP

#include "event.hpp"
#include "TH1D.h"

struct Spectra {
    TH1D* raw = nullptr;
    TH1D* withoutACSFlag = nullptr;
    TH1D* outsidePlateMultiplicityCut = nullptr;
    TH1D* withinPlateMultiplicityCut = nullptr;
};

void InitSpectra(Spectra& S);
void AccumulateSpectra(Spectra& S, const Event& ev);

#endif
