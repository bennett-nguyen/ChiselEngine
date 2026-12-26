#version 460 core

struct VertexData {
    float data[3];
};

layout(binding = 0, std430) restrict readonly buffer Vertices {
    VertexData in_vertices[];
};

layout(binding = 0, std140) uniform ViewProjection {
    mat4 view;
    mat4 projection;
};

uniform mat4 model;

vec3 getPosition(int index) {
    return vec3(
        in_vertices[index].data[0],
        in_vertices[index].data[1],
        in_vertices[index].data[2]
    );
}

void main() {
    gl_Position = projection * view * model * vec4(getPosition(gl_VertexID), 1.0f);
}