#pragma once
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "samplers.h"

std::string ReadFile(const std::filesystem::path& filePath)
{
    std::ifstream file(filePath, std::ios::in | std::ios::binary);

    assert(file.is_open() && "I/O error. Cannot open file");
    if (!file.is_open()) return std::string();

    // Read the entire file content into a string.
    std::string content((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>());
    file.close();

    return content;
}


std::vector<SpectralSample> LoadSpectralSamples(const std::filesystem::path& filePath)
{
    std::string data = ReadFile(filePath);
    std::vector<SpectralSample> spectralSamples;

    std::size_t i = 0;
    while (i < data.size())
    {
        // Find opening brace
        i = data.find('{', i);
        if (i == std::string::npos) break;
        ++i;

        // Parse wavelength
        char* end = nullptr;
        int wl = static_cast<int>(std::strtol(data.data() + i, &end, 10));
        i = end - data.data();

        // Skip comma and whitespace
        i = data.find(',', i);
        if (i == std::string::npos) break;
        ++i;

        // Parse value
        float val = std::strtof(data.data() + i, &end);
        i = end - data.data();

        // Skip to closing brace
        i = data.find('}', i);
        if (i == std::string::npos) break;
        ++i;

        spectralSamples.emplace_back(SpectralSample{ wl, val });
    }

    return spectralSamples;
}

