#version 460 core
out vec4 frag_color;

layout(binding = 0) uniform sampler2DArray texture_array;
layout(binding = 1) uniform sampler2D shadow_map;

in vec2 fs_uv_coords;
in float fs_shades;
in vec4 fragment_position_light_space;

flat in uint fs_face_id;
flat in uint fs_voxel_id;

vec4 texture2DArrayAA(sampler2DArray tex, vec2 uv) {
    vec2 texsize = textureSize(tex, 0).xy;
    vec2 uv_texspace = uv * texsize;
    vec2 seam = floor(uv_texspace + .5f);
    uv_texspace = (uv_texspace-seam) / fwidth(uv_texspace) + seam;
    uv_texspace = clamp(uv_texspace, seam - .5f, seam + .5f);
    return texture(tex, vec3(uv_texspace / texsize, fs_voxel_id));
}

float shadowCalculation(vec4 frag_pos_light_space) {
    vec3 proj_coords = frag_pos_light_space.xyz / frag_pos_light_space.w;
    proj_coords = proj_coords * 0.5f + vec3(0.5f);
    if (proj_coords.z > 1.0f) return 0.0f;

    float current_depth = proj_coords.z;
    float closest_depth = texture(shadow_map, proj_coords.xy).r;

    return current_depth - 0.0001f > closest_depth ? 0.6f : 0.0f;
}

void main() {
    vec2 face_uv = fs_uv_coords;
    face_uv.x = (fs_uv_coords.x / 6) + (float(fs_face_id) / 6);

    vec3 tex_color = texture2DArrayAA(texture_array, face_uv).rgb;
    float shadow = shadowCalculation(fragment_position_light_space);
    vec4 final_color = vec4(tex_color * fs_shades * (1.0f - shadow), 1.0f);
    frag_color = final_color;
}
