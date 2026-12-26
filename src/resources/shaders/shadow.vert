#version 460 core

#define X_SIZE 4
#define Y_SIZE 7
#define Z_SIZE 4
#define AO_ID_SIZE 2
#define FACE_ID_SIZE 3
#define VOXEL_ID_SIZE 8

struct VertexData {
    uint packed_data;
};

layout(binding = 0, std430) restrict readonly buffer Vertices {
    VertexData in_vertices[];
};

uniform mat4 light_space_matrix;
uniform mat4 model;

vec4 position;

uint popBits(uint base, int size) {
    return base >> size;
}

void unpack(int vertex_id) {
    uint packed_data = in_vertices[vertex_id].packed_data;
    uint ao_id, face_id, voxel_id;

    voxel_id = bitfieldExtract(packed_data, 0, VOXEL_ID_SIZE);
    packed_data = popBits(packed_data, VOXEL_ID_SIZE);

    face_id  = bitfieldExtract(packed_data, 0, FACE_ID_SIZE);
    packed_data = popBits(packed_data, FACE_ID_SIZE);

    ao_id    = bitfieldExtract(packed_data, 0, AO_ID_SIZE);
    packed_data = popBits(packed_data, AO_ID_SIZE);

    uint z = bitfieldExtract(packed_data, 0, Z_SIZE);
    packed_data = popBits(packed_data, Z_SIZE);

    uint y = bitfieldExtract(packed_data, 0, Y_SIZE);
    packed_data = popBits(packed_data, Y_SIZE);

    uint x = bitfieldExtract(packed_data, 0, X_SIZE);

    position = vec4(x, y, z, 1.0f);
}

void main() {
    unpack(gl_VertexID);
    gl_Position = light_space_matrix * model * position;
}