#include <iostream>
#include <sstream>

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
#include "ray_casting.hpp"
#include "ubo_view_projection.hpp"
#include "player.hpp"

void loadWorld(chisel::ChunkPool& pool, const ChunkPosition player_position) {
    const int X_MIN = -static_cast<int>(chisel::EngineConstants::LOAD_DISTANCE) + player_position.x;
    const int X_MAX =  static_cast<int>(chisel::EngineConstants::LOAD_DISTANCE) + player_position.x;
    const int Z_MIN = -static_cast<int>(chisel::EngineConstants::LOAD_DISTANCE) + player_position.z;
    const int Z_MAX =  static_cast<int>(chisel::EngineConstants::LOAD_DISTANCE) + player_position.z;

    const ChunkPosition CORNER_1 { X_MIN, 0, Z_MIN };
    const ChunkPosition CORNER_2 { X_MAX, 0, Z_MIN };
    const ChunkPosition CORNER_3 { X_MIN, 0, Z_MAX };
    const ChunkPosition CORNER_4 { X_MAX, 0, Z_MAX };
    const ChunkPosition CENTER   { player_position.x, 0, player_position.z };

    const std::array starting_points = { CORNER_1, CORNER_2, CORNER_3, CORNER_4, CENTER };
    constexpr std::array directions = { Direction::North, Direction::South, Direction::East, Direction::West };

    std::queue<ChunkPosition> build_queue {};

    for (auto const &point : starting_points) {
        if (pool.isPositionUsed(point)) continue;
        pool.use(point);
        pool.enqueueForBuilding(point);
        build_queue.push(point);
    }

    while (not build_queue.empty()) {
        ChunkPosition position = build_queue.front();
        build_queue.pop();

        for (auto const &direction : directions) {
            const ChunkPosition neighbor = position + CHUNK_NEIGHBORS_DIRECTION.at(direction);
            if (pool.isPositionUsed(neighbor)) {
                if (not pool.isBuilt(neighbor)) continue;
                pool.enqueueForRebuilding(neighbor);
                continue;
            }

            if (X_MIN > neighbor.x || neighbor.x > X_MAX || Z_MIN > neighbor.z || neighbor.z > Z_MAX) continue;

            build_queue.push(neighbor);
            pool.use(neighbor);
            pool.enqueueForBuilding(neighbor);
        }
    }
}

void removeChunks(chisel::ChunkPool& pool, const ChunkPosition player_position) {
    const int X_MIN = -static_cast<int>(chisel::EngineConstants::LOAD_DISTANCE) + player_position.x;
    const int X_MAX =  static_cast<int>(chisel::EngineConstants::LOAD_DISTANCE) + player_position.x;
    const int Z_MIN = -static_cast<int>(chisel::EngineConstants::LOAD_DISTANCE) + player_position.z;
    const int Z_MAX =  static_cast<int>(chisel::EngineConstants::LOAD_DISTANCE) + player_position.z;

    const auto& used_chunks = pool.getUsedChunks();

    for (const auto &position : used_chunks) {
        if (X_MIN <= position.x && position.x <= X_MAX &&
                Z_MIN <= position.z && position.z <= Z_MAX) continue;

        pool.recycle(position);
    }
}

ShaderID initializeChunkVertexShader() {
    std::ostringstream INJECTED_VERTEX_CODE;
    INJECTED_VERTEX_CODE << "#version 460 core\n\n";
    INJECTED_VERTEX_CODE << "#define X_SIZE "           << chisel::ChunkDataConstants::X_SIZE << "\n";
    INJECTED_VERTEX_CODE << "#define Y_SIZE "           << chisel::ChunkDataConstants::Y_SIZE << "\n";
    INJECTED_VERTEX_CODE << "#define Z_SIZE "           << chisel::ChunkDataConstants::Z_SIZE << "\n";
    INJECTED_VERTEX_CODE << "#define AO_ID_SIZE "       << chisel::ChunkDataConstants::AO_ID_SIZE << "\n";
    INJECTED_VERTEX_CODE << "#define FACE_ID_SIZE "     << chisel::ChunkDataConstants::FACE_ID_SIZE << "\n";
    INJECTED_VERTEX_CODE << "#define VOXEL_ID_SIZE "    << chisel::ChunkDataConstants::VOXEL_ID_SIZE << "\n\n";

    INJECTED_VERTEX_CODE << "const float shades[6] = float[6](1.0, 0.7, 0.8, 0.6, 0.84, 0.8);\n";
    INJECTED_VERTEX_CODE << "const float ao[4] = float[4](0.7, 0.8, 0.9, 1.0);\n\n";

    INJECTED_VERTEX_CODE << "const int uv_indices[24] = int[24](\n";
    INJECTED_VERTEX_CODE << "    2, 0, 1, 3, // Top\n";
    INJECTED_VERTEX_CODE << "    0, 2, 3, 1, // Bottom\n";
    INJECTED_VERTEX_CODE << "    2, 3, 1, 0, // North\n";
    INJECTED_VERTEX_CODE << "    0, 1, 3, 2, // South\n";
    INJECTED_VERTEX_CODE << "    0, 1, 3, 2, // East\n";
    INJECTED_VERTEX_CODE << "    2, 3, 1, 0  //West\n);\n\n";

    INJECTED_VERTEX_CODE << "const vec2 uv_coords[4] = vec2[4](\n";
    INJECTED_VERTEX_CODE << "    vec2(0.0f, 0.0f), vec2(0.0f, 1.0f),\n";
    INJECTED_VERTEX_CODE << "    vec2(1.0f, 0.0f), vec2(1.0f, 1.0f)\n);\n";

    std::string VERTEX_CODE = getFileContent("resources/shaders/chunk.vert");

    const auto STR_INJECTED = INJECTED_VERTEX_CODE.str();
    GLchar const* VERTEX_SOURCES[] { STR_INJECTED.c_str(), VERTEX_CODE.c_str() };
    const GLint VERTEX_SOURCES_LENGTH[] { static_cast<GLint>(STR_INJECTED.size()), static_cast<GLint>(VERTEX_CODE.size()) };

    const ShaderID chunk_vertex_shader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(chunk_vertex_shader, 2, VERTEX_SOURCES, VERTEX_SOURCES_LENGTH);
    glCompileShader(chunk_vertex_shader);
    shaderCompilationCheck(chunk_vertex_shader);

    return chunk_vertex_shader;
}

int main(int argc, char** argv) {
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

    auto& block_registry = chisel::BlockRegistry::getInstance();
    chisel::BlockTextures block_textures;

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

    // Crosshair Init
    std::array<GLfloat, 24> CROSSHAIR_VERTICES {
        // pos      // tex
        0.0f, 1.0f, 0.0f, 1.0f,
        1.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f,

        0.0f, 1.0f, 0.0f, 1.0f,
        1.0f, 1.0f, 1.0f, 1.0f,
        1.0f, 0.0f, 1.0f, 0.0f
    };

    GLuint ssbo_crosshair_vertices;
    constexpr auto VERTEX_BUFFER_SIZE = static_cast<GLsizeiptr>(sizeof(CROSSHAIR_VERTICES));
    const auto VERTEX_DATA = reinterpret_cast<void*>(CROSSHAIR_VERTICES.data());

    glCreateBuffers(1, &ssbo_crosshair_vertices);
    glNamedBufferStorage(ssbo_crosshair_vertices, VERTEX_BUFFER_SIZE, VERTEX_DATA, 0);

    int width, height, numCh;
    unsigned char* bytes = stbi_load("resources/imgs/crosshair.png", &width, &height, &numCh, 0);

    GLuint crosshair_texture;
    glCreateTextures(GL_TEXTURE_2D, 1, &crosshair_texture);
    glTextureParameteri(crosshair_texture, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTextureParameteri(crosshair_texture, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTextureParameteri(crosshair_texture, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTextureParameteri(crosshair_texture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

    glTextureStorage2D(crosshair_texture, 1, GL_RGBA8, width, height);
    glTextureSubImage2D(crosshair_texture, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, bytes);
    glGenerateTextureMipmap(crosshair_texture);
    stbi_image_free(bytes);

    constexpr float crosshair_scale = 25.0f;
    const glm::mat4 ortho_projection = glm::ortho(0.0f, static_cast<float>(window_width), static_cast<float>(window_height), 0.0f, -1.0f, 1.0f);
    auto crosshair_model = glm::translate(glm::mat4(1.0f), glm::vec3((static_cast<float>(window_width) - crosshair_scale) * 0.5f, (static_cast<float>(window_height) - crosshair_scale) * 0.5f, 0.0f));
    crosshair_model = glm::scale(crosshair_model, glm::vec3(crosshair_scale));

    const ShaderProgramID crosshair_shader_program = glCreateProgram();
    attachShader("resources/shaders/crosshair.vert", crosshair_shader_program);
    attachShader("resources/shaders/crosshair.frag", crosshair_shader_program);
    linkProgram(crosshair_shader_program);

    const ShaderProgramID sky_shader_program = glCreateProgram();
    attachShader("resources/shaders/sky.vert", sky_shader_program);
    attachShader("resources/shaders/sky.frag", sky_shader_program);
    linkProgram(sky_shader_program);

    std::array<GLfloat, 18> sun_vertices {
        -0.5f, 0.5f, 0.0f,
         0.5f, 0.5f, 0.0f,
         0.5f, -0.5f, 0.0f,

         0.5f, -0.5f, 0.0f,
        -0.5f, -0.5f, 0.0f,
        -0.5f, 0.5f, 0.0f,
    };

    GLuint sun_buffer;
    glCreateBuffers(1, &sun_buffer);
    glNamedBufferStorage(sun_buffer, sizeof(sun_vertices), sun_vertices.data(), 0);

    // World Init
    const ShaderProgramID chunk_shader_program = glCreateProgram();

    ShaderID chunk_vertex_shader = initializeChunkVertexShader();
    attachShader(chunk_vertex_shader, chunk_shader_program);
    attachShader("resources/shaders/chunk.frag", chunk_shader_program);
    linkProgram(chunk_shader_program);

    const float aspect_ratio = static_cast<float>(window_width) / window_height;
    Camera cinematic_camera { glm::radians(60.0f), aspect_ratio, 0.1f, 20000.0f };
    Camera player_camera { glm::radians(60.0f), aspect_ratio, 0.1f, 20000.0f };
    Player player {};

    player.updateFeetPosition({ 5.0f, 250.0f, 5.0f });
    player_camera.setPosition(player.getEyePosition());
    cinematic_camera.setPosition({ 0, 80.0f, -10.0f });

    RayCastResult ray_cast_result {};
    ChunkPosition prev_player_position, current_player_position;

    bool is_using_cinematic_camera = false;
    bool is_switching_controls = false;

    prev_player_position = Conversion::toChunk(player_camera.getPosition());
    current_player_position = Conversion::toChunk(player_camera.getPosition());

    chisel::ChunkPool pool {};
    loadWorld(pool, current_player_position);

    // Game State
    bool enable_break_block = false;
    bool enable_place_block = false;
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

    chisel::types::VoxelID current_block {};
    float global_time = 0.0f;

    glm::vec3 sun_looking_at_player_when_sun_at_east(0.0f, 0.0f, -1.0f);

    float sun_radius = 450.0f;
    glm::vec3 sun_origin_position(0.0f, 0.0f, sun_radius);

    // terrain shadow map
    GLuint shadow_map;
    GLuint depth_fbo;
    constexpr std::array<GLfloat, 4> border_color { 1.0f, 1.0f, 1.0f, 1.0f };
    constexpr int SHADOW_MAP_SIZE = 4096;

    glCreateTextures(GL_TEXTURE_2D, 1, &shadow_map);
    glBindTexture(GL_TEXTURE_2D, shadow_map);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_MAP_SIZE, SHADOW_MAP_SIZE, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTextureParameteri(shadow_map, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(shadow_map, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTextureParameterfv(shadow_map, GL_TEXTURE_BORDER_COLOR, border_color.data());
    glTextureParameteri(shadow_map, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTextureParameteri(shadow_map, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

    glObjectLabel(GL_TEXTURE, shadow_map, 11, "Shadow Map");

    glCreateFramebuffers(1, &depth_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, depth_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadow_map, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glm::mat4 light_projection = glm::ortho(-200.0f, 200.0f, -200.0f, 200.0f, -200.0f, 200.0f);
    glm::mat4 light_view;
    glm::mat4 light_space_matrix;

    glm::mat4 light_projection_scale = glm::scale(glm::mat4(1.0f), glm::vec3(2.0f, 2.0f, 1.0f));
    light_projection = light_projection_scale * light_projection;

    const ShaderProgramID shadow_program = glCreateProgram();
    attachShader("resources/shaders/shadow.vert", shadow_program);
    attachShader("resources/shaders/shadow.frag", shadow_program);
    linkProgram(shadow_program);

    while (running) {
        start = SDL_GetPerformanceCounter();

        last = now;
        now = SDL_GetTicks();
        delta_time = (static_cast<float>(now) - static_cast<float>(last)) / 1000.0f;

        enable_break_block = false;
        enable_place_block = false;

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
                    is_using_cinematic_camera = !is_using_cinematic_camera;
                } else if (SDL_SCANCODE_R == event.key.scancode) {
                    is_switching_controls = !is_switching_controls;
                }

                else if (SDL_SCANCODE_1 == event.key.scancode) {
                    current_block = 1;
                } else if (SDL_SCANCODE_2 == event.key.scancode) {
                    current_block = 2;
                } else if (SDL_SCANCODE_3 == event.key.scancode) {
                    current_block = 3;
                } else if (SDL_SCANCODE_4 == event.key.scancode) {
                    current_block = 4;
                } else if (SDL_SCANCODE_5 == event.key.scancode) {
                    current_block = 5;
                } else if (SDL_SCANCODE_6 == event.key.scancode) {
                    current_block = 6;
                }
            }

            if (SDL_EVENT_MOUSE_BUTTON_DOWN == event.type) {
                if (SDL_BUTTON_LEFT == event.button.button) {
                    enable_break_block = true;
                } else if (SDL_BUTTON_RIGHT == event.button.button) {
                    enable_place_block = true;
                }
            }
            if (not is_switching_controls) {
                player_camera.pan(event, SDL_GetWindowRelativeMouseMode(p_window.get()));
            } else {
                cinematic_camera.pan(event, SDL_GetWindowRelativeMouseMode(p_window.get()));
            }
        }

        glm::vec3 velocity = player.getVelocity();
        const bool* kb_state = SDL_GetKeyboardState(nullptr);

        if (not is_switching_controls) {
            glm::vec3 front = player_camera.getViewingDirection();
            glm::vec3 right = player_camera.getRight();
            glm::vec3 horizontal_velocity { 0.0f };

            if (kb_state[SDL_SCANCODE_W]) {
                horizontal_velocity += front;
            } if (kb_state[SDL_SCANCODE_S]) {
                horizontal_velocity -= front;
            } if (kb_state[SDL_SCANCODE_A]) {
                horizontal_velocity -= right;
            } if (kb_state[SDL_SCANCODE_D]) {
                horizontal_velocity += right;
            }

            horizontal_velocity.y = 0.0f;
            if (horizontal_velocity != glm::vec3(0.0f)) {
                horizontal_velocity = glm::normalize(horizontal_velocity);
                horizontal_velocity *= chisel::EngineConstants::HORIZONTAL_VELOCITY;
            }

            velocity.x = horizontal_velocity.x;
            velocity.z = horizontal_velocity.z;
        } else {
            cinematic_camera.move(delta_time);
        }

        player_camera.updateView();
        cinematic_camera.updateView();

        velocity.y -= chisel::EngineConstants::GRAVITATION_ACCELERATION;

        if (kb_state[SDL_SCANCODE_SPACE] and player.getVelocity().y == 0.0f) {
            velocity.y = chisel::EngineConstants::JUMP_VELOCITY;
        }

        player.updateVelocity(velocity);
        player.moveWithVelocity(pool);
        player_camera.setPosition(player.getEyePosition());

        glm::mat4 sun_model(1.0f);
        glm::vec3 player_camera_pos = player_camera.getPosition();
        glm::vec3 sun_displacement(0.0f, sun_radius * std::sinf(global_time), sun_radius * std::cosf(global_time));
        glm::vec3 sun_placement = player_camera_pos + sun_displacement;
        glm::vec3 sun_looking_at_player_dir = glm::normalize(player_camera_pos - sun_placement);

        float cos_angle = glm::dot(sun_looking_at_player_dir, sun_looking_at_player_when_sun_at_east);
        float angle = std::acosf(cos_angle);

        if (sun_displacement.y > sun_origin_position.y) {
            angle = 2.0f * M_PI - angle;
        }

        sun_model = glm::translate(sun_model, sun_placement);
        sun_model = glm::rotate(sun_model, angle, glm::vec3(1.0f, 0.0f, 0.0f));
        sun_model = glm::scale(sun_model, glm::vec3(50.0f));
        global_time += 0.0001f;

        light_view = glm::lookAt(player_camera_pos - sun_looking_at_player_dir * 100.0f, glm::vec3(player_camera_pos.x, 0, player_camera_pos.z), glm::vec3(0.0f, 1.0f, 0.0f));
        light_space_matrix = light_projection * light_view;

        if (not is_using_cinematic_camera) {
            setView(player_camera.getView());
            setProjection(player_camera.getProjection());
        } else {
            setView(cinematic_camera.getView());
            setProjection(cinematic_camera.getProjection());
        }

        if (enable_break_block or enable_place_block) {
            rayCast(pool, ray_cast_result, player_camera.getPosition(), player_camera.getViewingDirection());

            if (ray_cast_result.is_detected_voxel) {
                if (enable_break_block) {
                    breakBlock(pool, ray_cast_result.detected_voxel_position);
                } else {
                    placeBlock(pool, getAdjacentVoxel(ray_cast_result), current_block);
                }
            }
        }

        glm::vec3 player_position = player_camera.getPosition();
        current_player_position = Conversion::toChunk(player_position);

        if (prev_player_position.x != current_player_position.x
            or prev_player_position.z != current_player_position.z) {
            removeChunks(pool, current_player_position);
            loadWorld(pool, current_player_position);
            prev_player_position = current_player_position;
        }

        pool.buildQueuedChunks();
        pool.rebuildQueuedChunks();

        const auto&& frustum_planes = player_camera.getFrustumPlanes();
        const auto& used_chunks = pool.getUsedChunks();

        glEnable(GL_DEPTH_TEST);
        glCullFace(GL_FRONT);
        glViewport(0, 0, SHADOW_MAP_SIZE, SHADOW_MAP_SIZE);
        glBindFramebuffer(GL_FRAMEBUFFER, depth_fbo);
        glClear(GL_DEPTH_BUFFER_BIT);

        activateShaderProgram(shadow_program);
        uniformMat4f(shadow_program, "light_space_matrix", 1, GL_FALSE, light_space_matrix);

        for (const auto &position : used_chunks) {
            // if (not pool.isVisible(position, frustum_planes)) continue;
            uniformMat4f(shadow_program, "model", 1, GL_FALSE, Conversion::toChunkModel(position));
            pool.renderUsedChunk(position);
        }

        glCullFace(GL_BACK);
        glViewport(0, 0, window_width, window_height);
        multisample_framebuffer.bind();
        chisel::clearWindow(0.45490f, 0.70196f, 1.0f, 1.0f);
        glEnable(GL_DEPTH_TEST);

        activateShaderProgram(chunk_shader_program);
        block_textures.bind();
        bindUBOViewProjection();
        glBindTextureUnit(1, shadow_map);
        uniformMat4f(chunk_shader_program, "light_space_matrix", 1, GL_FALSE, light_space_matrix);

        if (wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

        for (const auto &position : used_chunks) {
            // if (not pool.isVisible(position, frustum_planes)) continue;
            uniformMat4f(chunk_shader_program, "model", 1, GL_FALSE, Conversion::toChunkModel(position));
            pool.renderUsedChunk(position);
        }

        chisel::BlockTextures::unbind();

        activateShaderProgram(sky_shader_program);
        bindUBOViewProjection();
        uniformMat4f(sky_shader_program, "model", 1, GL_FALSE, sun_model);
        glBindVertexArray(empty_vao);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, sun_buffer);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        multisample_framebuffer.blitTo(intermediate_framebuffer);

        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glBindVertexArray(empty_vao);
        activateShaderProgram(screen_shader_program);
        uniformBool(screen_shader_program, "is_view_shadow_map", false);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, screen_ssbo);
        glDisable(GL_DEPTH_TEST);
        glBindTextureUnit(0, intermediate_framebuffer.getTextureName());
        glDrawArrays(GL_TRIANGLES, 0, 6);

        uniformBool(screen_shader_program, "is_view_shadow_map", true);
        glViewport(window_width-640, window_height-360, 640, 360);
        glBindTextureUnit(0, shadow_map);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glViewport(0, 0, window_width, window_height);

        activateShaderProgram(crosshair_shader_program);
        glBindVertexArray(empty_vao);
        glBindTextureUnit(0, crosshair_texture);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, ssbo_crosshair_vertices);
        uniformMat4f(crosshair_shader_program, "model", 1, GL_FALSE, crosshair_model);
        uniformMat4f(crosshair_shader_program, "ortho_projection", 1, GL_FALSE, ortho_projection);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);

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
        ImGui::Text("Coordinates: %f, %f, %f", player_position.x, player_position.y, player_position.z);
        ImGui::Text("Cardinal Direction: %s", player_camera.getCardinalDirection().c_str());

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

    intermediate_framebuffer.destroy();
    multisample_framebuffer.destroy();

    return 0;
}
