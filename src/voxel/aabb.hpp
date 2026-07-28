#ifndef AABB_HPP
#define AABB_HPP

#include <glm/vec3.hpp>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/extended_min_max.hpp>

#include "direction.hpp"
#include "conversions.hpp"

namespace chisel {
    struct AABB {
        virtual ~AABB() = default;

        virtual void updateVminAndVmax(const glm::vec3 &vmin, const glm::vec3 &vmax);
        virtual void translateWithDirection(const glm::vec3& direction);

        [[nodiscard]] const glm::vec3& getVmin() const { return vmin; }
        [[nodiscard]] const glm::vec3& getVmax() const { return vmax; }

    protected:
        glm::vec3 vmin {};
        glm::vec3 vmax {};
    };

    struct ChunkAABB final : AABB {
        void translateToNewChunkPosition(const ChunkPosition& chunk);
        void updateWithCubeFace(Direction face, const LocalPosition& voxel_origin);
    };

    struct PlayerCollisionBox final : AABB {
        PlayerCollisionBox() = default;

        void updateFeetPosition(const glm::vec3& new_feet_position);
        void updateVminAndVmax(const glm::vec3 &vmin, const glm::vec3 &vmax) override;

        void translateWithDirection(const glm::vec3 &direction) override;

        [[nodiscard]] const glm::vec3& getFeetPosition() const { return feet_position; }
        [[nodiscard]] const glm::vec3& getEyePosition() const { return eye_position; };

    private:
        glm::vec3 feet_position {};
        glm::vec3 eye_position {};
    };
}

#endif
