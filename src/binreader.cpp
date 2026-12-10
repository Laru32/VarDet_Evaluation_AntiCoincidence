#include "binreader.hh"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;
namespace {
bool NaturalLess(const std::string& lhs, const std::string& rhs) {
    std::size_t i = 0;
    std::size_t j = 0;
    while (i < lhs.size() && j < rhs.size()) {
        const auto left = static_cast<unsigned char>(lhs[i]);
        const auto right = static_cast<unsigned char>(rhs[j]);
        if (std::isdigit(left) && std::isdigit(right)) {
            std::size_t left_end = i;
            std::size_t right_end = j;
            while (left_end < lhs.size() &&
                   std::isdigit(static_cast<unsigned char>(lhs[left_end]))) ++left_end;
            while (right_end < rhs.size() &&
                   std::isdigit(static_cast<unsigned char>(rhs[right_end]))) ++right_end;

            std::size_t left_significant = i;
            std::size_t right_significant = j;
            while (left_significant < left_end && lhs[left_significant] == '0') ++left_significant;
            while (right_significant < right_end && rhs[right_significant] == '0') ++right_significant;

            const auto left_digits = left_end - left_significant;
            const auto right_digits = right_end - right_significant;
            if (left_digits != right_digits) return left_digits < right_digits;
            const int comparison = lhs.compare(left_significant, left_digits,
                                               rhs, right_significant, right_digits);
            if (comparison != 0) return comparison < 0;

            const auto left_width = left_end - i;
            const auto right_width = right_end - j;
            if (left_width != right_width) return left_width < right_width;
            i = left_end;
            j = right_end;
            continue;
        }
        if (left != right) return left < right;
        ++i;
        ++j;
    }
    return i == lhs.size() && j != rhs.size();
}

template<class T> void Read(std::FILE* f, T& value) {
    if (std::fread(&value, 1, sizeof(value), f) != sizeof(value))
        throw std::runtime_error("Truncated BIN record");
}
}

CompassBinReader::CompassBinReader(std::string run_directory, bool first_file_header_present)
    : first_file_header_present_(first_file_header_present) {
    directory = (fs::path(run_directory) / "RAW").string() + "/";
    waveform_samples_present = !first_file_header_present_;
    for (const auto& entry : fs::directory_iterator(directory)) {
        if (entry.is_regular_file() &&
            (entry.path().extension() == ".BIN" || entry.path().extension() == ".bin"))
            binfilenames.push_back(entry.path().filename().string());
    }
    std::sort(binfilenames.begin(), binfilenames.end(), NaturalLess);
    if (binfilenames.empty()) throw std::runtime_error("No BIN files in " + directory);
    OpenFile();
}

CompassBinReader::~CompassBinReader() {
    if (fin) std::fclose(fin);
}

void CompassBinReader::OpenFile() {
    if (fin) { std::fclose(fin); fin = nullptr; }
    fin = std::fopen((directory + binfilenames.at(ifile)).c_str(), "rb");
    if (!fin) throw std::runtime_error("Cannot open " + binfilenames.at(ifile));
    try {
        if (ifile == 0 && first_file_header_present_) {
            std::uint16_t header;
            Read(fin, header);
            // Only the original reader's energy layout is supported.
            if (!(header & 1) || (header & 6))
                throw std::runtime_error("Unsupported BIN energy field layout");
            waveform_samples_present = (header & 8) != 0;
        }
    } catch (...) { std::fclose(fin); fin = nullptr; throw; }
}

void CompassBinReader::SetFileNum(int file_start, int file_num) {
    if (file_start < 0 || static_cast<std::size_t>(file_start) >= binfilenames.size())
        throw std::out_of_range("Invalid starting file");
    ifile = file_start;
    stopfile = file_num > 0 ? file_start + std::min(file_num, static_cast<int>(binfilenames.size()) - file_start) : -1;
    OpenFile();
    n = 0;
}

bool CompassBinReader::GetEvent(std::int16_t* Channel, std::int64_t* TimeStamp,
                                std::int16_t* Energy_ch, std::uint32_t* Flags,
                                char* optWaveformCode, std::int32_t* optNumSamples) {
    if (!fin) return false;
    if (!Channel || !TimeStamp || !Energy_ch || !Flags)
        throw std::invalid_argument("Null event output pointer");
    std::int16_t Board;
    while (true) {
        auto bytes = std::fread(&Board, 1, sizeof(Board), fin);
        if (bytes == sizeof(Board)) break;
        if (bytes != 0 || std::ferror(fin)) throw std::runtime_error("Truncated BIN record or read error");
        std::cout << "Reached end of file " << binfilenames[ifile] << ", read " << n << " events\n";
        ++ifile;
        if ((stopfile >= 0 && ifile >= stopfile) || static_cast<std::size_t>(ifile) >= binfilenames.size()) {
            std::fclose(fin); fin = nullptr; return false;
        }
        OpenFile();
    }
    Read(fin, *Channel);
    Read(fin, *TimeStamp);
    Read(fin, *Energy_ch);
    Read(fin, *Flags);
    Sample.clear();
    if (optWaveformCode) *optWaveformCode = 0;
    if (optNumSamples) *optNumSamples = 0;
    if (waveform_samples_present) {
        char waveformCode;
        std::int32_t numSamples;
        Read(fin, waveformCode);
        Read(fin, numSamples);
        if (numSamples < 0) throw std::runtime_error("Negative waveform length");
        // Check remaining file size before allocating waveform storage.
        auto pos = std::ftell(fin);
        if (pos < 0 || std::fseek(fin, 0, SEEK_END) != 0) throw std::runtime_error("Cannot seek BIN file");
        auto end = std::ftell(fin);
        if (end < pos || std::fseek(fin, pos, SEEK_SET) != 0)
            throw std::runtime_error("Cannot determine remaining BIN file size");
        const auto waveform_bytes = static_cast<std::uint64_t>(numSamples) * sizeof(std::int16_t);
        const auto remaining_bytes = static_cast<std::uint64_t>(end - pos);
        if (waveform_bytes > remaining_bytes) {
            throw std::runtime_error(
                "Truncated waveform in " + binfilenames[ifile] + " at event " +
                std::to_string(n) + ": " + std::to_string(numSamples) +
                " samples require " + std::to_string(waveform_bytes) +
                " bytes, but only " + std::to_string(remaining_bytes) + " remain");
        }
        Sample.resize(numSamples);
        if (numSamples && std::fread(Sample.data(), sizeof(Sample[0]), Sample.size(), fin) != Sample.size())
            throw std::runtime_error("Could not read waveform samples in " + binfilenames[ifile] +
                                     " at event " + std::to_string(n));
        if (optWaveformCode) *optWaveformCode = waveformCode;
        if (optNumSamples) *optNumSamples = numSamples;
    }
    ++n;
    return true;
}

std::int16_t CompassBinReader::GetWaveformSample(int i) { return Sample.at(i); }
