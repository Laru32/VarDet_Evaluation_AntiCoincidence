#include "export.hpp"
#include "MonteCarloRebin.hpp"
#include "TDirectory.h"
#include "TFile.h"
#include "TParameter.h"
#include "TTree.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

static TFile* fout = nullptr;
static TTree* tout = nullptr;
static Event treeEvent{};

void InitExport(const std::string& filename)
{
    if (fout != nullptr) {
        throw std::logic_error("Export is already initialized");
    }

    fout = TFile::Open(filename.c_str(), "RECREATE");
    if (fout == nullptr || fout->IsZombie()) {
        delete fout;
        fout = nullptr;
        throw std::runtime_error("Could not create ROOT output file: " + filename);
    }

    fout->cd();
    tout = new TTree("Analysis", "Reduced event data");

    tout->Branch("det",         &treeEvent.det,         "det/s");
    tout->Branch("adc",         &treeEvent.adc,         "adc/s");
    tout->Branch("time",        &treeEvent.time,        "time/l");
    tout->Branch("extra",       &treeEvent.extra,       "extra/i");
    tout->Branch("pileup",      &treeEvent.pileup,      "pileup/O");
    tout->Branch("acs",         &treeEvent.acs,         "acs/O");
    tout->Branch("vibration",   &treeEvent.vibration,    "vibration/O");
    tout->Branch("acs_Nplates", &treeEvent.acs_Nplates, "acs_Nplates/I");
    tout->Branch("acs_det",     treeEvent.acs_det,      "acs_det[8]/I");
    tout->Branch("acs_dt",      treeEvent.acs_dt,       "acs_dt[8]/D");
}

void ExportEvent(const Event& ev)
{
    if (tout == nullptr) {
        throw std::logic_error("Export is not initialized");
    }

    treeEvent = ev;

    tout->Fill();
}

void FinalizeExport(const Spectra& S, double cal_p0, double cal_p1,
                    const RunTiming& timing)
{
    if (fout == nullptr || tout == nullptr) {
        throw std::logic_error("Export is not initialized");
    }
    if (!timing.hasDetectorEvents) {
        throw std::runtime_error("Cannot determine run duration: no detector events");
    }

    constexpr double secondsPerPicosecond = 1e-12;
    const double liveTimeSeconds =
        static_cast<double>(timing.lastDetectorTimestamp -
                            timing.firstDetectorTimestamp) * secondsPerPicosecond;
    if (!std::isfinite(liveTimeSeconds) || liveTimeSeconds <= 0.0) {
        throw std::runtime_error("Cannot create time-normalized spectra: run duration is zero");
    }
    const double timeBins = std::ceil(liveTimeSeconds);
    if (timeBins > std::numeric_limits<int>::max()) {
        throw std::overflow_error("Run duration is too long for the time histogram");
    }

    fout->cd();
    TDirectory* raw_directory = fout->mkdir("raw");
    TDirectory* calibrated_directory = fout->mkdir("calib");
    if (raw_directory == nullptr || calibrated_directory == nullptr) {
        throw std::runtime_error("Could not create raw/ and calib/ ROOT directories");
    }

    const std::vector<TH1D*> spectra = {
        S.h_raw,
        S.h_cc_Full_acs,
        S.h_cc_inMPL_acs,
        S.h_acs_MPL,
        S.h_vibration,
        S.h_pileup
    };

    raw_directory->cd();
    for (TH1D* spectrum : spectra) {
        spectrum->Write();
    }

    const int numberOfTimeBins = std::max(1, static_cast<int>(timeBins));
    TH1D h_t("h_t", "Detector events over run time;Time since run start (s);Events",
             numberOfTimeBins, 0.0, liveTimeSeconds);
    h_t.SetDirectory(nullptr);
    for (const auto& bin : timing.eventsPerSecond) {
        const double binCenter = static_cast<double>(bin.first) + 0.5;
        const double time = std::min(binCenter, std::nextafter(liveTimeSeconds, 0.0));
        const int histogramBin = h_t.FindBin(time);
        const double count = static_cast<double>(bin.second);
        const double updatedCount = h_t.GetBinContent(histogramBin) + count;
        h_t.SetBinContent(histogramBin, updatedCount);
        h_t.SetBinError(histogramBin, std::sqrt(updatedCount));
    }
    h_t.SetEntries(static_cast<double>(timing.detectorEventCount));
    h_t.Write();

    TH1D* h_ccs = static_cast<TH1D*>(S.h_raw->Clone("h_ccs"));
    h_ccs->SetDirectory(nullptr);
    h_ccs->SetTitle("Raw spectrum per second;ADC channel;Events / s");
    h_ccs->Scale(1.0 / liveTimeSeconds);
    h_ccs->Write();
    delete h_ccs;

    calibrated_directory->cd();
    for (TH1D* spectrum : spectra) {
        const std::string calibrated_name = spectrum == S.h_raw
            ? "h_ce"
            : std::string(spectrum->GetName()) + "_ce";
        TH1D* calibrated_spectrum =
            MonteCarloRebin(spectrum, cal_p0, cal_p1, calibrated_name);
        calibrated_spectrum->Write();
        if (spectrum == S.h_raw) {
            TH1D* h_ces = static_cast<TH1D*>(calibrated_spectrum->Clone("h_ces"));
            h_ces->SetDirectory(nullptr);
            h_ces->SetTitle("Calibrated spectrum per second;#font[12]{E} / keV;Events / s");
            h_ces->Scale(1.0 / liveTimeSeconds);
            h_ces->Write();
            delete h_ces;
        }
        delete calibrated_spectrum;
    }

    fout->cd();
    TParameter<double> livetime("livetime_seconds", liveTimeSeconds);
    livetime.Write();
    tout->Write();
    fout->Close();
    fout = nullptr;
    tout = nullptr;
}
