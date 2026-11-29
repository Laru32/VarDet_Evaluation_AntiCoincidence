#include "export.hpp"
#include "TFile.h"
#include "TTree.h"

#include <stdexcept>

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

void FinalizeExport(const Spectra& S)
{
    if (fout == nullptr || tout == nullptr) {
        throw std::logic_error("Export is not initialized");
    }

    fout->cd();
    S.h_raw->Write();
    S.h_cc_Full_acs->Write();
    S.h_cc_inMPL_acs->Write();
    S.h_acs_MPL->Write();
    S.h_vibration->Write();
    S.h_pileup->Write();
    tout->Write();
    fout->Close();
    fout = nullptr;
    tout = nullptr;
}
