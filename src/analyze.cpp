#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include "binreader.hh"
#include "event.hpp"
#include "export.hpp"
#include "cuts.hpp"
#include "spectra.hpp"
#include "event_buffer.hpp"
#include "process_monitor.hpp"

namespace {

bool ParseFiniteDouble(const char* text, double& value)
{
    errno = 0;
    char* end = nullptr;
    value = std::strtod(text, &end);
    return errno != ERANGE && end != text && *end == '\0' && std::isfinite(value);
}

}

int main(int argc, char** argv)
{   
    if (argc != 6) {
        std::cerr << "Usage: ./analysis <Detector_name> <path/to/run/> "
                     "<output.root> <p0> <p1>" << std::endl;
        return 1;
    }

    double cal_p0 = 0.0;
    double cal_p1 = 0.0;
    if (!ParseFiniteDouble(argv[4], cal_p0) ||
        !ParseFiniteDouble(argv[5], cal_p1) ||
        cal_p1 <= 0.0) {
        std::cerr << "Error: p0 and p1 must be finite numbers and p1 must be positive."
                  << std::endl;
        return 1;
    }

    // Initialize the process monitor to track RAM usage and detector events
    ProcessMonitor monitor;

    // Initialize the CompassBinReader, maybe with the first file having a header
    CompassBinReader reader(argv[2], true /* first file has header */);
    
    // Initialize the output file for analysis results
    const std::string outputFilename = argv[3];
    InitExport(outputFilename);

    //Initialize the spectra structure to hold histograms
    Spectra spectra;
    InitSpectra(spectra);


    //create a buffer for each channel to store events
    const int NChannels = 8; // Assuming 8 channels, adjust as needed

    //std::deque (double-ended queue) is an indexed sequence container
    //that allows fast insertion and deletion at both its beginning and its end. 
    // In addition, insertion and deletion at either end of a deque never invalidates 
    // pointers or references to the rest of the elements. 
    std::array<std::deque<Event>, NChannels> buffers;

    //Define treshold value for Plates and which channels are used for the analysis
    std::array<double, 8> Ethresh; 
    std::array<bool, 8> Channel_usage;
    std::uint64_t coincidenceWindow;
    std::uint64_t vibrationWindow;

    //Implement different detector setups based on the first command line argument
    const std::string detectorName = argv[1];

    if (detectorName == "TU1") {
        //                 Det(0)  1      2      3     4      5     6     7
        Ethresh =         {0.0,    10.0,  1120., 640., 1280., 640., 640., 0.0};
        Channel_usage =   {true,   false, true,  true, true,  true, true, false};
        coincidenceWindow = 2e6;
        vibrationWindow =   4e6;
    } else if (detectorName == "TU2") {
        //                 Det(0)  1      2     3     4     5     6     7
        Ethresh =         {0.0,    10.0,  10.0, 10.0, 10.0, 10.0, 10.0, 0.0};
        Channel_usage =   {true,   false, true, true, true, true, true, false};
        coincidenceWindow = 2e6; 
        vibrationWindow =   4e6;
    } else {
        std::cerr << "Unknown detector name: " << detectorName << std::endl;
        return 1;
    }
    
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


    // Initialize a variable to keep track of the previous DetectorEvent for vibration detection
    bool has_previous_event = false;
    Event DetectorEvent_prev;
    RunTiming timing;
    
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

        if (!timing.hasDetectorEvents) {
            timing.hasDetectorEvents = true;
            timing.firstDetectorTimestamp = DetectorEvent.time;
        } else if (DetectorEvent.time < timing.lastDetectorTimestamp) {
            throw std::runtime_error("Detector timestamps are not monotonically increasing");
        }
        timing.lastDetectorTimestamp = DetectorEvent.time;
        ++timing.detectorEventCount;
        constexpr std::uint64_t picosecondsPerSecond = 1'000'000'000'000ULL;
        const std::uint64_t elapsedTicks =
            DetectorEvent.time - timing.firstDetectorTimestamp;
        ++timing.eventsPerSecond[elapsedTicks / picosecondsPerSecond];

        // Check for vibration events based on the time difference between the current and previous DetectorEvent
        if (has_previous_event && DetectorEvent.time - DetectorEvent_prev.time < vibrationWindow) {
            DetectorEvent.vibration = true;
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

        //Load the last DetectorEvent into the previous event variable for comparison in the next iteration
        DetectorEvent_prev = DetectorEvent;
        has_previous_event = true;

        // Füllt Detektorevent nach gewünschten Cuts in die Spektren und exportiert es in die Output-Datei
        // Lookup function defition in spectra.cpp
        AccumulateSpectra(spectra, DetectorEvent);
        // Füllt Detektorevent in den Analysis-TTree und exportiert es in die Output-Datei
        // Lookup function defition in export.cpp
        ExportEvent(DetectorEvent);
    }

    FinalizeExport(spectra, cal_p0, cal_p1, timing);
}