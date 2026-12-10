#ifndef MONTE_CARLO_REBIN_HPP
#define MONTE_CARLO_REBIN_HPP

#include <string>
#include "TH1D.h"

TH1D* MonteCarloRebin(
    TH1D* adc_histogram,
    double cal_p0,
    double cal_p1,
    const std::string& output_name,
    unsigned int seed = 4357);

#endif
