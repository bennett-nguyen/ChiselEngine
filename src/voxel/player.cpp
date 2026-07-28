#include "player.hpp"

void Player::updateCollisionBoxPositionWithFeetPosition(const glm::vec3 feet) {
    using chisel::EngineConstants::HALF_PLAYER_WIDTH;
    using chisel::EngineConstants::PLAYER_HEIGHT;
    using chisel::EngineConstants::EYE_HEIGHT_FROM_FEET;

    feet_position = feet;

    eye_position = feet_position;
    eye_position.y += EYE_HEIGHT_FROM_FEET;

    constexpr glm::vec3 offset { HALF_PLAYER_WIDTH, 0, HALF_PLAYER_WIDTH };
    collision_box.vmin = feet_position - offset;
    collision_box.vmax = feet_position + offset;
    collision_box.vmax.y = feet_position.y + PLAYER_HEIGHT;
}

void Player::updateCollisionBoxWithVmax(const glm::vec3 vmax) {
    using chisel::EngineConstants::HALF_PLAYER_WIDTH;
    using chisel::EngineConstants::PLAYER_WIDTH;
    using chisel::EngineConstants::PLAYER_HEIGHT;
    using chisel::EngineConstants::EYE_HEIGHT_FROM_FEET;

    collision_box.vmax = vmax;
    constexpr glm::vec3 offset_feet { HALF_PLAYER_WIDTH, PLAYER_HEIGHT, HALF_PLAYER_WIDTH };
    constexpr glm::vec3 offset_vmin { PLAYER_WIDTH, PLAYER_HEIGHT, PLAYER_WIDTH };

    feet_position = vmax - offset_feet;
    collision_box.vmin = vmax - offset_vmin;

    eye_position = feet_position;
    eye_position.y += EYE_HEIGHT_FROM_FEET;
}

void Player::updateCollisionBoxWithVmin(const glm::vec3 vmin) {
    using chisel::EngineConstants::HALF_PLAYER_WIDTH;
    using chisel::EngineConstants::PLAYER_WIDTH;
    using chisel::EngineConstants::PLAYER_HEIGHT;
    using chisel::EngineConstants::EYE_HEIGHT_FROM_FEET;

    collision_box.vmin = vmin;
    constexpr glm::vec3 offset_feet { HALF_PLAYER_WIDTH, 0, HALF_PLAYER_WIDTH };
    constexpr glm::vec3 offset_vmax { PLAYER_WIDTH, PLAYER_HEIGHT, PLAYER_WIDTH };

    feet_position = vmin + offset_feet;
    collision_box.vmax = vmin + offset_vmax;

    eye_position = feet_position;
    eye_position.y += EYE_HEIGHT_FROM_FEET;
}

void step(AABB& aabb) {

}

void Player::updateVelocity(const glm::vec3 v) {
    velocity = v;
}

void Player::moveWithVelocity(const chisel::ChunkPool& pool) {
    using chisel::EngineConstants::REPOSITION_AFTER_COLLISION_MARGIN;

    int x_steps = std::ceil(std::abs(velocity.x));
    int y_steps = std::ceil(std::abs(velocity.y));
    int z_steps = std::ceil(std::abs(velocity.z));

    float x_step_size = 0.0f;
    float y_step_size = 0.0f;
    float z_step_size = 0.0f;

    if (x_steps) x_step_size = velocity.x / x_steps;
    if (y_steps) y_step_size = velocity.y / y_steps;
    if (z_steps) z_step_size = velocity.z / z_steps;
    
    for (int y = 1; y <= y_steps; y++) {
        feet_position.y += y_step_size;
        updateCollisionBoxPositionWithFeetPosition(feet_position);
        if (not pool.isPlayerCollidingWithVoxel(collision_box)) continue;

        float repositioned_y {};
        if (velocity.y > 0) {
            repositioned_y = std::floor(collision_box.vmax.y) - REPOSITION_AFTER_COLLISION_MARGIN;
            updateCollisionBoxWithVmax({ collision_box.vmax.x, repositioned_y, collision_box.vmax.z });
        } else {
            repositioned_y = std::ceil(collision_box.vmin.y) + REPOSITION_AFTER_COLLISION_MARGIN;
            updateCollisionBoxWithVmin({ collision_box.vmin.x, repositioned_y, collision_box.vmin.z });
        }

        velocity.y = 0.0f;
        break;
    }

    for (int x = 1; x <= x_steps; x++) {
        feet_position.x += x_step_size;
        updateCollisionBoxPositionWithFeetPosition(feet_position);
        if (not pool.isPlayerCollidingWithVoxel(collision_box)) continue;

        float repositioned_x {};
        if (velocity.x > 0) {
            repositioned_x = std::floor(collision_box.vmax.x) - REPOSITION_AFTER_COLLISION_MARGIN;
            updateCollisionBoxWithVmax({ repositioned_x, collision_box.vmax.y, collision_box.vmax.z });
        } else {
            repositioned_x = std::ceil(collision_box.vmin.x) + REPOSITION_AFTER_COLLISION_MARGIN;
            updateCollisionBoxWithVmin({ repositioned_x, collision_box.vmin.y, collision_box.vmin.z });
        }

        break;
    }

    for (int z = 1; z <= z_steps; z++) {
        feet_position.z += z_step_size;
        updateCollisionBoxPositionWithFeetPosition(feet_position);
        if (not pool.isPlayerCollidingWithVoxel(collision_box)) continue;

        float repositioned_z {};
        if (velocity.z > 0) {
            repositioned_z = std::floor(collision_box.vmax.z) - REPOSITION_AFTER_COLLISION_MARGIN;
            updateCollisionBoxWithVmax({ collision_box.vmax.x, collision_box.vmax.y, repositioned_z });
        } else {
            repositioned_z = std::ceil(collision_box.vmin.z) + REPOSITION_AFTER_COLLISION_MARGIN;
            updateCollisionBoxWithVmin({ collision_box.vmin.x, collision_box.vmin.y, repositioned_z });
        }

        break;
    }

    velocity.x = 0.0f;
    velocity.z = 0.0f;
}
