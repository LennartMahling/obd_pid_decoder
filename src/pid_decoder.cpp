#include "pid_decoder.h"
#include <cctype>
#include <string>
#include <vector>
#include <cstdint>

namespace obd::decoder
{
    namespace
    {
        const std::string whitespace = " \t\r\n";

        bool isHexByteToken(std::string token)
        {
            // OBD-Hex-Byte muss genau 2 Zeichen lang sein
            if (token.size() != 2)
            {
                return false;
            }

            // Token, aber ungültiges Hex-Zeichen
            for (size_t i = 0; i < token.size(); ++i)
            {
                unsigned char character = static_cast<unsigned char>(token[i]);

                if (!std::isxdigit(character))
                {
                    return false;
                }
            }
            // Beide gültig
            return true;
        }
    }

    namespace
    {
        struct DecodedFrame
        {
            uint8_t mode = 0;
            uint8_t pid = 0;
            std::vector<uint8_t> dataBytes;
        };

        std::optional<DecodedFrame> decodeFrame(std::string rawResponse)
        {
            const auto parsed = parse(rawResponse);
            if (!parsed.has_value())
            {
                return std::nullopt;
            }

            const auto modeDec = hexToDec(parsed->mode);
            const auto pidDec = hexToDec(parsed->pid);
            if (!modeDec.has_value() || !pidDec.has_value())
            {
                return std::nullopt;
            }

            DecodedFrame frame;
            frame.mode = modeDec.value();
            frame.pid = pidDec.value();

            for (const std::string byteString : parsed->dataBytes)
            {
                const auto byteValue = hexToDec(byteString);
                if (!byteValue.has_value())
                {
                    return std::nullopt;
                }
                frame.dataBytes.push_back(byteValue.value());
            }
            return frame;
        }
    }

    std::optional<ParsedResponse> parse(std::string rawResponse)
    {
        std::vector<std::string> tokens;
        std::size_t pos = 0;

        // Solange ein Zeichen noch im String enthalten ist, wird nach dem nächsten Token gesucht
        while (pos < rawResponse.size())
        {
            // Sucht nach dem ersten Zeichen, welches nicht 'whitespace' ist
            const std::size_t start = rawResponse.find_first_not_of(whitespace, pos);
            // Endet, wenn String leer ist
            if (start == std::string::npos)
            {
                break;
            }

            // Sucht ab 'start' nach dem ersten 'whitespace' -> Also bis zum Ende des Tokens
            const std::size_t end = rawResponse.find_first_of(whitespace, start);

            std::string token;
            // Prueft, ob am Ende angekommen
            if (end == std::string::npos)
            {
                // Falls kein Leerzeichen mehr gefunden wird -> Alles bis zum Ende genommen
                token = rawResponse.substr(start);
            }
            else
            {
                // Falls ein Leezeichen gefunden wurde -> Genau die Zeichen zwischen 'start' und 'end' nehmen
                const std::size_t length = end - start;
                token = rawResponse.substr(start, length);
            }

            // Prüft ob das Token wie ein 2-stelliges HexByte aussieht
            // Falls nicht -> komplettes Parsen abbrechen
            if (!isHexByteToken(token))
            {
                return std::nullopt;
            }

            // Gültiges Token in die Liste 'token' einfügen
            tokens.emplace_back(token);

            // Endet, falls es das letzte Token bis zum String-Ende war
            if (end == std::string::npos)
            {
                break;
            }

            // Suchposition wird hinter das zuletzt gefundene 'whitespace' gesetzt
            pos = end + 1;
        }

        // Gültige OBD-II Antwort benötigt mindestens Mode, PID und 1 Datenbyte -> 3 Tokens
        if (tokens.size() < 3)
        {
            return std::nullopt;
        }

        // Rückgabewert und Tokens verschieben
        ParsedResponse result;
        result.mode = std::move(tokens[0]);
        result.pid = std::move(tokens[1]);
        // Alle restlichen Tokens ab Index 2 als Daten in dataBytes übernehmen
        result.dataBytes.assign(
            std::make_move_iterator(tokens.begin() + 2),
            std::make_move_iterator(tokens.end())
        );

        return result;
    }

    std::optional<uint8_t> hexToDec(std::string hexByte)
    {
        if (!isHexByteToken(hexByte))
        {
            return std::nullopt;
        }
        {
            int decValue = 0;
            int base = 1; //Represents 16^0

            //Traverse the hexadecimal string from right to left
            for (int i = hexByte.length() - 1; i >= 0; i--)
            {
                int digit = 0;

                //Covert characters '0' - '9' to values 0-9
                if (hexByte[i] >= '0' && hexByte[i] <= '9')
                {
                    digit = hexByte[i] - '0';
                }
                //Convert characters 'A' - 'F' to values 10-15
                else if (hexByte[i] >= 'A' && hexByte[i] <= 'F')
                {
                    digit = hexByte[i] - 'A' + 10;
                }
                //Convert characters 'a' - 'f' to values 10-15
                else if (hexByte[i] >= 'a' && hexByte[i] <= 'f')
                {
                    digit = hexByte[i] - 'a' + 10;
                }

                //Add digit x corresponding power of 16
                decValue += digit * base;

                //Move to the next power of 16
                base *= 16;
            }
            return decValue;
        }
    }

    std::optional<double> decodeRPM(std::string rawResponse)
    {
        const auto frame = decodeFrame(rawResponse);
        if (!frame.has_value())
        {
            return std::nullopt;
        }

        const bool isMode01 = (frame->mode == 0x41); // Aktuelle Diagnosedaten (Live-Daten, z. B. RPM, Speed)
        const bool isMode02 = (frame->mode  == 0x42); // Freeze-Frame-Daten (Momentaufnahme bei Fehler)
        const bool isMode03 = (frame->mode  == 0x43); // Gespeicherte Fehlercodes (DTCs)
        const bool isMode04 = (frame->mode  == 0x44); // Fehlercodes und Readiness-Monitore loeschen
        const bool isMode05 = (frame->mode  == 0x45); // Lambdasonden-Testwerte (CAN nutzt meist Mode 06)
        const bool isMode06 = (frame->mode  == 0x46); // Ueberwachungs-/Pruefergebnisse bestimmter Komponenten
        const bool isMode07 = (frame->mode  == 0x47); // Fehlercodes aus dem aktuellen/letzten Fahrzyklus (Pending DTCs)
        const bool isMode08 = (frame->mode  == 0x48); // Steuerung von Bord-Systemen / Komponenten
        const bool isMode09 = (frame->mode  == 0x49); // Fahrzeuginformationen (z. B. VIN, CALID)
        const bool isMode0A = (frame->mode  == 0x4A); // Permanent gespeicherte Fehlercodes (Permanent DTCs)

        const bool isRpmPid = (frame->pid == 0x0C);
        const bool hasTwoBytes = (frame->dataBytes.size() >= 2);
        if (!isMode01 || !isRpmPid || !hasTwoBytes)
        {
            return std::nullopt;
        }

        const double a = static_cast<double>(frame->dataBytes[0]);
        const double b = static_cast<double>(frame->dataBytes[1]);
        const double rpm = ((a * 256) + b) / 40;

        return rpm;
    }

    std::optional<double> decodeCoolantTemp(std::string rawResponse)
    {
        const auto frame = decodeFrame(rawResponse);
        if (!frame.has_value())
        {
            return std::nullopt;
        }

        const bool isMode01 = (frame->mode == 0x41); // Aktuelle Diagnosedaten (Live-Daten, z. B. RPM, Speed)
        const bool isMode02 = (frame->mode  == 0x42); // Freeze-Frame-Daten (Momentaufnahme bei Fehler)
        const bool isMode03 = (frame->mode  == 0x43); // Gespeicherte Fehlercodes (DTCs)
        const bool isMode04 = (frame->mode  == 0x44); // Fehlercodes und Readiness-Monitore loeschen
        const bool isMode05 = (frame->mode  == 0x45); // Lambdasonden-Testwerte (CAN nutzt meist Mode 06)
        const bool isMode06 = (frame->mode  == 0x46); // Ueberwachungs-/Pruefergebnisse bestimmter Komponenten
        const bool isMode07 = (frame->mode  == 0x47); // Fehlercodes aus dem aktuellen/letzten Fahrzyklus (Pending DTCs)
        const bool isMode08 = (frame->mode  == 0x48); // Steuerung von Bord-Systemen / Komponenten
        const bool isMode09 = (frame->mode  == 0x49); // Fahrzeuginformationen (z. B. VIN, CALID)
        const bool isMode0A = (frame->mode  == 0x4A); // Permanent gespeicherte Fehlercodes (Permanent DTCs)

        const bool isCoolantTempPid = (frame->pid == 0x05);
        const bool hasOneByte = (frame->dataBytes.size() >= 1);
        if (!isMode01 || !isCoolantTempPid || !hasOneByte)
        {
            return std::nullopt;
        }

        const double tempC = static_cast<double>(frame->dataBytes[0]) - 40;

        return tempC;
    }

    std::optional<double> decodeVehicleSpeed(std::string rawResponse)
    {
        const auto frame = decodeFrame(rawResponse);
        if (!frame.has_value())
        {
            return std::nullopt;
        }

        const bool isMode01 = (frame->mode == 0x41); // Aktuelle Diagnosedaten (Live-Daten, z. B. RPM, Speed)
        const bool isMode02 = (frame->mode  == 0x42); // Freeze-Frame-Daten (Momentaufnahme bei Fehler)
        const bool isMode03 = (frame->mode  == 0x43); // Gespeicherte Fehlercodes (DTCs)
        const bool isMode04 = (frame->mode  == 0x44); // Fehlercodes und Readiness-Monitore loeschen
        const bool isMode05 = (frame->mode  == 0x45); // Lambdasonden-Testwerte (CAN nutzt meist Mode 06)
        const bool isMode06 = (frame->mode  == 0x46); // Ueberwachungs-/Pruefergebnisse bestimmter Komponenten
        const bool isMode07 = (frame->mode  == 0x47); // Fehlercodes aus dem aktuellen/letzten Fahrzyklus (Pending DTCs)
        const bool isMode08 = (frame->mode  == 0x48); // Steuerung von Bord-Systemen / Komponenten
        const bool isMode09 = (frame->mode  == 0x49); // Fahrzeuginformationen (z. B. VIN, CALID)
        const bool isMode0A = (frame->mode  == 0x4A); // Permanent gespeicherte Fehlercodes (Permanent DTCs)

        const bool isVehicleSpeedpPid = (frame->pid == 0x0D);
        const bool hasOneByte = (frame->dataBytes.size() >= 1);
        if (!isMode01 || !isVehicleSpeedpPid || !hasOneByte)
        {
            return std::nullopt;
        }

        const double speed = (frame->dataBytes[0]);

        return speed;
    }

    std::optional<double> decodeThrottlePosition(std::string rawResponse)
    {
        const auto frame = decodeFrame(rawResponse);
        if (!frame.has_value())
        {
            return std::nullopt;
        }

        const bool isMode01 = (frame->mode == 0x41); // Aktuelle Diagnosedaten (Live-Daten, z. B. RPM, Speed)
        const bool isMode02 = (frame->mode  == 0x42); // Freeze-Frame-Daten (Momentaufnahme bei Fehler)
        const bool isMode03 = (frame->mode  == 0x43); // Gespeicherte Fehlercodes (DTCs)
        const bool isMode04 = (frame->mode  == 0x44); // Fehlercodes und Readiness-Monitore loeschen
        const bool isMode05 = (frame->mode  == 0x45); // Lambdasonden-Testwerte (CAN nutzt meist Mode 06)
        const bool isMode06 = (frame->mode  == 0x46); // Ueberwachungs-/Pruefergebnisse bestimmter Komponenten
        const bool isMode07 = (frame->mode  == 0x47); // Fehlercodes aus dem aktuellen/letzten Fahrzyklus (Pending DTCs)
        const bool isMode08 = (frame->mode  == 0x48); // Steuerung von Bord-Systemen / Komponenten
        const bool isMode09 = (frame->mode  == 0x49); // Fahrzeuginformationen (z. B. VIN, CALID)
        const bool isMode0A = (frame->mode  == 0x4A); // Permanent gespeicherte Fehlercodes (Permanent DTCs)

        const bool isThrottlePositionPid = (frame->pid == 0x11);
        const bool hasOneByte = (frame->dataBytes.size() >= 1);
        if (!isMode01 || !isThrottlePositionPid || !hasOneByte)
        {
            return std::nullopt;
        }

        const double a = (frame->dataBytes[0]);
        const double throttlePosition = ((100.0/255.0)* a);

        return throttlePosition;
    }

    std::optional<double> decodeMAF(std::string rawResponse)
    {
        const auto frame = decodeFrame(rawResponse);
        if (!frame.has_value())
        {
            return std::nullopt;
        }

        const bool isMode01 = (frame->mode == 0x41); // Aktuelle Diagnosedaten (Live-Daten, z. B. RPM, Speed)
        const bool isMode02 = (frame->mode  == 0x42); // Freeze-Frame-Daten (Momentaufnahme bei Fehler)
        const bool isMode03 = (frame->mode  == 0x43); // Gespeicherte Fehlercodes (DTCs)
        const bool isMode04 = (frame->mode  == 0x44); // Fehlercodes und Readiness-Monitore loeschen
        const bool isMode05 = (frame->mode  == 0x45); // Lambdasonden-Testwerte (CAN nutzt meist Mode 06)
        const bool isMode06 = (frame->mode  == 0x46); // Ueberwachungs-/Pruefergebnisse bestimmter Komponenten
        const bool isMode07 = (frame->mode  == 0x47); // Fehlercodes aus dem aktuellen/letzten Fahrzyklus (Pending DTCs)
        const bool isMode08 = (frame->mode  == 0x48); // Steuerung von Bord-Systemen / Komponenten
        const bool isMode09 = (frame->mode  == 0x49); // Fahrzeuginformationen (z. B. VIN, CALID)
        const bool isMode0A = (frame->mode  == 0x4A); // Permanent gespeicherte Fehlercodes (Permanent DTCs)

        const bool isMAFPid = (frame->pid == 0x10);
        const bool hasTwoBytes = (frame->dataBytes.size() >= 2);
        if (!isMode01 || !isMAFPid || !hasTwoBytes)
        {
            return std::nullopt;
        }

        const double a = (frame->dataBytes[0]);
        const double b = (frame->dataBytes[1]);
        const double MAF = ((256.0 * a) + b ) / 100.0 ;

        return MAF;
    }

    std::optional<double> decodeRuntime(std::string rawResponse)
    {
        const auto frame = decodeFrame(rawResponse);
        if (!frame.has_value())
        {
            return std::nullopt;
        }

        const bool isMode01 = (frame->mode == 0x41); // Aktuelle Diagnosedaten (Live-Daten, z. B. RPM, Speed)
        const bool isMode02 = (frame->mode  == 0x42); // Freeze-Frame-Daten (Momentaufnahme bei Fehler)
        const bool isMode03 = (frame->mode  == 0x43); // Gespeicherte Fehlercodes (DTCs)
        const bool isMode04 = (frame->mode  == 0x44); // Fehlercodes und Readiness-Monitore loeschen
        const bool isMode05 = (frame->mode  == 0x45); // Lambdasonden-Testwerte (CAN nutzt meist Mode 06)
        const bool isMode06 = (frame->mode  == 0x46); // Ueberwachungs-/Pruefergebnisse bestimmter Komponenten
        const bool isMode07 = (frame->mode  == 0x47); // Fehlercodes aus dem aktuellen/letzten Fahrzyklus (Pending DTCs)
        const bool isMode08 = (frame->mode  == 0x48); // Steuerung von Bord-Systemen / Komponenten
        const bool isMode09 = (frame->mode  == 0x49); // Fahrzeuginformationen (z. B. VIN, CALID)
        const bool isMode0A = (frame->mode  == 0x4A); // Permanent gespeicherte Fehlercodes (Permanent DTCs)

        const bool isRuntimePid = (frame->pid == 0x1F);
        const bool hasTwoBytes = (frame->dataBytes.size() >= 2);
        if (!isMode01 || !isRuntimePid || !hasTwoBytes)
        {
            return std::nullopt;
        }

        const double a = (frame->dataBytes[0]);
        const double b = (frame->dataBytes[1]);
        const double runtime = (256.0 * a) + b;

        return runtime;
    }
}