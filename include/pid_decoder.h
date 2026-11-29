#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include <iostream>


namespace obd::decoder
{
    struct ParsedResponse
    {
        std::string mode;
        std::string pid;
        std::vector<std::string> dataBytes;
    };

    //Funktionen
    std::optional<ParsedResponse> parse(std::string rawResponse);
    std::optional<uint8_t> hexToDec(std::string hexByte);
    std::optional<double> decodeRPM(std::string rawResponse);
    std::optional<double> decodeCoolantTemp(std::string rawResponse);
    std::optional<double> decodeVehicleSpeed(std::string rawResponse);
    std::optional<double> decodeThrottlePosition(std::string rawResponse);
    std::optional<double> decodeMAF(std::string rawResponse);
    std::optional<double> decodeRuntime(std::string rawResponse);
}
