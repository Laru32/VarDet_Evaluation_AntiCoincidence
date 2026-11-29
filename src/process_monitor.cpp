#include "process_monitor.hpp"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
double GetRAMUsageMiB()
{
    std::ifstream file("/proc/self/status");
    std::string key;

    while (file >> key) {
        if (key == "VmRSS:") {
            double ramKiB;
            if (file >> ramKiB) {
                return ramKiB / 1024.0;
            }
            return -1.0;
        }

        std::string remainder;
        std::getline(file, remainder);
    }

    return -1.0;
}
}

ProcessMonitor::ProcessMonitor()
    : start_(std::chrono::steady_clock::now()),
      thread_(&ProcessMonitor::Run, this)
{
}

ProcessMonitor::~ProcessMonitor()
{
    running_.store(false);
    if (thread_.joinable()) {
        thread_.join();
    }
}

void ProcessMonitor::RecordDetectorEvent()
{
    detectorEvents_.fetch_add(1, std::memory_order_relaxed);
}

void ProcessMonitor::Run()
{
    const auto printStatus = [this](bool final) {
        const auto now = std::chrono::steady_clock::now();
        const double elapsed =
            std::chrono::duration<double>(now - start_).count();
        const double ramMiB = GetRAMUsageMiB();

        std::cerr << "\r"
                  << std::fixed << std::setprecision(2)
                  << "RAM: ";
        if (ramMiB >= 0.0) {
            std::cerr << ramMiB << " MiB";
        } else {
            std::cerr << "unavailable";
        }
        std::cerr << " | Runtime: " << elapsed << " s"
                  << " | Detector events: "
                  << detectorEvents_.load(std::memory_order_relaxed)
                  << (final ? "       \n" : "       ")
                  << std::flush;
    };

    while (running_.load()) {
        printStatus(false);
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    printStatus(true);
}
