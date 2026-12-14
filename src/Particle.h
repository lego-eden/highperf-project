#pragma once

#include <glm/glm.hpp>

struct Particle {
    glm::vec4 position; // xyz = position, w = radius
    glm::vec4 velocity; // xyz = velocity, w = ?
};
