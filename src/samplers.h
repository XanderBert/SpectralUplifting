#pragma once

#include <algorithm>
#include <random>
#include <vector>

#include "glm/vec3.hpp"
#include "glm/mat3x3.hpp"


struct Spectrum
{
    static constexpr int    WavelengthMin  = 380;
    static constexpr int    WavelengthMax  = 780;
};

struct SpectralSample final
{
    int wavelength;
    float value;
};

struct RandomSampler final
{
    static float Next1D()
    {
        return s_Distribution(s_Rng);
    }

    static float Next1DInRange(float min, float max)
    {
        return min + Next1D() * (max - min);
    }

private:
    inline static std::mt19937                          s_Rng{ std::random_device{}() };
    inline static std::uniform_real_distribution<float> s_Distribution{ 0.0f, 1.0f };
};



// Lerp between the two nearest samples to evaluate the spectrum at a given wavelength
float LerpAt(const std::vector<SpectralSample>& raw, float wavelength)
{
    // Find the first sample whose wavelength is >= the query wavelength
    const auto upper = std::lower_bound(raw.begin(), raw.end(), wavelength,[](const SpectralSample& s, float wl)
    {
        return s.wavelength < wl;
    });

    // Query is at or beyond the last sample -> return the last value
    if (upper == raw.end())   return std::prev(upper)->value;

    // Query is before the first sample -> return the first value
    if (upper == raw.begin()) return upper->value;

    // Get the previous value
    const auto lower = std::prev(upper);

    // get normalized position of the wavelength
    const float t = (wavelength - lower->wavelength) / (upper->wavelength - lower->wavelength);

    //Perform lerp
    return lower->value + t * (upper->value - lower->value);
}

glm::vec3 RandomSampling(
    const std::vector<SpectralSample>& luminaire,
    const std::vector<SpectralSample>& reflectance,
    const std::vector<SpectralSample>& cmfX,
    const std::vector<SpectralSample>& cmfY,
    const std::vector<SpectralSample>& cmfZ,
    int n)
{
    n = std::max(1, n);
    constexpr float range = Spectrum::WavelengthMax - Spectrum::WavelengthMin;

    glm::vec3 xyz = {0.f, 0.f, 0.f};
    for (int i = 0; i < n; ++i)
    {
        float wavelength = RandomSampler::Next1DInRange(Spectrum::WavelengthMin, Spectrum::WavelengthMax);
        float Luminance  = LerpAt(luminaire,   wavelength);
        float Reflectance  = LerpAt(reflectance, wavelength);
        float LR = Luminance * Reflectance;

        xyz.x += LR * LerpAt(cmfX, wavelength);
        xyz.y += LR * LerpAt(cmfY, wavelength);
        xyz.z += LR * LerpAt(cmfZ, wavelength);
    }

    //Monte Carlo Estimation
    xyz *= range / static_cast<float>(n);
    return xyz;
}


// Select a sample (Hero Sample)
// k-aditional samples spaced evenly to cover the spectrum
glm::vec3 HeroSampling(
    const std::vector<SpectralSample>& luminaire,
    const std::vector<SpectralSample>& reflectance,
    const std::vector<SpectralSample>& cmfX,
    const std::vector<SpectralSample>& cmfY,
    const std::vector<SpectralSample>& cmfZ,
    int n)
{
    n = std::max(1, n);
    constexpr float range    = Spectrum::WavelengthMax - Spectrum::WavelengthMin;
    int childSamples = 16;
    const float heroStep = range / childSamples;

    childSamples = std::min(n, childSamples);
    n /= childSamples;

    glm::vec3 xyz = {0.f, 0.f, 0.f};
    for (int i = 0; i < n; ++i)
    {
        // One random offset drives all m hero wavelengths
        const float offset = RandomSampler::Next1D() * heroStep;
        for (int h = 0; h < childSamples; ++h)
        {
            float wavelength = Spectrum::WavelengthMin + h * heroStep + offset;
            float LR = LerpAt(luminaire, wavelength) * LerpAt(reflectance, wavelength);

            xyz.x += LR * LerpAt(cmfX, wavelength);
            xyz.y += LR * LerpAt(cmfY, wavelength);
            xyz.z += LR * LerpAt(cmfZ, wavelength);
        }
    }

    xyz *= range / static_cast<float>(n * childSamples);
    return xyz;
}

glm::vec3 FixedSampling(
    const std::vector<SpectralSample>& luminaire,
    const std::vector<SpectralSample>& reflectance,
    const std::vector<SpectralSample>& cmfX,
    const std::vector<SpectralSample>& cmfY,
    const std::vector<SpectralSample>& cmfZ,
    int m)
{
    m = std::max(1, m);
    constexpr float range = Spectrum::WavelengthMax - Spectrum::WavelengthMin;
    const float step  = range / static_cast<float>(m);

    glm::vec3 xyz = {0.f, 0.f, 0.f};

    for (int i = 0; i < m; ++i)
    {
        float wavelength = Spectrum::WavelengthMin + i * step;  // left edge of each bin

        float LR = LerpAt(luminaire, wavelength) *
                   LerpAt(reflectance, wavelength);

        xyz.x += LR * LerpAt(cmfX, wavelength);
        xyz.y += LR * LerpAt(cmfY, wavelength);
        xyz.z += LR * LerpAt(cmfZ, wavelength);
    }

    xyz *= step;
    return xyz;
}


glm::vec3 XYZToSRGB(const glm::vec3& xyz)
{
    static constexpr glm::mat3 M
    {
        3.2410f, -0.9692f,  0.0556f,
       -1.5374f,  1.8760f, -0.2040f,
       -0.4986f,  0.0416f,  1.0570f
    };

    return M * xyz;
}
