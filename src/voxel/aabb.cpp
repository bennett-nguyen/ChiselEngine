#include "aabb.hpp"

void chisel::AABB::updateVminAndVmax(const glm::vec3& new_vmin, const glm::vec3& new_vmax) {
    vmin = new_vmin;
    vmax = new_vmax;
}

void chisel::AABB::translateWithDirection(const glm::vec3& direction) {
    vmin += direction;
    vmax += direction;
}

void chisel::ChunkAABB::translateToNewChunkPosition(const ChunkPosition& chunk) {
    vmax += glm::vec3(1.0f);
    const glm::mat4 chunk_model = Conversion::toChunkModel(chunk);
    vmin = glm::vec3(chunk_model * glm::vec4(vmin.x, vmin.y, vmin.z, 1.0f));
    vmax = glm::vec3(chunk_model * glm::vec4(vmax.x, vmax.y, vmax.z, 1.0f));
}

void chisel::ChunkAABB::updateWithCubeFace(const Direction face, const LocalPosition& voxel_origin) {
    const glm::vec3 v0 = voxel_origin + FACE_VERTICES.at(face).at(0);
    const glm::vec3 v1 = voxel_origin + FACE_VERTICES.at(face).at(1);
    const glm::vec3 v2 = voxel_origin + FACE_VERTICES.at(face).at(2);
    const glm::vec3 v3 = voxel_origin + FACE_VERTICES.at(face).at(3);

    const glm::vec3 min_v = glm::min(v0, v1, v2, v3);
    const glm::vec3 max_v = glm::max(v0, v1, v2, v3);

    vmin = glm::min(vmin, min_v);
    vmax = glm::max(vmax, max_v);
}

void chisel::PlayerCollisionBox::updateVminAndVmax(const glm::vec3 &vmin, const glm::vec3 &vmax) {
    using EngineConstants::HALF_PLAYER_WIDTH;
    using EngineConstants::EYE_HEIGHT_FROM_FEET;

    this->vmin = vmin;
    this->vmax = vmax;

    constexpr glm::vec3 feet_offset { HALF_PLAYER_WIDTH, 0, HALF_PLAYER_WIDTH };
    feet_position = vmin + feet_offset;

    eye_position = feet_position;
    eye_position.y += EYE_HEIGHT_FROM_FEET;
}

void chisel::PlayerCollisionBox::updateFeetPosition(const glm::vec3 &new_feet_position) {
    using EngineConstants::HALF_PLAYER_WIDTH;
    using EngineConstants::PLAYER_HEIGHT;
    using EngineConstants::EYE_HEIGHT_FROM_FEET;

    feet_position = new_feet_position;
    constexpr glm::vec3 vmin_offset { HALF_PLAYER_WIDTH, 0, HALF_PLAYER_WIDTH };
    constexpr glm::vec3 vmax_offset { HALF_PLAYER_WIDTH, PLAYER_HEIGHT, HALF_PLAYER_WIDTH };

    vmin = feet_position - vmin_offset;
    vmax = feet_position + vmax_offset;

    eye_position = feet_position;
    eye_position.y += EYE_HEIGHT_FROM_FEET;
}

void chisel::PlayerCollisionBox::translateWithDirection(const glm::vec3 &direction) {
    vmin += direction;
    vmax += direction;
    eye_position += direction;
    feet_position += direction;
}
