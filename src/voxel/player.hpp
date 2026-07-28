#ifndef CHISEL_PLAYER_H
#define CHISEL_PLAYER_H

#include "engine_constants.hpp"
#include "chunk_pool.hpp"
#include "aabb.hpp"

class Player {
    AABB collision_box {};
    glm::vec3 feet_position {};
    glm::vec3 eye_position {};

    glm::vec3 velocity {};

public:
    void updateCollisionBoxPositionWithFeetPosition(glm::vec3 feet);
    void updateCollisionBoxWithVmin(glm::vec3 vmin);
    void updateCollisionBoxWithVmax(glm::vec3 vmax);
    void updateVelocity(glm::vec3 v);

    void moveWithVelocity(const chisel::ChunkPool& pool);

    [[nodiscard]] glm::vec3 getEyePosition() const { return eye_position; };
    [[nodiscard]] glm::vec3 getVelocity() const { return velocity; };
};

#endif