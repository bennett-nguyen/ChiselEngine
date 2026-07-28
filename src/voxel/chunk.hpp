#ifndef CHUNK_HPP
#define CHUNK_HPP

#include <array>
#include <vector>
#include <memory>
#include <algorithm>
#include <ostream>
#include <iostream>
#include <algorithm>

#include <glad/gl.h>
#include <unordered_map>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "aabb.hpp"
#include "gl_constants.hpp"
#include "proc_gen.hpp"
#include "direction.hpp"
#include "conversions.hpp"
#include "block_registry.hpp"

class Chunk;
using ChunkPtr = std::unique_ptr<Chunk>;

[[nodiscard]] inline bool isVoxelAtChunkBoundaryEast(const LocalPosition local) {
    return chisel::ChunkDataConstants::CHUNK_SIZE-1 == local.z;
}

[[nodiscard]] inline bool isVoxelAtChunkBoundaryWest(const LocalPosition local) {
    return 0 == local.z;
}

[[nodiscard]] inline bool isVoxelAtChunkBoundaryNorth(const LocalPosition local) {
    return chisel::ChunkDataConstants::CHUNK_SIZE-1 == local.x;
}

[[nodiscard]] inline bool isVoxelAtChunkBoundarySouth(const LocalPosition local) {
    return 0 == local.x;
}

[[nodiscard]] inline bool isVoxelAtChunkBoundaryTop(const LocalPosition local) {
    return chisel::ChunkDataConstants::CHUNK_HEIGHT-1 == local.y;
}

[[nodiscard]] inline bool isVoxelAtChunkBoundaryBottom(const LocalPosition local) {
    return 0 == local.y;
}

struct Vertex {
    GLuint packed_data {};

    Vertex() = default;
    ~Vertex() = default;

    Vertex(int vertex_index, const LocalPosition &voxel_origin, unsigned ao_id, Direction face_direction, chisel::types::VoxelID voxel_id);

    Vertex(Vertex&& other) noexcept {
        packed_data = other.packed_data;
    }

    void appendBits(unsigned data, unsigned size);
};

struct ChunkMesh {
    GLuint ssbo_vertices {}, ebo {}, vao {};

    std::vector<Vertex> vertices {};
    std::vector<GLuint> indices {};
};

struct ChunkNeighbors {
    const Chunk* north {};
    const Chunk* south {};
    const Chunk* east {};
    const Chunk* west {};

    const Chunk* north_east {};
    const Chunk* north_west {};
    const Chunk* south_east {};
    const Chunk* south_west {};
};

class Chunk {
    ChunkMesh mesh;
    chisel::ChunkAABB bounding_box {};
    ChunkPosition position {};
    ChunkNeighbors neighbors {};

    std::array<chisel::types::VoxelID, chisel::ChunkDataConstants::CHUNK_VOLUME> voxel_ids {};
    std::array<float, chisel::ChunkDataConstants::CHUNK_AREA> height_map {};

    bool is_empty = true;
    bool is_built = false;

    // kill me
    [[nodiscard]] bool isVoidEastNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidWestNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidNorthNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidSouthNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidTopNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidBottomNeighbor(LocalPosition) const;

    [[nodiscard]] bool isVoidNorthEastNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidNorthWestNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidSouthEastNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidSouthWestNeighbor(LocalPosition) const;

    [[nodiscard]] bool isVoidTopNorthNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidTopSouthNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidTopEastNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidTopWestNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidTopNorthEastNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidTopNorthWestNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidTopSouthEastNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidTopSouthWestNeighbor(LocalPosition) const;

    [[nodiscard]] bool isVoidBottomNorthNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidBottomSouthNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidBottomEastNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidBottomWestNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidBottomNorthEastNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidBottomNorthWestNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidBottomSouthEastNeighbor(LocalPosition) const;
    [[nodiscard]] bool isVoidBottomSouthWestNeighbor(LocalPosition) const;

    [[nodiscard]] std::array<unsigned, 4> getVertexAO(Direction, LocalPosition) const;

    void setBuilt(bool);
    void setEmpty(bool);
public:
    Chunk() = default;
    explicit Chunk(const ChunkPosition position) : position(position) {}

    ~Chunk() { destroyMesh(); }

    void fetchNeighbors(const ChunkNeighbors &);

    void preload();
    void buildVoxels();
    void buildMesh();

    void destroyMesh();
    void resetVoxels();

    void render() const;

    void setPosition(ChunkPosition position);
    void setVoxelIDAtPosition(chisel::types::VoxelID voxel_id, LocalPosition local);

    [[nodiscard]] bool isBuilt() const;
    [[nodiscard]] bool isEmpty() const;
    [[nodiscard]] bool isVoidAt(LocalPosition local) const;
    [[nodiscard]] bool isChunkVisible(const std::array<glm::vec4, 6>& frustum_planes) const;

    [[nodiscard]] chisel::types::VoxelID getVoxelID(LocalPosition local) const;

    [[nodiscard]] float getNoise(int x, int z) const;
};

#endif