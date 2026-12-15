#include "export.hpp"
#include "MonteCarloRebin.hpp"
#include "TDirectory.h"
#include "TFile.h"
#include "TTree.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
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

void FinalizeExport(Spectra& S, double cal_p0, double cal_p1)
{
    if (fout == nullptr || tout == nullptr) {
        throw std::logic_error("Export is not initialized");
    }

    fout->cd();
    TDirectory* raw_directory = fout->mkdir("raw");
    TDirectory* calibrated_directory = fout->mkdir("calib");
    TDirectory* rate_directory = fout->mkdir("insec");
    if (raw_directory == nullptr || calibrated_directory == nullptr ||
        rate_directory == nullptr) {
        throw std::runtime_error("Could not create raw/, calib/, and insec/ ROOT directories");
    }

    const std::vector<TH1D*> spectra = {
        S.h_raw,
        S.h_cc_Full_acs,
        S.h_cc_inMPL_acs,
        S.h_acs_MPL,
        S.h_vibration,
        S.h_pileup
    };

    constexpr std::uint64_t picosecondsPerTenSeconds = 10'000'000'000'000ULL;
    const std::uint64_t durationTicks = S.hasTimeEvents
        ? S.lastTimestamp - S.firstTimestamp
        : 0;
    const std::uint64_t numberOfTimeBins = S.hasTimeEvents
        ? std::max<std::uint64_t>(
              1, durationTicks / picosecondsPerTenSeconds +
                     (durationTicks % picosecondsPerTenSeconds != 0))
        : 1;
    const double runDurationSeconds =
        static_cast<double>(durationTicks) * 1e-12;
    if (!std::isfinite(runDurationSeconds) || runDurationSeconds <= 0.0) {
        throw std::runtime_error("Cannot create events-per-second spectra for a zero-duration run");
    }
    if (numberOfTimeBins > static_cast<std::uint64_t>(std::numeric_limits<int>::max())) {
        throw std::overflow_error("Run duration is too long for the 10-second time histogram");
    }
    const int timeBins = static_cast<int>(numberOfTimeBins);
    S.h_t = new TH1D(
        "h_t", "Detector events over run time;Time since first event (s);Events",
        timeBins, 0.0, static_cast<double>(timeBins) * 10.0);
    S.h_t->SetDirectory(nullptr);
    for (const auto& bin : S.eventsPerTenSeconds) {
        const auto zeroBasedBin = std::min(bin.first, numberOfTimeBins - 1);
        const int histogramBin = static_cast<int>(zeroBasedBin) + 1;
        const double count = static_cast<double>(bin.second);
        S.h_t->SetBinContent(histogramBin, count);
        S.h_t->SetBinError(histogramBin, std::sqrt(count));
    }
    S.h_t->SetEntries(static_cast<double>(S.detectorEventCount));

    raw_directory->cd();
    for (TH1D* spectrum : spectra) {
        spectrum->Write();
    }
    S.h_t->Write();

    calibrated_directory->cd();
    for (TH1D* spectrum : spectra) {
        const std::string calibrated_name = spectrum == S.h_raw
            ? "h_ce"
            : std::string(spectrum->GetName()) + "_ce";
        TH1D* calibrated_spectrum =
            MonteCarloRebin(spectrum, cal_p0, cal_p1, calibrated_name);
        calibrated_spectrum->Write();

        rate_directory->cd();
        TH1D* rate_spectrum =
            static_cast<TH1D*>(calibrated_spectrum->Clone(calibrated_name.c_str()));
        rate_spectrum->SetDirectory(nullptr);
        rate_spectrum->Scale(1.0 / runDurationSeconds);
        rate_spectrum->GetYaxis()->SetTitle("Events / s per bin");
        rate_spectrum->Write();
        delete rate_spectrum;

        calibrated_directory->cd();
        delete calibrated_spectrum;
    }
    S.h_t->Write();
    rate_directory->cd();
    S.h_t->Write();

    fout->cd();
    tout->Write();
    fout->Close();
    fout = nullptr;
    tout = nullptr;
}
