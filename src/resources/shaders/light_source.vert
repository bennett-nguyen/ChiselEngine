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

vec3 getPosition(int index) {
    return vec3(
            in_vertices[index].data[0],
            in_vertices[index].data[1],
            in_vertices[index].data[2]
    );
}

uniform mat4 model;

void main() {
    vec3 position = getPosition(gl_VertexID);
    gl_Position = projection * view * vec4(vec3(model * vec4(position, 1.0f)), 1.0f);
}