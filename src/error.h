#pragma once
#include <cmath>

#include "glm/vec3.hpp"

glm::vec3 AbsoluteError(const glm::vec3& a, const glm::vec3& b)
{
    return { std::abs(a.r - b.r), std::abs(a.g - b.g), std::abs(a.b - b.b) };
}

float RootMeanSquaredError(const glm::vec3& absoluteError)
{
    return std::sqrt((absoluteError.r * absoluteError.r + absoluteError.g * absoluteError.g + absoluteError.b * absoluteError.b) / 3.f);
}