#version 460 core

struct VertexData {
    float data[8];
};

layout(binding = 0, std430) restrict readonly buffer Vertices {
    VertexData in_vertices[];
};

layout(binding = 0, std140) uniform ViewProjection {
    mat4 view;
    mat4 projection;
};

uniform mat4 model;
uniform mat4 light_space_matrix;

out vec4 fragment_position_light_space;
out vec2 tex_coord;
out vec3 normal;
out vec3 fragment_position;

vec3 getPosition(int index) {
    return vec3(
        in_vertices[index].data[0],
        in_vertices[index].data[1],
        in_vertices[index].data[2]
    );
}

vec2 getUV(int index) {
    return vec2(
        in_vertices[index].data[6],
        in_vertices[index].data[7]
    );
}

vec3 getNormal(int index) {
    return vec3(
        in_vertices[index].data[3],
        in_vertices[index].data[4],
        in_vertices[index].data[5]
    );
}

void main() {
    vec3 position = getPosition(gl_VertexID);

    tex_coord = getUV(gl_VertexID);
    normal = transpose(inverse(mat3(model))) * normalize(getNormal(gl_VertexID));
    fragment_position = vec3(model * vec4(position, 1.0f));
    fragment_position_light_space = light_space_matrix * vec4(fragment_position, 1.0f);

    gl_Position = projection * view * vec4(fragment_position, 1.0f);
}