#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <thread>

class ProcessMonitor {
public:
    ProcessMonitor();
    ~ProcessMonitor();

    ProcessMonitor(const ProcessMonitor&) = delete;
    ProcessMonitor& operator=(const ProcessMonitor&) = delete;

    void RecordDetectorEvent();

private:
    void Run();

    std::atomic<bool> running_{true};
    std::atomic<std::uint64_t> detectorEvents_{0};
    std::chrono::steady_clock::time_point start_;
    std::thread thread_;
};
