#include <iostream>
#include <sstream>
#include <random>

#include <SDL3/SDL.h>
#include <stb_image.h>

#define GLM_FORCE_CXX17
#define GLM_FORCE_EXPLICIT_CTOR

#include "chisel.hpp"
#include "shader.hpp"
#include "gl_constants.hpp"
#include "engine_constants.hpp"
#include "block_textures.hpp"
#include "block_registry.hpp"
#include "block_textures.hpp"
#include "camera.hpp"
#include "ray_casting.hpp"
#include "framebuffer.hpp"
#include "imgui_impl_opengl3_loader.h"
#include "ray_casting.hpp"
#include "ubo_view_projection.hpp"
#include "player.hpp"

float jitter() {
    static std::default_random_engine generator;
    static std::uniform_real_distribution<float> distribution(-0.5f, 0.5f);
    return distribution(generator);
}

int main() {
    chisel::System::initialize(SDL_INIT_VIDEO);

    auto p_window     = chisel::makeGLWindow("Chisel Engine v0.2.0");
    auto p_gl_context = chisel::makeGLContext(p_window);
    auto GL_CONSTANTS = chisel::GLConstants::getInstance();

    chisel::enableVsync();
    chisel::lockMouseToWindow(p_window);

    chisel::GUISystem gui_engine { p_window, p_gl_context };

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    stbi_set_flip_vertically_on_load(true);
    setupUBOViewProjection();

    GLuint empty_vao;
    glCreateVertexArrays(1, &empty_vao);

    // Screen Init
    const ShaderProgramID screen_shader_program = glCreateProgram();
    attachShader("resources/shaders/screen.vert", screen_shader_program);
    attachShader("resources/shaders/screen.frag", screen_shader_program);
    linkProgram(screen_shader_program);

    Framebuffer multisample_framebuffer, intermediate_framebuffer;

    intermediate_framebuffer.init();
    multisample_framebuffer.initMultiSample(chisel::EngineConstants::MULTISAMPLE_LEVEL);

    int window_width {};
    int window_height {};
    SDL_GetWindowSize(p_window.get(), &window_width, &window_height);

    intermediate_framebuffer.setSize(window_width, window_height);
    multisample_framebuffer.setSize(window_width, window_height);

    intermediate_framebuffer.setSizedInternalFormat(GL_DEPTH_COMPONENT24);
    multisample_framebuffer.setSizedInternalFormat(GL_DEPTH_COMPONENT24);

    intermediate_framebuffer.setUp();
    multisample_framebuffer.setUp();

    std::array<GLfloat, 24> SCREEN_QUAD_VERTICES {
        // positions   // texCoords
        -1.0f,  1.0f,  0.0f, 1.0f,
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 0.0f,

        -1.0f,  1.0f,  0.0f, 1.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f
    };

    GLuint screen_ssbo;
    glCreateBuffers(1, &screen_ssbo);
    glNamedBufferStorage(screen_ssbo, static_cast<GLsizeiptr>(sizeof(SCREEN_QUAD_VERTICES)), SCREEN_QUAD_VERTICES.data(), 0);

    // Testing
    std::array<GLfloat, 48> SURFACE_VERTICES {
        -1.0,  0.0f, -1.0,  0.0f,  1.0f,  0.0f, 0.0f, 1.0f, // top-left
         1.0,  0.0f , 1.0,  0.0f,  1.0f,  0.0f, 1.0f, 0.0f, // bottom-right
         1.0,  0.0f, -1.0,  0.0f,  1.0f,  0.0f, 1.0f, 1.0f, // top-right
         1.0,  0.0f,  1.0,  0.0f,  1.0f,  0.0f, 1.0f, 0.0f, // bottom-right
        -1.0,  0.0f, -1.0,  0.0f,  1.0f,  0.0f, 0.0f, 1.0f, // top-left
        -1.0,  0.0f,  1.0,  0.0f,  1.0f,  0.0f, 0.0f, 0.0f  // bottom-left
    };

    std::array<GLfloat, 288> CUBE_VERTICES {
        // back face
        -1.0f, -1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0.0f, 0.0f, // bottom-left
         1.0f,  1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 1.0f, 1.0f, // top-right
         1.0f, -1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 1.0f, 0.0f, // bottom-right
         1.0f,  1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 1.0f, 1.0f, // top-right
        -1.0f, -1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0.0f, 0.0f, // bottom-left
        -1.0f,  1.0f, -1.0f,  0.0f,  0.0f, -1.0f, 0.0f, 1.0f, // top-left
        // front face
        -1.0f, -1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f, 0.0f, // bottom-left
         1.0f, -1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f, 0.0f, // bottom-right
         1.0f,  1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f, 1.0f, // top-right
         1.0f,  1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f, 1.0f, // top-right
        -1.0f,  1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f, 1.0f, // top-left
        -1.0f, -1.0f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f, 0.0f, // bottom-left
        // left face
        -1.0f,  1.0f,  1.0f, -1.0f,  0.0f,  0.0f, 1.0f, 0.0f, // top-right
        -1.0f,  1.0f, -1.0f, -1.0f,  0.0f,  0.0f, 1.0f, 1.0f, // top-left
        -1.0f, -1.0f, -1.0f, -1.0f,  0.0f,  0.0f, 0.0f, 1.0f, // bottom-left
        -1.0f, -1.0f, -1.0f, -1.0f,  0.0f,  0.0f, 0.0f, 1.0f, // bottom-left
        -1.0f, -1.0f,  1.0f, -1.0f,  0.0f,  0.0f, 0.0f, 0.0f, // bottom-right
        -1.0f,  1.0f,  1.0f, -1.0f,  0.0f,  0.0f, 1.0f, 0.0f, // top-right
        // right face
         1.0f,  1.0f,  1.0f,  1.0f,  0.0f,  0.0f, 1.0f, 0.0f, // top-left
         1.0f, -1.0f, -1.0f,  1.0f,  0.0f,  0.0f, 0.0f, 1.0f, // bottom-right
         1.0f,  1.0f, -1.0f,  1.0f,  0.0f,  0.0f, 1.0f, 1.0f, // top-right
         1.0f, -1.0f, -1.0f,  1.0f,  0.0f,  0.0f, 0.0f, 1.0f, // bottom-right
         1.0f,  1.0f,  1.0f,  1.0f,  0.0f,  0.0f, 1.0f, 0.0f, // top-left
         1.0f, -1.0f,  1.0f,  1.0f,  0.0f,  0.0f, 0.0f, 0.0f, // bottom-left
        // bottom face
        -1.0f, -1.0f, -1.0f,  0.0f, -1.0f,  0.0f, 0.0f, 1.0f, // top-right
         1.0f, -1.0f, -1.0f,  0.0f, -1.0f,  0.0f, 1.0f, 1.0f, // top-left
         1.0f, -1.0f,  1.0f,  0.0f, -1.0f,  0.0f, 1.0f, 0.0f, // bottom-left
         1.0f, -1.0f,  1.0f,  0.0f, -1.0f,  0.0f, 1.0f, 0.0f, // bottom-left
        -1.0f, -1.0f,  1.0f,  0.0f, -1.0f,  0.0f, 0.0f, 0.0f, // bottom-right
        -1.0f, -1.0f, -1.0f,  0.0f, -1.0f,  0.0f, 0.0f, 1.0f, // top-right
        // top face
        -1.0f,  1.0f, -1.0f,  0.0f,  1.0f,  0.0f, 0.0f, 1.0f, // top-left
         1.0f,  1.0f , 1.0f,  0.0f,  1.0f,  0.0f, 1.0f, 0.0f, // bottom-right
         1.0f,  1.0f, -1.0f,  0.0f,  1.0f,  0.0f, 1.0f, 1.0f, // top-right
         1.0f,  1.0f,  1.0f,  0.0f,  1.0f,  0.0f, 1.0f, 0.0f, // bottom-right
        -1.0f,  1.0f, -1.0f,  0.0f,  1.0f,  0.0f, 0.0f, 1.0f, // top-left
        -1.0f,  1.0f,  1.0f,  0.0f,  1.0f,  0.0f, 0.0f, 0.0f  // bottom-left
    };

    glm::vec3 lighting_pos { 150.0f, 40.0f, 15.0f };

    // glm::mat4 light_projection = glm::ortho(-50.0f, 50.0f, -50.0f,50.0f, 1.0f, 200.0f);
    glm::mat4 light_projection = glm::perspective(glm::radians(50.0f), 16.0f / 9.0f, 0.1f, 200.0f);
    glm::mat4 light_view = glm::lookAt(
        lighting_pos,
        glm::vec3(50.0f, 0.0f, 25.0f),
        glm::vec3(0.0f, 1.0f, 0.0f));

    glm::mat4 light_space_matrix = light_projection * light_view;

    GLuint surface_vertices_buffer {};

    bool blinn = true;

    const ShaderProgramID surface_shader_program = glCreateProgram();
    attachShader("resources/shaders/surface.vert", surface_shader_program);
    attachShader("resources/shaders/surface.frag", surface_shader_program);
    linkProgram(surface_shader_program);

    const ShaderProgramID shadow_program = glCreateProgram();
    attachShader("resources/shaders/shadow.vert", shadow_program);
    attachShader("resources/shaders/shadow.frag", shadow_program);
    linkProgram(shadow_program);

    const ShaderProgramID light_program = glCreateProgram();
    attachShader("resources/shaders/light_source.vert", light_program);
    attachShader("resources/shaders/light_source.frag", light_program);
    linkProgram(light_program);

    GLuint cube_buffer {};
    glCreateBuffers(1, &cube_buffer);
    glNamedBufferStorage(cube_buffer, sizeof(CUBE_VERTICES), CUBE_VERTICES.data(), 0);

    glCreateBuffers(1, &surface_vertices_buffer);
    glNamedBufferStorage(surface_vertices_buffer, sizeof(SURFACE_VERTICES), SURFACE_VERTICES.data(), 0);

    GLuint surface_texture {};
    GLuint noise_map_texture {};
    glCreateTextures(GL_TEXTURE_2D, 1, &noise_map_texture);
    glCreateTextures(GL_TEXTURE_2D, 1, &surface_texture);

    int a, b, c;
    unsigned char* surface_bytes = stbi_load("resources/imgs/wood.jpg", &a, &b, &c, 0);
    glBindTexture(GL_TEXTURE_2D, surface_texture);
    glTextureParameteri(surface_texture, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTextureParameteri(surface_texture, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTextureParameteri(surface_texture, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTextureParameteri(surface_texture, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, a, b, 0, GL_RGB, GL_UNSIGNED_BYTE, surface_bytes);
    glGenerateTextureMipmap(surface_texture);

    stbi_image_free(surface_bytes);

    GLuint depth_map_fbo;
    glCreateFramebuffers(1, &depth_map_fbo);
    constexpr unsigned SHADOW_WIDTH = 4096;
    constexpr unsigned SHADOW_HEIGHT = 4096;

    GLuint depth_map;
    glCreateTextures(GL_TEXTURE_2D, 1, &depth_map);
    glBindTexture(GL_TEXTURE_2D, depth_map);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTextureParameteri(depth_map, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTextureParameteri(depth_map, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTextureParameteri(depth_map, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTextureParameteri(depth_map, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float border_color[] { 1.0f, 1.0f, 1.0f, 1.0f };
    glTextureParameterfv(depth_map, GL_TEXTURE_BORDER_COLOR, border_color);

    glBindFramebuffer(GL_FRAMEBUFFER, depth_map_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth_map, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    constexpr int offset_window_size = 16;
    constexpr int offset_filter_size = 8;
    constexpr int buffer_size = offset_window_size * offset_window_size * offset_filter_size * offset_filter_size * 2;

    GLuint offset_texture {};
    std::vector<GLfloat> offset_data {};
    offset_data.resize(buffer_size);

    size_t index = 0;
    for (int winY = 0; winY < offset_window_size; winY++) {
        for (int winX = 0; winX < offset_window_size; winX++) {
            for (int v = offset_filter_size-1; v >= 0; v--) {
                for (int u = 0; u < offset_filter_size; u++) {
                    float x = ((float)u + 0.5f + jitter()) / (float)(offset_filter_size);
                    float y = ((float)v + 0.5f + jitter()) / (float)(offset_filter_size);

                    offset_data[index]     = std::sqrtf(y) * std::cosf(2.0f * M_PI * x);
                    offset_data[index + 1] = std::sqrtf(y) * std::sinf(2.0f * M_PI * x);
                    index += 2;
                }
            }
        }
    }

    glCreateTextures(GL_TEXTURE_3D, 1, &offset_texture);
    glBindTexture(GL_TEXTURE_3D, offset_texture);
    glTexStorage3D(GL_TEXTURE_3D, 1, GL_RGBA32F, offset_filter_size / 2, offset_window_size, offset_window_size);
    glTexSubImage3D(GL_TEXTURE_3D, 0, 0, 0, 0, offset_filter_size / 2, offset_window_size, offset_window_size, GL_RGBA, GL_FLOAT, offset_data.data());
    glTextureParameteri(offset_texture, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTextureParameteri(offset_texture, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_3D, 0);

    const float aspect_ratio = static_cast<float>(window_width) / window_height;
    Camera cinematic_camera { glm::radians(60.0f), aspect_ratio, 0.1f, 500.0f };
    cinematic_camera.setPosition({ 0, 1.0f, -5.0f });

    bool wireframe = false;
    bool running = true;
    SDL_Event event;

    uint32_t now = SDL_GetTicks();
    uint32_t last = 0;
    float delta_time = 0;

    double elapsed_time = 0;
    double average_elapsed_time = 0;
    int update_counter = 0;
    constexpr int UPDATE_FREQUENCY = 5;

    uint64_t start, end;

    const auto CHISEL_VERSION = std::string(chisel::EngineConstants::ENGINE_VERSION) + ' ' + std::string(chisel::EngineConstants::ENGINE_BUILD_TYPE);
    const auto VENDOR = GL_CONSTANTS.getGLVendor();
    const auto VERSION = GL_CONSTANTS.getGLVersion();
    const auto RENDERER = GL_CONSTANTS.getGLRenderer();
    const auto SHADING = GL_CONSTANTS.getGLShadingLanguageVersion();

    glm::mat4 cube_model_1(1.0f);
    cube_model_1 = glm::translate(cube_model_1, glm::vec3(20.0f, 5.0f, 10.0));
    cube_model_1 = glm::rotate(cube_model_1, glm::radians(-15.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    cube_model_1 = glm::scale(cube_model_1, glm::vec3(5.0f));

    glm::mat4 cube_model_2(1.0f);
    cube_model_2 = glm::translate(cube_model_2, glm::vec3(30.0f, 4.5f, 35.0f));
    cube_model_2 = glm::rotate(cube_model_2, glm::radians(45.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    cube_model_2 = glm::rotate(cube_model_2, glm::radians(15.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    cube_model_2 = glm::scale(cube_model_2, glm::vec3(3.0f));

    glm::mat4 cube_model_3(1.0f);
    cube_model_3 = glm::translate(cube_model_3, glm::vec3(75.0f, 3.0f, 25.0f));
    cube_model_3 = glm::scale(cube_model_3, glm::vec3(2.0f));

    glm::mat4 floor_model(1.0f);
    floor_model = glm::scale(floor_model, glm::vec3(100.0f, 1.0f, 50.0f));

    bool camera = true;
    while (running) {
        start = SDL_GetPerformanceCounter();

        last = now;
        now = SDL_GetTicks();
        delta_time = (static_cast<float>(now) - static_cast<float>(last)) / 1000.0f;

        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (SDL_EVENT_QUIT == event.type) {
                running = false;
            }

            if (SDL_EVENT_KEY_DOWN == event.type) {
                if (SDL_SCANCODE_TAB == event.key.scancode) {
                    bool is_mouse_locked = SDL_GetWindowRelativeMouseMode(p_window.get());
                    if (is_mouse_locked) chisel::unlockMouseFromWindow(p_window);
                    else chisel::lockMouseToWindow(p_window);
                } else if (SDL_SCANCODE_Q == event.key.scancode) {
                    wireframe = not wireframe;
                } else if (SDL_SCANCODE_E == event.key.scancode) {
                    blinn = !blinn;
                    if (blinn) {
                        std::cout << "Blinn" << '\n';
                    } else {
                        std::cout << "No Blinn" << '\n';
                    }
                } else if (SDL_SCANCODE_T == event.key.scancode) {
                    camera = !camera;
                }
            }

            if (SDL_EVENT_MOUSE_BUTTON_DOWN == event.type) {
                if (SDL_BUTTON_LEFT == event.button.button) {
                } else if (SDL_BUTTON_RIGHT == event.button.button) {
                }
            }

            cinematic_camera.pan(event, SDL_GetWindowRelativeMouseMode(p_window.get()));
        }

        activateShaderProgram(shadow_program);
        uniformMat4f(shadow_program, "light_space_matrix", 1, GL_FALSE, light_space_matrix);

        if (camera) {
            cinematic_camera.move(delta_time);
        } else {
            const bool* kb_state = SDL_GetKeyboardState(nullptr);

            glm::vec3 moving_direction(0.0f);

            glm::vec3 front(1.0f, 0.0f, 0.0f);
            glm::vec3 right(0.0f, 0.0f, 1.0f);

            if (kb_state[SDL_SCANCODE_W]) {
                moving_direction += front;
            } if (kb_state[SDL_SCANCODE_S]) {
                moving_direction -= front;
            } if (kb_state[SDL_SCANCODE_A]) {
                moving_direction -= right;
            } if (kb_state[SDL_SCANCODE_D]) {
                moving_direction += right;
            }

            moving_direction.y = 0.0f;

            if (kb_state[SDL_SCANCODE_SPACE]) {
                moving_direction.y += 1.0f;
            } if (kb_state[SDL_SCANCODE_LSHIFT]) {
                moving_direction.y -= 1.0f;
            }

            if (glm::vec3(0.0f) != moving_direction) {
                lighting_pos += glm::normalize(moving_direction) * 35.0f * delta_time;
                light_view = glm::lookAt(
                    lighting_pos,
                    glm::vec3(50.0f, 0.0f, 25.0f),
                    glm::vec3(0.0f, 1.0f, 0.0f));

                light_space_matrix = light_projection * light_view;
            }
        }

        cinematic_camera.updateView();
        setView(cinematic_camera.getView());
        setProjection(cinematic_camera.getProjection());

        glEnable(GL_DEPTH_TEST);
        // glCullFace(GL_FRONT);
        glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
        glBindFramebuffer(GL_FRAMEBUFFER, depth_map_fbo);
        glClear(GL_DEPTH_BUFFER_BIT);
        uniformMat4f(shadow_program, "model", 1, GL_FALSE, floor_model);
        glBindTextureUnit(0, depth_map);
        glBindVertexArray(empty_vao);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, surface_vertices_buffer);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(empty_vao);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, cube_buffer);
        uniformMat4f(shadow_program, "model", 1, GL_FALSE, cube_model_1);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        uniformMat4f(shadow_program, "model", 1, GL_FALSE, cube_model_2);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        uniformMat4f(shadow_program, "model", 1, GL_FALSE, cube_model_3);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        // glCullFace(GL_BACK);

        glViewport(0, 0, window_width, window_height);
        intermediate_framebuffer.bind();

        chisel::clearWindow(0.6f, 0.6f, 0.6f, 1.0f);
        activateShaderProgram(surface_shader_program);
        bindUBOViewProjection();
        uniformMat4f(surface_shader_program, "model", 1, GL_FALSE, floor_model);
        uniformMat4f(surface_shader_program, "light_space_matrix", 1, GL_FALSE, light_space_matrix);
        uniformVec3(surface_shader_program, "light_position", lighting_pos);
        uniformVec3(surface_shader_program, "eye_position", cinematic_camera.getPosition());
        uniformBool(surface_shader_program, "blinn", blinn);

        uniformFloat(surface_shader_program, "offset_filter_size", offset_filter_size);
        uniformFloat(surface_shader_program, "random_radius", 15.0f);
        uniformFloat(screen_shader_program, "near_plane", 0.1f);
        uniformFloat(screen_shader_program, "far_plane", 100.0f);
        glBindTextureUnit(0, surface_texture);
        glBindTextureUnit(1, depth_map);
        glBindTextureUnit(2, offset_texture);

        glBindVertexArray(empty_vao);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, surface_vertices_buffer);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        glBindVertexArray(empty_vao);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, cube_buffer);
        uniformMat4f(surface_shader_program, "model", 1, GL_FALSE, cube_model_1);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        uniformMat4f(surface_shader_program, "model", 1, GL_FALSE, cube_model_2);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        uniformMat4f(surface_shader_program, "model", 1, GL_FALSE, cube_model_3);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        glm::mat4 light_cube(1.0f);
        light_cube = glm::translate(light_cube, lighting_pos);
        light_cube = glm::scale(light_cube, glm::vec3(5.0f));
        activateShaderProgram(light_program);
        bindUBOViewProjection();
        uniformMat4f(light_program, "model", 1, GL_FALSE, light_cube);
        glBindVertexArray(empty_vao);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, cube_buffer);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_DEPTH_TEST);
        glBindVertexArray(empty_vao);
        activateShaderProgram(screen_shader_program);
        uniformBool(screen_shader_program, "main_view", true);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, screen_ssbo);
        glBindTextureUnit(0, intermediate_framebuffer.getTextureName());
        glDrawArrays(GL_TRIANGLES, 0, 6);

        glViewport(window_width-640, window_height-360, 640, 360);
        uniformBool(screen_shader_program, "main_view", false);
        uniformFloat(screen_shader_program, "near_plane", 0.1f);
        uniformFloat(screen_shader_program, "far_plane", 100.0f);
        glBindTextureUnit(0, depth_map);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        end = SDL_GetPerformanceCounter();
        elapsed_time += static_cast<double>(end - start) / static_cast<double>(SDL_GetPerformanceFrequency());
        update_counter++;

        if (UPDATE_FREQUENCY-1 == update_counter) {
            average_elapsed_time = elapsed_time / static_cast<double>(UPDATE_FREQUENCY);
            update_counter = 0;
            elapsed_time = 0;
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("Debug", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::SetWindowPos(ImVec2(0, 0), 0);

        ImGui::Text("Avg. Frame Generation Time - %d frame(s): %.3lf ms", UPDATE_FREQUENCY, average_elapsed_time * 1000.0f);
        ImGui::Text("Coordinates: %f, %f, %f", cinematic_camera.getPosition().x, cinematic_camera.getPosition().y, cinematic_camera.getPosition().z);
        ImGui::Text("Cardinal Direction: %s", cinematic_camera.getCardinalDirection().c_str());

        ImGui::NewLine();

        ImGui::Text("Chisel Build: %s",             CHISEL_VERSION.c_str());
        ImGui::Text("GPU Vendor: %s",               VENDOR   ? reinterpret_cast<const char*>(VENDOR)   : "Unknown");
        ImGui::Text("Version: %s",                  VERSION  ? reinterpret_cast<const char*>(VERSION)  : "Unknown");
        ImGui::Text("Renderer: %s",                 RENDERER ? reinterpret_cast<const char*>(RENDERER) : "Unknown");
        ImGui::Text("Shading Language Version: %s", SHADING  ? reinterpret_cast<const char*>(SHADING)  : "Unknown");

        ImGui::End();

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        chisel::swapBuffers(p_window);
    }
}