#pragma once
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>

class CompassBinReader {
public:
    std::FILE* fin = nullptr;
    std::string directory;
    std::vector<std::string> binfilenames;
    int ifile = 0;
    int stopfile = -1;
    bool waveform_samples_present = false;
    std::vector<std::int16_t> Sample;
    int n = 0;

    CompassBinReader(std::string run_directory, bool first_file_header_present = true);
    ~CompassBinReader();
    CompassBinReader(const CompassBinReader&) = delete;
    CompassBinReader& operator=(const CompassBinReader&) = delete;
    void SetFileNum(int file_start, int file_num);
    bool GetEvent(std::int16_t* Channel, std::int64_t* TimeStamp,
                  std::int16_t* Energy_ch, std::uint32_t* Flags,
                  char* optWaveformCode = nullptr,
                  std::int32_t* optNumSamples = nullptr);
    std::int16_t GetWaveformSample(int i);
private:
    bool first_file_header_present_;
    void OpenFile();
};
