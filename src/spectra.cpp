#include "spectra.hpp"

void InitSpectra(Spectra& S)
{
    constexpr int adcChannels = 16383;
    S.raw = new TH1D("raw", "Raw ADC;ADC channel;Events",
                     adcChannels, 0, adcChannels);
    S.withoutACSFlag = new TH1D("withoutACSFlag", "Events without ACS flag;ADC channel;Events", adcChannels, 0, adcChannels);
    S.outsidePlateMultiplicityCut = new TH1D(
        "outsidePlateMultiplicityCut",
        "Events not satisfying 1 <= ACS plates <= 2;ADC channel;Events",
        adcChannels, 0, adcChannels);
    S.withinPlateMultiplicityCut = new TH1D(
        "withinPlateMultiplicityCut",
        "Events satisfying 1 <= ACS plates <= 2;ADC channel;Events",
        adcChannels, 0, adcChannels);
}

void AccumulateSpectra(Spectra& S, const Event& ev)
{
    S.raw->Fill(ev.adc);


    if (!ev.acs) {
        S.withoutACSFlag->Fill(ev.adc);
    }

    const bool withinPlateMultiplicityCut =
        ev.acs_Nplates > 0 && ev.acs_Nplates <= 2;

    if (withinPlateMultiplicityCut) {
        S.withinPlateMultiplicityCut->Fill(ev.adc);
    } else {
        S.outsidePlateMultiplicityCut->Fill(ev.adc);
    }
}
