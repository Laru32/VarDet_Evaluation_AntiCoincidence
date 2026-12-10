#ifndef EXPORT_HPP
#define EXPORT_HPP

#include "event.hpp"
#include "spectra.hpp"
#include <string>

// Initialisiert Output-Datei + TTree
void InitExport(const std::string& filename);

// Schreibt EIN Event in den Analysis-TTree
void ExportEvent(const Event& ev);

// Schreibt TTree und Spektren und schließt die Datei
void FinalizeExport(const Spectra& S, double cal_p0, double cal_p1);

#endif
