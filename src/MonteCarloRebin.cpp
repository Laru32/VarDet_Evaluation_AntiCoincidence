#include "MonteCarloRebin.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

#include "TRandom3.h"

TH1D* MonteCarloRebin(
    TH1D* adc_histogram,
    double cal_p0,
    double cal_p1,
    const std::string& output_name,
    unsigned int seed)
{
    if (adc_histogram == nullptr) {
        throw std::invalid_argument("MonteCarloRebin requires an input histogram");
    }
    if (!std::isfinite(cal_p0) || !std::isfinite(cal_p1) || cal_p1 <= 0.0) {
        throw std::invalid_argument("Calibration must have finite p0 and positive finite p1");
    }

    const double maximum_energy =
        cal_p0 + cal_p1 * adc_histogram->GetXaxis()->GetXmax();
    if (!std::isfinite(maximum_energy) || maximum_energy <= 0.0) {
        throw std::invalid_argument("Calibration produces an invalid energy range");
    }

    const double upper_energy = std::ceil(maximum_energy);
    const int bins_per_kev = cal_p1 < 0.03 ? 100 : 10;
    if (upper_energy > std::numeric_limits<int>::max() / bins_per_kev) {
        throw std::overflow_error("Calibrated histogram would have too many bins");
    }

    const int number_of_bins = static_cast<int>(upper_energy) * bins_per_kev;
    const char* y_axis_title = bins_per_kev == 100
        ? "counts per 0.01 keV"
        : "counts per 0.1 keV";
    const std::string title = std::string(";#font[12]{E} / keV; ") + y_axis_title;
    TH1D* calibrated_histogram = new TH1D(
        output_name.c_str(), title.c_str(), number_of_bins, 0.0, upper_energy);
    calibrated_histogram->SetDirectory(nullptr);

    TRandom3 random(seed);
    for (int bin = 1; bin <= adc_histogram->GetNbinsX(); ++bin) {
        const auto count = static_cast<Long64_t>(
            std::llround(adc_histogram->GetBinContent(bin)));
        const double channel = adc_histogram->GetXaxis()->GetBinLowEdge(bin);
        for (Long64_t event = 0; event < count; ++event) {
            calibrated_histogram->Fill(
                cal_p0 + cal_p1 * (channel + random.Uniform()));
        }
    }

    return calibrated_histogram;
}