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

    struct decodedData
    {
        std::optional<double> rpm = std::nullopt;
        std::optional<double> coolantTemp = std::nullopt;
        std::optional<double> vehicleSpeed = std::nullopt;
        std::optional<double> throttlePosition = std::nullopt;
        std::optional<double> maf = std::nullopt;
        std::optional<double> runtime = std::nullopt;
    };

    //Funktionen
    std::optional<ParsedResponse> parse(std::string rawResponse);
    std::optional<uint8_t> hexToDec(std::string hexByte);

    std::optional<double> decodeRPM(const std::vector<uint8_t>& dataBytes);
    std::optional<double> decodeCoolantTemp(const std::vector<uint8_t>& dataBytes);
    std::optional<double> decodeVehicleSpeed(const std::vector<uint8_t>& dataBytes);
    std::optional<double> decodeThrottlePosition(const std::vector<uint8_t>& dataBytes);
    std::optional<double> decodeMAF(const std::vector<uint8_t>& dataBytes);
    std::optional<double> decodeRuntime(const std::vector<uint8_t>& dataBytes);

    std::optional<decodedData> dispatchFrame(const std::string& rawResponse);
}
