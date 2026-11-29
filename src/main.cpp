#include "pid_decoder.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

int main() {
    const std::vector<std::string> testCases = {
        "41 0C 1A F8",          // RPM
        "41 05 1A F8",           // Coolant Temp
        "41 0D 3C",             // Vehicle Speed
        "41 11 F8",             // Throttle Position
        "41 10 1A F8",          // Mass Air Flow
        "41 1F 1A B8",          // Runtime
    };

    for (const std::string& raw : testCases) {
        std::cout << "Input: \"" << raw << "\" -> ";

        const auto parsed = obd::decoder::parse(raw);
        if (!parsed.has_value()) {
            std::cout << "std::nullopt (parse fehlgeschlagen)\n";
            continue;
        }

        const auto modeDec = obd::decoder::hexToDec(parsed->mode);
        const auto pidDec  = obd::decoder::hexToDec(parsed->pid);

        std::vector<uint8_t> dataDec;
        bool bytesOk = true;

        for (const std::string& byteStr : parsed->dataBytes) {
            const auto byteVal = obd::decoder::hexToDec(byteStr);
            if (!byteVal.has_value()) {
                bytesOk = false;
                break;
            }
            dataDec.push_back(byteVal.value());
        }

        if (!modeDec.has_value() || !pidDec.has_value() || !bytesOk) {
            std::cout << "std::nullopt (hexToDec fehlgeschlagen)\n";
            continue;
        }

        const int responseMode = static_cast<int>(modeDec.value());
        const int requestMode  = (responseMode >= 0x40) ? (responseMode - 0x40) : -1;

        std::cout << "OK | raw_mode=" << parsed->mode
                  << " (dec=" << responseMode << ", req=" << requestMode << ")"
                  << ", pid=" << parsed->pid
                  << " (dec=" << static_cast<int>(pidDec.value()) << ")"
                  << ", bytes=[";

        for (std::size_t i = 0; i < dataDec.size(); ++i) {
            if (i > 0) {
                std::cout << ", ";
            }
            std::cout << static_cast<int>(dataDec[i]);
        }
        std::cout << "]\n";
    }

    std::cout << "---------\n";

    for (const std::string raw : testCases)
        {
            std::cout << "Input: \"" << raw << "\"\n";

            const auto rpm = obd::decoder::decodeRPM(raw);
            if (!rpm.has_value())
            {
                std::cout << "  RPM: std::nullopt (ungueltig oder nicht PID 0C)\n";
            }
            else
            {
                std::cout << "  RPM: " << rpm.value() << '\n';
            }

            const auto coolantTemp = obd::decoder::decodeCoolantTemp(raw);
            if (!coolantTemp.has_value())
            {
                std::cout << "  Coolant Temp: std::nullopt (ungueltig oder nicht PID 05)\n";
            }
            else
            {
                std::cout << "  Coolant Temp: " << coolantTemp.value() << " °C\n";
            }

            const auto vehicleSpeed = obd::decoder::decodeVehicleSpeed(raw);
            if (!vehicleSpeed.has_value())
            {
                std::cout << "  Vehicle Speed: std::nullopt (ungueltig oder nicht PID 0D)\n";
            }
            else
            {
                std::cout << "  Vehicle Speed: " << vehicleSpeed.value() << " km/h\n";
            }

            const auto throttlePosition = obd::decoder::decodeThrottlePosition(raw);
            if (!throttlePosition.has_value())
            {
                std::cout << "  Throttle Position: std::nullopt (ungueltig oder nicht PID 11)\n";
            }
            else
            {
                std::cout << "  Throttle Positon: " << throttlePosition.value() << " %\n";
            }

            const auto MAF = obd::decoder::decodeMAF(raw);
            if (!MAF.has_value())
            {
                std::cout << "  MAF: std::nullopt (ungueltig oder nicht PID 10)\n";
            }
            else
            {
                std::cout << "  Mass Air Flow: " << MAF.value() << " g/s\n";
            }

            const auto runtime = obd::decoder::decodeRuntime(raw);
            if (!runtime.has_value())
            {
                std::cout << "  Runtime: std::nullopt (ungueltig oder nicht PID 1F)\n";
            }
            else
            {
                std::cout << "  Runtime: " << runtime.value() << " s\n";
                std::cout << "  Runtime: " << runtime.value() / 60 << " min\n";
            }

        }

    return 0;
}