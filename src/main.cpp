#include "pid_decoder.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

int main() {
    const std::vector<std::string> testCases = {
        "41 0C 0B B8",          // RPM
        "41 05 82",          // Coolant Temp
        "41 0D 32",             // Vehicle Speed
        "41 11 28",             // Throttle Position
        "41 10 01 90",          // Mass Air Flow
        "41 1F 04 B0",          // Runtime
    };

    for (const std::string& raw : testCases) {
        std::cout << "Input: " << raw << "\n";

        const auto decoded = obd::decoder::dispatchFrame(raw);
        if (!decoded.has_value())
        {
            std::cout << "std::nullopt\n\n";
            continue;
        }

        const auto data = decoded.value();
        if (data.rpm.has_value())                       std::cout << "RPM: " << data.rpm.value() << "\n";
        if (data.coolantTemp.has_value())               std::cout << "CoolantTemp: " << data.coolantTemp.value() << "\n";
        if (data.vehicleSpeed.has_value())              std::cout << "VehicleSpeed: " << data.vehicleSpeed.value() << "\n";
        if (data.throttlePosition.has_value())          std::cout << "ThrottlePosition: " << data.throttlePosition.value() << "\n";
        if (data.maf.has_value())                       std::cout << "Maf: " << data.maf.value() << "\n";
        if (data.runtime.has_value())                   std::cout << "Runtime: " << data.runtime.value() << "\n";

        std::cout << "\n";
    }

    return 0;
}