#ifndef EXPORT_HPP
#define EXPORT_HPP

#include "event.hpp"
#include "spectra.hpp"
#include <cstdint>
#include <map>
#include <string>

struct RunTiming {
    bool hasDetectorEvents = false;
    std::uint64_t firstDetectorTimestamp = 0;
    std::uint64_t lastDetectorTimestamp = 0;
    std::uint64_t detectorEventCount = 0;
    std::map<std::uint64_t, std::uint64_t> eventsPerSecond;
};

// Initialisiert Output-Datei + TTree
void InitExport(const std::string& filename);

// Schreibt EIN Event in den Analysis-TTree
void ExportEvent(const Event& ev);

// Schreibt TTree und Spektren und schließt die Datei
void FinalizeExport(const Spectra& S, double cal_p0, double cal_p1,
                    const RunTiming& timing);

#endif
