#include "csv_logger.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

int nextRun(const std::filesystem::path counterFile = "run_counterfile.txt"){
    int current = 0;

    if (std::filesystem::exists(counterFile))
    {
        std::ifstream input(counterFile);
        if (in >> current)
        {

        } else {
            current = 0; //Fallback bei leerer Datei
        }
    }

    const int next = current + 1;

    const std::filesystem::path tmpFile = counterFile.string() + ".tmp";
    {
        std::ofstream output(tmpFile, std::ios::trunc);

        output << next << "\n";
    }

    std::filesystem::rename(tmpFile, counterFile);
    return next;
}


