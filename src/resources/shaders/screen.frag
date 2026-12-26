#version 460 core
out vec4 FragColor;

in vec2 TexCoords;

uniform sampler2D screenTexture;
uniform bool is_view_shadow_map;

void main()
{
    if (!is_view_shadow_map) {
        FragColor = texture(screenTexture, TexCoords);
    } else {
        FragColor = vec4(vec3(texture(screenTexture, TexCoords).r), 1.0f);
    }
}