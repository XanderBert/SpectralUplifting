#include <algorithm>
#include <array>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "imgui.h"
#include "implot.h"

#include "glm/mat3x3.hpp"
#include "glm/vec3.hpp"

#include "samplers.h"
#include "timing.h"
#include "utils.h"
#include "error.h"
#include "window.h"


//Random wavelength evaluation: genuine single wavelength
//Random wavelength evaluation: hero wavelength sampling
//fixed wavelength buckets.

//Show error loss

// User input: number n of samples, with n usually being rather large (100, or more)                                             //Random sampling
// M samples that are equidistant across the visible range User input: number m of samples, with m usually in the range 8 to 45  // Fixed wavelength buckets

static const std::map<std::pair<int,int>, glm::vec3> k_GroundTruth =
{
    // Illuminant A
    { {0, 0}, { 83.35f,   37.84f,  10.54f} },  // A  / A1
    { {0, 1}, { 11.99f,    2.01f,   0.032f} },  // A  / E2
    { {0, 2}, {  6.33f,   11.02f,  -0.18f} },  // A  / F4
    { {0, 3}, { 34.51f,   -1.38f,  -0.22f} },  // A  / G4
    { {0, 4}, { 69.19f,   22.74f,  -2.91f} },  // A  / H4
    { {0, 5}, {  1.12f,    8.60f,   5.43f} },  // A  / J4

    // Illuminant D65
    { {1, 0}, { 80.79f,   82.44f,  80.84f} },  // D65 / A1
    { {1, 1}, { 13.03f,    4.42f,   2.02f} },  // D65 / E2
    { {1, 2}, {  2.76f,   24.67f,   2.61f} },  // D65 / F4
    { {1, 3}, { 35.52f,   -0.60f,   1.09f} },  // D65 / G4
    { {1, 4}, { 73.73f,   48.95f,  -2.29f} },  // D65 / H4
    { {1, 5}, { -5.53f,   20.42f,  32.49f} },  // D65 / J4

    // Illuminant F11
    { {2, 0}, {1867.8f, 1243.61f, 704.05f} },  // F11 / A1
    { {2, 1}, { 274.45f,  66.78f,  13.33f} },  // F11 / E2
    { {2, 2}, { 118.61f, 378.68f,  -0.67f} },  // F11 / F4
    { {2, 3}, { 680.00f,  -3.56f,   3.49f} },  // F11 / G4
    { {2, 4}, {1520.02f, 812.03f, -87.00f} },  // F11 / H4
    { {2, 5}, {  30.39f, 260.78f, 290.40f} },  // F11 / J4
};

struct NamedSpectrum final
{
    std::string name;
    std::vector<SpectralSample> samples;
};

struct SamplingResult final
{
    glm::vec3 xyz{0.0f};
    glm::vec3 rgb{0.0f};
    double timeUs = 0.0;
};

struct DashboardState final
{
    int lumChoice = 0;
    int refChoice = 0;
    int nRandom = 100;
    int mFixed = 8;

    SamplingResult fixed;
    SamplingResult random;
    SamplingResult hero;
};


static SamplingResult EvaluateFixed(
    const NamedSpectrum& lum,
    const NamedSpectrum& ref,
    const std::vector<SpectralSample>& cmfX,
    const std::vector<SpectralSample>& cmfY,
    const std::vector<SpectralSample>& cmfZ,
    int m)
{
    auto [xyz, us] = Timed([&] { return FixedSampling(lum.samples, ref.samples, cmfX, cmfY, cmfZ, m); });
    return { xyz, XYZToSRGB(xyz), us };
}

static SamplingResult EvaluateRandom(
    const NamedSpectrum& lum,
    const NamedSpectrum& ref,
    const std::vector<SpectralSample>& cmfX,
    const std::vector<SpectralSample>& cmfY,
    const std::vector<SpectralSample>& cmfZ,
    int n)
{
    auto [xyz, us] = Timed([&] { return RandomSampling(lum.samples, ref.samples, cmfX, cmfY, cmfZ, n); });
    return { xyz, XYZToSRGB(xyz), us };
}

static SamplingResult EvaluateHero(
    const NamedSpectrum& lum,
    const NamedSpectrum& ref,
    const std::vector<SpectralSample>& cmfX,
    const std::vector<SpectralSample>& cmfY,
    const std::vector<SpectralSample>& cmfZ,
    int n)
{
    auto [xyz, us] = Timed([&] { return HeroSampling(lum.samples, ref.samples, cmfX, cmfY, cmfZ, n); });
    return { xyz, XYZToSRGB(xyz), us };
}


static void BuildXY(const std::vector<SpectralSample>& samples, std::vector<float>& x, std::vector<float>& y)
{
    x.resize(samples.size());
    y.resize(samples.size());
    for (size_t i = 0; i < samples.size(); ++i)
    {
        x[i] = static_cast<float>(samples[i].wavelength);
        y[i] = samples[i].value;
    }
}

static void Recompute(
    DashboardState& state,
    const std::vector<NamedSpectrum>& luminaires,
    const std::vector<NamedSpectrum>& reflectances,
    const std::vector<SpectralSample>& cmfX,
    const std::vector<SpectralSample>& cmfY,
    const std::vector<SpectralSample>& cmfZ)
{
    state.lumChoice = std::clamp(state.lumChoice, 0, static_cast<int>(luminaires.size()) - 1);
    state.refChoice = std::clamp(state.refChoice, 0, static_cast<int>(reflectances.size()) - 1);
    state.nRandom = std::max(1, state.nRandom);
    state.mFixed = std::max(1, state.mFixed);

    state.fixed = EvaluateFixed(luminaires[state.lumChoice], reflectances[state.refChoice], cmfX, cmfY, cmfZ, state.mFixed);
    state.random = EvaluateRandom(luminaires[state.lumChoice], reflectances[state.refChoice], cmfX, cmfY, cmfZ, state.nRandom);
    state.hero = EvaluateHero(luminaires[state.lumChoice], reflectances[state.refChoice], cmfX, cmfY, cmfZ, state.nRandom);
}

int main()
{
    const std::filesystem::path dataFolder = "../data";

    const std::vector<NamedSpectrum> luminaires = {
        { "A",   LoadSpectralSamples(dataFolder / "Luminaire_CIE_A.txt") },
        { "D65", LoadSpectralSamples(dataFolder / "Luminaire_CIE_D65.txt") },
        { "F11", LoadSpectralSamples(dataFolder / "Luminaire_F11.txt") }
    };

    const std::vector<NamedSpectrum> reflectances = {
        { "A1", LoadSpectralSamples(dataFolder / "Reflectance_XRite_A1.txt") },
        { "E2", LoadSpectralSamples(dataFolder / "Reflectance_XRite_E2.txt") },
        { "F4", LoadSpectralSamples(dataFolder / "Reflectance_XRite_F4.txt") },
        { "G4", LoadSpectralSamples(dataFolder / "Reflectance_XRite_G4.txt") },
        { "H4", LoadSpectralSamples(dataFolder / "Reflectance_XRite_H4.txt") },
        { "J4", LoadSpectralSamples(dataFolder / "Reflectance_XRite_J4.txt") }
    };

    const std::vector<SpectralSample> cmfX = LoadSpectralSamples(dataFolder / "CIE_X.txt");
    const std::vector<SpectralSample> cmfY = LoadSpectralSamples(dataFolder / "CIE_Y.txt");
    const std::vector<SpectralSample> cmfZ = LoadSpectralSamples(dataFolder / "CIE_Z.txt");



    DashboardState state;
    Recompute(state, luminaires, reflectances, cmfX, cmfY, cmfZ);

    std::vector<float> xVals;
    std::vector<float> yVals;

    Window window{};
    while (!window.ShouldClose())
    {
        window.Poll();

        ImGui::SetNextWindowSize(ImVec2(1400.0f, 900.0f), ImGuiCond_FirstUseEver);
        ImGui::Begin("Spectral Uplifting");

        const char* lumItems[] = { "A", "D65", "F11" };
        const char* refItems[] = { "A1", "E2", "F4", "G4", "H4", "J4" };

        bool changed = false;


        // Select parameters
        changed |= ImGui::Combo("Luminaire", &state.lumChoice, lumItems, IM_ARRAYSIZE(lumItems));
        changed |= ImGui::Combo("Reflectance", &state.refChoice, refItems, IM_ARRAYSIZE(refItems));
        changed |= ImGui::InputInt("Random sample count (n)", &state.nRandom);
        changed |= ImGui::InputInt("Fixed bucket count (m)", &state.mFixed);

        // Recompute if needed
        if (ImGui::Button("Recompute") || changed) Recompute(state, luminaires, reflectances, cmfX, cmfY, cmfZ);

        // Calculate errors
        const glm::vec3 groundTruth = k_GroundTruth.at({state.lumChoice, state.refChoice});
        SamplingResult groundTruthResult{glm::vec3(), groundTruth, 0.0};
        const glm::vec3 errFixed = AbsoluteError(state.fixed.rgb, groundTruth);
        const glm::vec3 errRandom = AbsoluteError(state.random.rgb, groundTruth);
        const glm::vec3 errHero = AbsoluteError(state.hero.rgb, groundTruth);
        const float gtMagnitude = glm::max(glm::length(groundTruth), 1e-4f);

        if (ImGui::BeginTable("results", 7, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
        {
            //Setup Table Columns
            ImGui::TableSetupColumn("Method");
            ImGui::TableSetupColumn("R");
            ImGui::TableSetupColumn("G");
            ImGui::TableSetupColumn("B");
            ImGui::TableSetupColumn("RMS Error");
            ImGui::TableSetupColumn("RMS-% Error");
            ImGui::TableSetupColumn("Time (us)");
            ImGui::TableHeadersRow();

            //Lambda to create rows in the table
            auto row = [&](const char* label, const SamplingResult& r, const glm::vec3& e)
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted(label);
                ImGui::TableSetColumnIndex(1); ImGui::Text("%.3f", r.rgb.r);
                ImGui::TableSetColumnIndex(2); ImGui::Text("%.3f", r.rgb.g);
                ImGui::TableSetColumnIndex(3); ImGui::Text("%.3f", r.rgb.b);
                ImGui::TableSetColumnIndex(4); ImGui::Text("%.4f", RootMeanSquaredError(e));
                ImGui::TableSetColumnIndex(5); ImGui::Text("%.4f%%", 100.0f * RootMeanSquaredError(e) / gtMagnitude);
                ImGui::TableSetColumnIndex(6); ImGui::Text("%.2f", r.timeUs);
            };

            row("Fixed", state.fixed, errFixed);
            row("Random", state.random, errRandom);
            row("Hero", state.hero, errHero);
            row("Ground Truth", groundTruthResult, glm::vec3());

            ImGui::EndTable();
        }

        if (ImGui::BeginTabBar("SpectralTabs"))
        {
            if (ImGui::BeginTabItem("Selected Spectra"))
            {
                if (ImPlot::BeginPlot("Selected Luminaire and Reflectance", ImVec2(-1, -1)))
                {
                    BuildXY(luminaires[state.lumChoice].samples, xVals, yVals);
                    ImPlot::PlotLine(luminaires[state.lumChoice].name.c_str(), xVals.data(), yVals.data(), static_cast<int>(xVals.size()));

                    BuildXY(reflectances[state.refChoice].samples, xVals, yVals);
                    ImPlot::PlotLine(reflectances[state.refChoice].name.c_str(), xVals.data(), yVals.data(), static_cast<int>(xVals.size()));
                    ImPlot::EndPlot();
                }
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("All Luminaires"))
            {
                if (ImPlot::BeginPlot("Luminaires", ImVec2(-1, -1)))
                {
                    ImPlot::SetupAxisScale(ImAxis_Y1, ImPlotScale_Log10);
                    for (const auto& lum : luminaires)
                    {
                        BuildXY(lum.samples, xVals, yVals);
                        ImPlot::PlotLine(lum.name.c_str(), xVals.data(), yVals.data(), static_cast<int>(xVals.size()));
                    }
                    ImPlot::EndPlot();
                }
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("All Reflectances"))
            {
                if (ImPlot::BeginPlot("Reflectances", ImVec2(-1, -1)))
                {
                    for (const auto& ref : reflectances)
                    {
                        BuildXY(ref.samples, xVals, yVals);
                        ImPlot::PlotLine(ref.name.c_str(), xVals.data(), yVals.data(), static_cast<int>(xVals.size()));
                    }
                    ImPlot::EndPlot();
                }
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("CMF Curves"))
            {
                if (ImPlot::BeginPlot("CMF Curves", ImVec2(-1, -1)))
                {
                    BuildXY(cmfX, xVals, yVals);
                    ImPlot::PlotLine("CIE X", xVals.data(), yVals.data(), static_cast<int>(xVals.size()));
                    BuildXY(cmfY, xVals, yVals);
                    ImPlot::PlotLine("CIE Y", xVals.data(), yVals.data(), static_cast<int>(xVals.size()));
                    BuildXY(cmfZ, xVals, yVals);
                    ImPlot::PlotLine("CIE Z", xVals.data(), yVals.data(), static_cast<int>(xVals.size()));
                    ImPlot::EndPlot();
                }
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

        window.Render();
    }

    return 0;
}