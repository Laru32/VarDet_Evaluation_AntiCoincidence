#include "cuts.hpp"
#include <cmath>
#include "binreader.hh"

int NChargeClouds(const Event& ev, int numSamples, CompassBinReader& reader) {
    std::uint32_t Npulse = 0;
        const int baselineSamples = std::min(numSamples, 10);
        double baseline = 0.0;
        for (int j = 0; j < baselineSamples; ++j) {
            baseline += reader.GetWaveformSample(j);
        }
        if (baselineSamples > 0) {
            baseline /= baselineSamples;
        }

        double noiseVariance = 0.0;
        for (int j = 0; j < baselineSamples; ++j) {
            const double deviation = reader.GetWaveformSample(j) - baseline;
            noiseVariance += deviation * deviation;
        }
        const double noiseThreshold =
            baselineSamples > 0 ? 3.0 * std::sqrt(noiseVariance / baselineSamples) : 0.0;
        const double pulseEndThreshold = noiseThreshold * 0.5;

        bool pulseActive = false;
        for (int j = baselineSamples; j < numSamples; ++j) {
            const double amplitude =
                static_cast<double>(reader.GetWaveformSample(j)) - baseline;
            if (!pulseActive && amplitude > noiseThreshold) {
                ++Npulse;
                pulseActive = true;
            } else if (pulseActive && amplitude <= pulseEndThreshold) {
                pulseActive = false;
            }
        }
        return Npulse;
    }