#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>

#include "binreader.hh"
#include "event.hpp"
#include "export.hpp"
#include "cuts.hpp"
#include "spectra.hpp"
#include "event_buffer.hpp"
#include "process_monitor.hpp"


int main(int argc, char** argv)
{   
    // Check for the correct number of command-line arguments
    // Maybe set a default output filename if not provided
    if (argc < 2) {
        std::cerr << "Usage: ./analysis <path/to/RAW/> [output.root]" << std::endl;
        return 1;
    }

    // Initialize the process monitor to track RAM usage and detector events
    ProcessMonitor monitor;

    // Initialize the CompassBinReader, maybe with the first file having a header
    CompassBinReader reader(argv[1], true /* first file has header */);
    
    // Initialize the output file for analysis results
    const std::string outputFilename = argc >= 3 ? argv[2] : "analysis_output.root";
    InitExport(outputFilename);

    //Initialize the spectra structure to hold histograms
    Spectra spectra;
    InitSpectra(spectra);


    //create a buffer for each channel to store events
    const int NChannels = 8; // Assuming 8 channels, adjust as needed
    std::array<std::deque<Event>, NChannels> buffers;

    //Define treshold value for Plates. 
    //                                     Det(0)  1     2     3     4     5     6     7
    std::array<double, 8> Ethresh =     {0.0,    10.0,  10.0, 10.0, 10.0, 10.0, 10.0, 0.0};
    std::array<bool, 8> Channel_usage = {true ,  false, true, true, true, true, true, false};


    // Continue reading events and filling buffers until End of File
    bool eof = false;

    const auto readNextEvent = [&]() {
        bool isDetectorEvent = false;
        const bool hasEvent = GetNextEvent(reader, buffers, &isDetectorEvent);
        if (isDetectorEvent) {
            monitor.RecordDetectorEvent();
        }
        return hasEvent;
    };

    ////////////////////////// Main event processing loop //////////////////////////
    //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    ////////////////////////////////////////////////////////////////////////////////

    // Process events in order of timestamp as long as there are events in the buffers 
    // and we haven't reached the end of the file
    while (!eof || !buffers[0].empty()) {

        // Initialize 
        Event DetectorEvent;
        Event PlateEvent;

        // Get the next event from the detector channel (channel 0) and remove it from the buffer
        // If the buffer is empty, try to read more events from the file
        if (!buffers[0].empty()) {
            DetectorEvent = buffers[0].front();
            buffers[0].pop_front();
        } else {
            eof = !readNextEvent();
            continue; // Skip to the next iteration if no events are available
        }

        // Process events from the other channels (1 to 7) and check for coincidences with the DetectorEvent
        for (int i = 1; i < NChannels; i++) {

            // Skip channels that are not used
            if (!Channel_usage[i]) {
                continue; 
            }

            while (1) {
                //  lade neue events bis sie zu weit in der zukunft liegen oder die buffer leer sind
                if (buffers[i].empty()) {
                    if (eof) break;
                    eof = !readNextEvent();
                    continue;
                }
                PlateEvent = buffers[i].front();

                //Threshold cut for the PlateEvent energy
                if (PlateEvent.adc < Ethresh[i]) {
                    buffers[i].pop_front();
                    continue;
                }

                // Calculate the time difference between the PlateEvent and the DetectorEvent
                // Determine which event occurred earlier and calculate the absolute time difference
                // implement a way to handle unsigned integer overflow when calculating the time difference
                const bool plateEarlier = PlateEvent.time < DetectorEvent.time;
                const std::uint64_t delta = plateEarlier
                    ? DetectorEvent.time - PlateEvent.time
                    : PlateEvent.time - DetectorEvent.time;
                constexpr std::uint64_t coincidenceWindow = 2'000'000;
                // Check if the PlateEvent is to far in the past 
                if (plateEarlier && delta >= coincidenceWindow) {
                    buffers[i].pop_front();
                } 
                // Check if the PlateEvent is within the coincidence window
                else if (delta < coincidenceWindow) {
                    const double dt = plateEarlier
                        ? -static_cast<double>(delta)
                        : static_cast<double>(delta);
                    DetectorEvent.acs = true;
                    if (!DetectorEvent.acs_det[i] > 0){
                        DetectorEvent.acs_Nplates++;
                    }
                    DetectorEvent.acs_det[i]++;
                    DetectorEvent.acs_dt[i] = dt;
                    buffers[i].pop_front();
                // if the PlateEvent is to far in the future, we can break the loop 
                // and move on to the next DetectorEvent
                }
                else{
                    break;
                }
            }
        }

        // Füllt Detektorevent nach gewünschten Cuts in die Spektren und exportiert es in die Output-Datei
        // Lookup function defition in spectra.cpp
        AccumulateSpectra(spectra, DetectorEvent);
        // Füllt Detektorevent in den Analysis-TTree und exportiert es in die Output-Datei
        // Lookup function defition in export.cpp
        ExportEvent(DetectorEvent);
    }

    FinalizeExport(spectra);
}