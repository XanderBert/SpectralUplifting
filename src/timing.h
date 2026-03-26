#pragma once
#include <algorithm>
#include <chrono>
#include <utility>

#include "glm/vec3.hpp"

template<typename Fn>
std::pair<glm::vec3, double> Timed(Fn&& fn, int warmupRuns = 3, int timedRuns = 10)
{
    timedRuns = std::max(1, timedRuns);

    // Warmup: prevent cold-cache
    glm::vec3 result{};
    for (int i = 0; i < warmupRuns; ++i) result = fn();

    // Timed runs
    const auto t0 = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < timedRuns; ++i) result = fn();
    const auto t1 = std::chrono::high_resolution_clock::now();

    double us = std::chrono::duration<double, std::micro>(t1 - t0).count() / static_cast<double>(timedRuns);
    return { result, us };
}
