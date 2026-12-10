#include "spectra.hpp"

void InitSpectra(Spectra& S)
{
    constexpr int adcChannels = 16383;
    //create raw spectrum histogram
    S.h_raw = new TH1D("h_raw", "Raw ADC;ADC channel;Events", adcChannels, 0, adcChannels);
    //create histogram for events without ACS flag(without Muon - coincidences)
    S.h_cc_Full_acs = new TH1D("h_cc_Full_acs", "Events with full ACS;ADC channel;Events", adcChannels, 0, adcChannels);
    //create histogram for events outside the plate multiplicity cut (outside 1 <= ACS plates <= 2)
    S.h_cc_inMPL_acs = new TH1D("h_cc_inMPL_acs", "Events not satisfying 1 <= ACS plates <= 2;ADC channel;Events", adcChannels, 0, adcChannels);
    //create histogram for events within the plate multiplicity cut (within 1 <= ACS plates <= 2)
    S.h_acs_MPL = new TH1D("h_acs_MPL", "Events satisfying 1 <= ACS plates <= 2;ADC channel;Events", adcChannels, 0, adcChannels);
    //create histogram for events with vibration flag
    S.h_vibration = new TH1D("h_vibration", "Events with vibration flag;ADC channel;Events", adcChannels, 0, adcChannels);
    //create histogram for events with pileup flag
    S.h_pileup = new TH1D("h_pileup", "Events with pileup flag;ADC channel;Events", adcChannels, 0, adcChannels);

    S.h_raw->SetDirectory(nullptr);
    S.h_cc_Full_acs->SetDirectory(nullptr);
    S.h_cc_inMPL_acs->SetDirectory(nullptr);
    S.h_acs_MPL->SetDirectory(nullptr);
    S.h_vibration->SetDirectory(nullptr);
    S.h_pileup->SetDirectory(nullptr);
}

void AccumulateSpectra(Spectra& S, const Event& ev)
{
    // Fill the raw spectrum histogram with the ADC value of the event
    S.h_raw->Fill(ev.adc);

    // Fill the histogram for events without ACS flag (without Muon - coincidences)
    if (!ev.acs) {
        S.h_cc_Full_acs->Fill(ev.adc);
    }

    // Fill the histogram for events outside the plate multiplicity cut (outside 1 <= ACS plates <= 2)
    // and the histogram for events within the plate multiplicity cut (within 1 <= ACS plates <= 2)
    const bool withinPlateMultiplicityCut =
        ev.acs_Nplates > 0 && ev.acs_Nplates <= 2;

    // Fill the appropriate histogram based on whether the event is within the plate multiplicity cut
    if (withinPlateMultiplicityCut) {
        S.h_acs_MPL->Fill(ev.adc);
    } else {
        S.h_cc_inMPL_acs->Fill(ev.adc);
    }

    // Fill the histogram for events with vibration flag
    if (ev.vibration) {
        S.h_vibration->Fill(ev.adc);    
    }
    // Fill the histogram for events with pileup flag
    if (ev.pileup) {
        S.h_pileup->Fill(ev.adc);   
    }
}
