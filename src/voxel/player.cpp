#include "player.hpp"

void Player::updateFeetPosition(const glm::vec3& position) {
    collision_box.updateFeetPosition(position);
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
        auto feet_position = collision_box.getFeetPosition();
        feet_position.y += y_step_size;

        collision_box.updateFeetPosition(feet_position);
        if (not pool.isPlayerCollidingWithVoxel(collision_box)) continue;

        auto vmin { collision_box.getVmin() };
        auto vmax { collision_box.getVmax() };
        auto new_vmin { vmin };
        auto new_vmax { vmax };

        if (velocity.y > 0) {
            new_vmax.y = std::floor(vmax.y) - REPOSITION_AFTER_COLLISION_MARGIN;
            new_vmin.y += new_vmax.y - vmax.y;
            velocity.y = -0.01f;
        } else {
            new_vmin.y = std::ceil(vmin.y) + REPOSITION_AFTER_COLLISION_MARGIN;
            new_vmax.y += new_vmin.y - vmin.y;
            velocity.y = 0.0f;
        }

        collision_box.updateVminAndVmax(new_vmin, new_vmax);
        break;
    }

    for (int x = 1; x <= x_steps; x++) {
        auto feet_position = collision_box.getFeetPosition();
        feet_position.x += x_step_size;

        collision_box.updateFeetPosition(feet_position);
        if (not pool.isPlayerCollidingWithVoxel(collision_box)) continue;

        auto vmin { collision_box.getVmin() };
        auto vmax { collision_box.getVmax() };
        auto new_vmin { vmin };
        auto new_vmax { vmax };

        if (velocity.x > 0) {
            new_vmax.x = std::floor(vmax.x) - REPOSITION_AFTER_COLLISION_MARGIN;
            new_vmin.x += new_vmax.x - vmax.x;
        } else {
            new_vmin.x = std::ceil(vmin.x) + REPOSITION_AFTER_COLLISION_MARGIN;
            new_vmax.x += new_vmin.x - vmin.x;
        }

        collision_box.updateVminAndVmax(new_vmin, new_vmax);
        break;
    }

    for (int z = 1; z <= z_steps; z++) {
        auto feet_position = collision_box.getFeetPosition();
        feet_position.z += z_step_size;

        collision_box.updateFeetPosition(feet_position);
        if (not pool.isPlayerCollidingWithVoxel(collision_box)) continue;

        auto vmin { collision_box.getVmin() };
        auto vmax { collision_box.getVmax() };
        auto new_vmin { vmin };
        auto new_vmax { vmax };

        if (velocity.z > 0) {
            new_vmax.z = std::floor(vmax.z) - REPOSITION_AFTER_COLLISION_MARGIN;
            new_vmin.z += new_vmax.z - vmax.z;
        } else {
            new_vmin.z = std::ceil(vmin.z) + REPOSITION_AFTER_COLLISION_MARGIN;
            new_vmax.z += new_vmin.z - vmin.z;
        }

        collision_box.updateVminAndVmax(new_vmin, new_vmax);
        break;
    }

    velocity.x = 0.0f;
    velocity.z = 0.0f;
}
