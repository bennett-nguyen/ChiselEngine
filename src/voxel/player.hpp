#ifndef CHISEL_PLAYER_H
#define CHISEL_PLAYER_H

#include "engine_constants.hpp"
#include "chunk_pool.hpp"
#include "aabb.hpp"

class Player {
    glm::vec3 velocity {};
    chisel::PlayerCollisionBox collision_box {};

public:
    void updateFeetPosition(const glm::vec3& position);
    void updateVelocity(glm::vec3 v);
    void moveWithVelocity(const chisel::ChunkPool& pool);

    [[nodiscard]] const glm::vec3& getFeetPosition() const { return collision_box.getFeetPosition(); }
    [[nodiscard]] const glm::vec3& getEyePosition() const { return collision_box.getEyePosition(); };
    [[nodiscard]] const glm::vec3& getVelocity() const { return velocity; };
};

#endif