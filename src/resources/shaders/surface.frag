#version 460 core

in vec2 tex_coord;
in vec3 normal;
in vec3 fragment_position;
in vec4 fragment_position_light_space;

out vec4 out_color;

layout(binding = 0) uniform sampler2D tex0;
layout(binding = 1) uniform sampler2D shadow_map;
layout(binding = 2) uniform sampler3D offset_map;

uniform vec3 light_position;
uniform vec3 eye_position;
uniform bool blinn;

uniform float offset_filter_size;
uniform float random_radius;

const float ambient_strength = 0.1f;
const vec3 light_color = vec3(1.0f);
const float specular_strength = 0.3f;

uniform float near_plane;
uniform float far_plane;

float linearizeDepth(float depth) {
    float z = depth * 2.0 - 1.0; // Back to NDC
    return (2.0 * near_plane * far_plane) / (far_plane + near_plane - z * (far_plane - near_plane));
}

float sampleShadowMap(vec3 proj_coords, vec2 sampling_point, float bias) {
    float closest_depth = linearizeDepth(texture(shadow_map, sampling_point).r) / far_plane;
    float current_depth = proj_coords.z;
    return current_depth - bias > closest_depth ? 1.0f : 0.0f;
}

float shadowCalculationOrtho(vec4 frag_pos_light_space, vec3 surface_normal, vec3 light_direction) {
    ivec3 offset_coord;
    vec2 f = mod(gl_FragCoord.xy, textureSize(offset_map, 0).yz);
    offset_coord.yz = ivec2(f);
    vec3 proj_coords = frag_pos_light_space.xyz / frag_pos_light_space.w;
    proj_coords = proj_coords * 0.5f + 0.5f;
    if(proj_coords.z > 1.0) return 0.0f;

    float bias = 0.0f;
//    float bias = max(0.01 * (1.0 - dot(normal, light_direction)), 0.005);

    int samples_div_2 = int((offset_filter_size * offset_filter_size) / 2);
    float shadow = 0.0f;
    float sum = 0.0f;
    ivec2 texture_size = textureSize(shadow_map, 0);
    vec2 texel_size = vec2(1.0f / texture_size.x, 1.0f / texture_size.y);

    vec2 sampling_point;

    for (int i = 0; i < int(offset_filter_size); i++) {
        offset_coord.x = i;
        vec4 offset = texelFetch(offset_map, offset_coord, 0) * random_radius;
        sampling_point = proj_coords.xy + offset.rg * texel_size;
        sum += sampleShadowMap(proj_coords, sampling_point, bias);

        sampling_point = proj_coords.xy + offset.ba * texel_size;
        sum += sampleShadowMap(proj_coords, sampling_point, bias);
    }

    shadow = sum / (offset_filter_size * 2.0f);

    if (shadow == 0.0f && shadow == 1.0f) {
        for (int i = int(offset_filter_size); i < samples_div_2; i++) {
            offset_coord.x = i;
            vec4 offset = texelFetch(offset_map, offset_coord, 0) * random_radius;
            sampling_point = proj_coords.xy + offset.rg * texel_size;
            sum += sampleShadowMap(proj_coords, sampling_point, bias);

            sampling_point = proj_coords.xy + offset.ba * texel_size;
            sum += sampleShadowMap(proj_coords, sampling_point, bias);
        }

        shadow = sum / float(samples_div_2 * 2.0f);
    }

    return shadow;
}

void shadowCalculationPerspective(vec4 frag_pos_light_space) {
    
}

void main() {
    vec3 color = texture(tex0, tex_coord).rgb;
    vec3 ambient = light_color * ambient_strength;

    vec3 light_direction = normalize(light_position - fragment_position);
    float diff = max(0.0f, dot(light_direction, normal));
    vec3 diffuse = diff * light_color;

    vec3 eye_direction = normalize(eye_position - fragment_position);
    vec3 reflection_vector = reflect(-light_direction, normal);
    vec3 halfway_direction = normalize(light_direction + eye_direction);

    float spec;

    if (blinn) {
        spec = pow(max(0.0f, dot(normal, halfway_direction)), 128);
    } else {
        spec = pow(max(0.0f, dot(eye_direction, reflection_vector)), 32);
    }

    vec3 specular = spec * light_color;
    float shadow = shadowCalculation(fragment_position_light_space, normal, light_direction);

    vec3 lighting = (ambient + shadow * (diffuse + specular));
    out_color = vec4(lighting * color.rgb, 1.0f);
}