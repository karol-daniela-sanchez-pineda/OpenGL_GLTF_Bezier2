// ============================================================================
//  OpenGL_GLTF_Bezier2  -  Paso 4
//  Modelo GLTF (esqueleto) sobre un suelo gris GLTF, con:
//    - Camara orbital (mouse) + traslacion por teclado (WASD / QE)
//    - Rotacion del objeto por teclado (flechas) y por ImGui
//    - Iluminacion Phong ajustable desde ImGui
//    - Dinosaurio GLTF volando sobre un oval de curvas de Bezier alrededor del esqueleto
//    - Panel de control Dear ImGui
// ============================================================================---------------------------------------------------2
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/quaternion.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <cstdlib>
#include <cstddef>
#include <algorithm>
#include <limits>
#include <filesystem>
#include <fstream>
#include <unordered_map>

namespace fs = std::filesystem;
//--------------------------------------------------------------------------------------------------------------------------3
static const unsigned int SCR_WIDTH = 1280;
static const unsigned int SCR_HEIGHT = 720;

// ----------------------------------------------------------------------------
//  Rutas RELATIVAS (funcionan en cualquier computador / GitHub)
//  Estructura esperada:   <carpeta del proyecto>\Assets\Models\Skeleton\scene.gltf
//                         <carpeta del proyecto>\Assets\Models\Dino\scene.gltf
//                         <carpeta del proyecto>\Assets\Models\Floor\scene.gltf
// ----------------------------------------------------------------------------
static fs::path findAssetsRoot() {
    std::error_code ec;
    fs::path p = fs::current_path(ec);
    for (int i = 0; i < 6; ++i) {
        if (fs::exists(p / "Assets", ec)) return p / "Assets";
        if (!p.has_parent_path() || p == p.parent_path()) break;
        p = p.parent_path();
    }
    return fs::path("Assets");
}

// Carpeta del esqueleto (ruta de tu computador). Si no existe, se usa Assets\Models\Skeleton.
static const fs::path SKELETON_ABS_DIR = R"(C:\Users\olsos\OneDrive\esqueleto)";
// Carpeta del dinosaurio (ruta de tu computador). Si no existe, se usa Assets\Models\Dino.
static const fs::path DINO_ABS_DIR = R"(C:\Users\olsos\OneDrive\dino)";

// Suelo gris en formato GLTF (caja de 40 x 40, cara superior en y = 0), incrustado en el codigo.
// Si no existe Assets\Models\Floor\scene.gltf, se escribe en la carpeta temporal y se carga desde ahi.
static const char* kFloorGltf = R"GLTF({"asset":{"version":"2.0","generator":"suelo-gris"},"scene":0,"scenes":[{"nodes":[0]}],"nodes":[{"mesh":0,"name":"Suelo"}],"meshes":[{"name":"Suelo","primitives":[{"attributes":{"POSITION":0,"NORMAL":1},"indices":2,"material":0}]}],"materials":[{"name":"Gris","pbrMetallicRoughness":{"baseColorFactor":[0.5,0.5,0.5,1.0],"metallicFactor":0.0,"roughnessFactor":1.0},"doubleSided":true}],"buffers":[{"byteLength":648,"uri":"data:application/octet-stream;base64,AACgwQAAAAAAAKBBAACgQQAAAAAAAKBBAACgQQAAAAAAAKDBAACgwQAAAAAAAKDBAACgwc3MTL4AAKDBAACgQc3MTL4AAKDBAACgQc3MTL4AAKBBAACgwc3MTL4AAKBBAACgwc3MTL4AAKBBAACgQc3MTL4AAKBBAACgQQAAAAAAAKBBAACgwQAAAAAAAKBBAACgQc3MTL4AAKDBAACgwc3MTL4AAKDBAACgwQAAAAAAAKDBAACgQQAAAAAAAKDBAACgQc3MTL4AAKBBAACgQc3MTL4AAKDBAACgQQAAAAAAAKDBAACgQQAAAAAAAKBBAACgwc3MTL4AAKDBAACgwc3MTL4AAKBBAACgwQAAAAAAAKBBAACgwQAAAAAAAKDBAAAAAAAAgD8AAAAAAAAAAAAAgD8AAAAAAAAAAAAAgD8AAAAAAAAAAAAAgD8AAAAAAAAAAAAAgL8AAAAAAAAAAAAAgL8AAAAAAAAAAAAAgL8AAAAAAAAAAAAAgL8AAAAAAAAAAAAAAAAAAIA/AAAAAAAAAAAAAIA/AAAAAAAAAAAAAIA/AAAAAAAAAAAAAIA/AAAAAAAAAAAAAIC/AAAAAAAAAAAAAIC/AAAAAAAAAAAAAIC/AAAAAAAAAAAAAIC/AACAPwAAAAAAAAAAAACAPwAAAAAAAAAAAACAPwAAAAAAAAAAAACAPwAAAAAAAAAAAACAvwAAAAAAAAAAAACAvwAAAAAAAAAAAACAvwAAAAAAAAAAAACAvwAAAAAAAAAAAAABAAIAAAACAAMABAAFAAYABAAGAAcACAAJAAoACAAKAAsADAANAA4ADAAOAA8AEAARABIAEAASABMAFAAVABYAFAAWABcA"}],"bufferViews":[{"buffer":0,"byteOffset":0,"byteLength":288,"target":34962},{"buffer":0,"byteOffset":288,"byteLength":288,"target":34962},{"buffer":0,"byteOffset":576,"byteLength":72,"target":34963}],"accessors":[{"bufferView":0,"componentType":5126,"count":24,"type":"VEC3","min":[-20.0,-0.2,-20.0],"max":[20.0,0.0,20.0]},{"bufferView":1,"componentType":5126,"count":24,"type":"VEC3"},{"bufferView":2,"componentType":5123,"count":36,"type":"SCALAR"}]})GLTF";

// ----------------------------------------------------------------------------------------------------------------------------------------4---------------------
//  Estado global de camara (orbital + traslacion del punto objetivo)
// ----------------------------------------------------------------------------
static float gYaw = -90.0f;
static float gPitch = 15.0f;
static float gDist = 7.0f;
static glm::vec3 gTarget(0.0f, 1.0f, 0.0f);
static bool   gFirstMouse = true;
static double gLastX = SCR_WIDTH / 2.0;
static double gLastY = SCR_HEIGHT / 2.0;

static void framebuffer_size_callback(GLFWwindow* /*window*/, int width, int height) {
    glViewport(0, 0, std::max(1, width), std::max(1, height));
}

static void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    if (ImGui::GetIO().WantCaptureMouse ||
        glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) != GLFW_PRESS) {
        gFirstMouse = true;
        return;
    }
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);
    if (gFirstMouse) {
        gLastX = xpos;
        gLastY = ypos;
        gFirstMouse = false;
    }
    float xoffset = xpos - static_cast<float>(gLastX);
    float yoffset = static_cast<float>(gLastY) - ypos;
    gLastX = xpos;
    gLastY = ypos;

    const float sensitivity = 0.25f;
    gYaw += xoffset * sensitivity;
    gPitch = std::clamp(gPitch + yoffset * sensitivity, -60.0f, 80.0f);
}

static void scroll_callback(GLFWwindow* /*window*/, double /*xoffset*/, double yoffset) {
    if (ImGui::GetIO().WantCaptureMouse) return;
    gDist = std::clamp(gDist - static_cast<float>(yoffset) * 0.8f, 1.5f, 60.0f);
}

static glm::mat4 aiToGlm(const aiMatrix4x4& m) {
    return glm::mat4(
        m.a1, m.b1, m.c1, m.d1,
        m.a2, m.b2, m.c2, m.d2,
        m.a3, m.b3, m.c3, m.d3,
        m.a4, m.b4, m.c4, m.d4
    );
}

// Busca scene.gltf / scene.glb (o cualquier .gltf/.glb) dentro de una carpeta
static fs::path resolveModelFile(const fs::path& baseDir) {
    std::error_code ec;
    if (!fs::exists(baseDir, ec)) return baseDir / "scene.gltf";

    fs::path directGltf = baseDir / "scene.gltf";
    if (fs::exists(directGltf, ec)) return directGltf;

    fs::path directGlb = baseDir / "scene.glb";
    if (fs::exists(directGlb, ec)) return directGlb;

    for (auto it = fs::recursive_directory_iterator(baseDir, ec);
        it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (ec || !it->is_regular_file(ec)) continue;
        std::string lower = it->path().filename().string();
        std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
        if (lower == "scene.gltf" || lower == "scene.glb") {
            return it->path();
        }
    }

    for (auto it = fs::recursive_directory_iterator(baseDir, ec);
        it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (ec || !it->is_regular_file(ec)) continue;
        std::string ext = it->path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        if (ext == ".gltf" || ext == ".glb") {
            return it->path();
        }
    }

    return directGltf;
}

// Esqueleto: primero la ruta de OneDrive, si no existe Assets\Models\Skeleton
static fs::path resolveSkeletonFile(const fs::path& assetsRoot) {
    std::error_code ec;
    if (fs::exists(SKELETON_ABS_DIR, ec)) return resolveModelFile(SKELETON_ABS_DIR);
    return resolveModelFile(assetsRoot / "Models" / "Skeleton");
}

// Dinosaurio: primero la ruta de OneDrive, si no existe Assets\Models\Dino
static fs::path resolveDinoFile(const fs::path& assetsRoot) {
    std::error_code ec;
    if (fs::exists(DINO_ABS_DIR, ec)) return resolveModelFile(DINO_ABS_DIR);
    return resolveModelFile(assetsRoot / "Models" / "Dino");
}

// Suelo: Assets\Models\Floor\scene.gltf si existe; si no, se escribe el suelo incrustado en la carpeta temporal
static fs::path resolveFloorFile(const fs::path& assetsRoot) {
    std::error_code ec;
    fs::path userFloor = assetsRoot / "Models" / "Floor" / "scene.gltf";
    if (fs::exists(userFloor, ec)) return userFloor;

    fs::path tmp = fs::temp_directory_path(ec) / "suelo_gris_scene.gltf";
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    out << kFloorGltf;
    out.close();
    return tmp;
}

// ------------------------------------------------------------------------------------------------------------------------------------------5
//  Oval cerrado hecho con 4 curvas de Bezier cubicas (centrado en el origen, plano XZ)
// ----------------------------------------------------------------------------
static glm::vec3 bezierPoint(const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, float u) {
    float v = 1.0f - u;
    return v * v * v * p0 + 3.0f * v * v * u * p1 + 3.0f * v * u * u * p2 + u * u * u * p3;
}
static glm::vec3 bezierDeriv(const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, float u) {
    float v = 1.0f - u;
    return 3.0f * v * v * (p1 - p0) + 6.0f * v * u * (p2 - p1) + 3.0f * u * u * (p3 - p2);
}

class BezierOval {
public:
    float totalLength = 1.0f;

    // rx = semieje lateral (X), rz = semieje adelante-atras (Z)
    void build(float rx, float rz) {
        const float k = 0.5522847498f;   // constante para aproximar un cuarto de elipse con una Bezier cubica
        glm::vec3 A(rx, 0, 0), B(0, 0, rz), C(-rx, 0, 0), D(0, 0, -rz);
        ctrl_ = {
            A, A + glm::vec3(0, 0, k * rz),  B + glm::vec3(k * rx, 0, 0),  B,
            B, B + glm::vec3(-k * rx, 0, 0), C + glm::vec3(0, 0, k * rz),  C,
            C, C + glm::vec3(0, 0, -k * rz), D + glm::vec3(-k * rx, 0, 0), D,
            D, D + glm::vec3(k * rx, 0, 0),  A + glm::vec3(0, 0, -k * rz), A
        };
        // Tabla de longitud de arco (para velocidad constante)
        const int N = 400;
        cum_.assign(N + 1, 0.0f);
        glm::vec3 prev = point(0.0f);
        for (int i = 1; i <= N; ++i) {
            glm::vec3 p = point(static_cast<float>(i) / N);
            cum_[i] = cum_[i - 1] + glm::length(p - prev);
            prev = p;
        }
        totalLength = std::max(cum_[N], 1e-4f);
    }

    // t en [0,1): recorre las 4 curvas
    glm::vec3 point(float t) const {
        int seg; float u; split(t, seg, u);
        const glm::vec3* c = &ctrl_[seg * 4];
        return bezierPoint(c[0], c[1], c[2], c[3], u);
    }
    glm::vec3 tangent(float t) const {
        int seg; float u; split(t, seg, u);
        const glm::vec3* c = &ctrl_[seg * 4];
        glm::vec3 d = bezierDeriv(c[0], c[1], c[2], c[3], u);
        return (glm::length(d) > 1e-6f) ? glm::normalize(d) : glm::vec3(0, 0, 1);
    }
    // distancia recorrida -> parametro t (velocidad constante)
    float tFromDist(float s) const {
        s = std::fmod(s, totalLength);
        if (s < 0.0f) s += totalLength;
        auto it = std::upper_bound(cum_.begin(), cum_.end(), s);
        size_t i = std::clamp<size_t>(static_cast<size_t>(it - cum_.begin()), 1, cum_.size() - 1);
        float seg = cum_[i] - cum_[i - 1];
        float f = (seg > 1e-6f) ? (s - cum_[i - 1]) / seg : 0.0f;
        return (static_cast<float>(i - 1) + f) / static_cast<float>(cum_.size() - 1);
    }
    // puntos para dibujar la curva
    std::vector<glm::vec3> sample(int n) const {
        std::vector<glm::vec3> out;
        for (int i = 0; i < n; ++i) out.push_back(point(static_cast<float>(i) / n));
        return out;
    }

private:
    std::vector<glm::vec3> ctrl_;
    std::vector<float> cum_;
    static void split(float t, int& seg, float& u) {
        t = t - std::floor(t);
        float x = t * 4.0f;
        seg = std::min(3, static_cast<int>(x));
        u = x - seg;
    }
};
//----------------------------------------------------------------------------------------------------------------------------------------6
// Shader simple para dibujar la curva como linea
static const char* kLineVert = R"GLSL(
#version 330 core
layout (location = 0) in vec3 aPos;
uniform mat4 uVP;
void main() { gl_Position = uVP * vec4(aPos, 1.0); }
)GLSL";
static const char* kLineFrag = R"GLSL(
#version 330 core
uniform vec3 uColor;
out vec4 FragColor;
void main() { FragColor = vec4(uColor, 1.0); }
)GLSL";

// ----------------------------------------------------------------------------
//  Shaders: iluminacion Phong (ambiente + difusa + especular)
// ----------------------------------------------------------------------------
static const char* kMeshVertShader = R"GLSL(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in ivec4 aBoneIds;
layout (location = 4) in vec4 aWeights;

const int MAX_BONES = 128;
uniform mat4 uBones[MAX_BONES];
uniform int  uUseSkinning;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProj;

out vec3 vWorldPos;
out vec3 vNormal;
out vec2 vTexCoord;

void main() {
    vec4 localPos = vec4(aPos, 1.0);
    vec3 localNorm = aNormal;

    if (uUseSkinning == 1) {
        mat4 skinMat = mat4(0.0);
        float totalW = 0.0;
        for (int i = 0; i < 4; ++i) {
            int id = aBoneIds[i];
            float w = aWeights[i];
            if (id >= 0 && id < MAX_BONES && w > 0.0) {
                skinMat += uBones[id] * w;
                totalW += w;
            }
        }
        if (totalW > 0.0001) {
            localPos = skinMat * localPos;
            localNorm = mat3(skinMat) * localNorm;
        }
    }

    vec4 worldPos = uModel * localPos;
    vWorldPos = worldPos.xyz;
    vNormal = normalize(mat3(transpose(inverse(uModel))) * localNorm);
    vTexCoord = aTexCoord;
    gl_Position = uProj * uView * worldPos;
}
)GLSL";

static const char* kMeshFragShader = R"GLSL(
#version 330 core
in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vTexCoord;

uniform sampler2D uDiffuseMap;
uniform int   uHasTexture;
uniform vec3  uBaseColor;

uniform vec3  uLightPos;
uniform vec3  uLightColor;
uniform vec3  uViewPos;
uniform float uAmbientStrength;
uniform float uDiffuseStrength;
uniform float uSpecularStrength;
uniform float uShininess;

out vec4 FragColor;

void main() {
    vec3 albedo = uBaseColor;
    if (uHasTexture == 1) {
        vec3 texCol = texture(uDiffuseMap, vTexCoord).rgb;
        albedo = texCol * (length(uBaseColor) > 0.05 ? uBaseColor : vec3(1.0));
    }

    vec3 N = normalize(vNormal);
    if (length(N) < 0.001) N = vec3(0.0, 1.0, 0.0);
    if (!gl_FrontFacing) N = -N;               // caras traseras (sin culling)

    vec3 L = normalize(uLightPos - vWorldPos);
    vec3 V = normalize(uViewPos - vWorldPos);
    vec3 R = reflect(-L, N);

    vec3 ambient  = uAmbientStrength * uLightColor;
    vec3 diffuse  = uDiffuseStrength * max(dot(N, L), 0.0) * uLightColor;
    float specAmt = pow(max(dot(V, R), 0.0), uShininess);
    vec3 specular = uSpecularStrength * specAmt * uLightColor;

    vec3 color = (ambient + diffuse) * albedo + specular;
    FragColor = vec4(color, 1.0);
}
)GLSL";
//------------------------------------------------------------------------------------------------------------------------------------7
class ShaderProgram {
public:
    unsigned int id = 0;

    ShaderProgram(const char* vsSrc, const char* fsSrc) {
        unsigned int vs = compileStage(GL_VERTEX_SHADER, vsSrc);
        unsigned int fs = compileStage(GL_FRAGMENT_SHADER, fsSrc);
        id = glCreateProgram();
        glAttachShader(id, vs);
        glAttachShader(id, fs);
        glLinkProgram(id);

        int ok = 0;
        glGetProgramiv(id, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[1024];
            glGetProgramInfoLog(id, 1024, nullptr, log);
            std::cerr << "[Shader Link Error] " << log << "\n";
        }
        glDeleteShader(vs);
        glDeleteShader(fs);
    }

    ~ShaderProgram() {
        if (id != 0) glDeleteProgram(id);
    }

    void use() const { glUseProgram(id); }
    void setMat4(const char* name, const glm::mat4& m) const {
        glUniformMatrix4fv(glGetUniformLocation(id, name), 1, GL_FALSE, glm::value_ptr(m));
    }
    void setVec3(const char* name, const glm::vec3& v) const {
        glUniform3fv(glGetUniformLocation(id, name), 1, glm::value_ptr(v));
    }
    void setInt(const char* name, int v) const {
        glUniform1i(glGetUniformLocation(id, name), v);
    }
    void setFloat(const char* name, float v) const {
        glUniform1f(glGetUniformLocation(id, name), v);
    }

private:
    static unsigned int compileStage(GLenum type, const char* src) {
        unsigned int s = glCreateShader(type);
        glShaderSource(s, 1, &src, nullptr);
        glCompileShader(s);
        int ok = 0;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[1024];
            glGetShaderInfoLog(s, 1024, nullptr, log);
            std::cerr << "[Shader Compile Error] " << log << "\n";
        }
        return s;
    }
};

// ----------------------------------------------------------------------------
//  Modelo GLTF (con o sin esqueleto/animacion) cargado con Assimp
// ----------------------------------------------------------------------------
struct Vertex {
    glm::vec3 position{ 0.0f, 0.0f, 0.0f };
    glm::vec3 normal{ 0.0f, 1.0f, 0.0f };
    glm::vec2 texCoord{ 0.0f, 0.0f };
    glm::ivec4 boneIds{ -1, -1, -1, -1 };
    glm::vec4 weights{ 0.0f, 0.0f, 0.0f, 0.0f };
};

struct MeshPart {
    unsigned int vao = 0, vbo = 0, ebo = 0;
    unsigned int indexCount = 0;
    unsigned int diffuseTex = 0;
    bool hasTexture = false;
    glm::vec3 baseColor{ 0.85f, 0.85f, 0.88f };
    glm::mat4 nodeLocalMat{ 1.0f };
    std::vector<Vertex> cpuVerts;   // copia en CPU (para medir la malla deformada por los huesos)
};

class SkinnedModel {
public:
    std::vector<MeshPart> meshes;
    std::vector<glm::mat4> boneMatrices;
    bool hasAnimations = false;
    bool loadedOk = false;
    glm::mat4 autoNormMatrix{ 1.0f };    // normalizacion usando la malla cruda (modo skinning)
    glm::mat4 autoNormStatic{ 1.0f };    // normalizacion usando la pose con transformaciones de nodos (modo estatico)
    glm::mat4 uprightFix{ 1.0f };
    bool useSkinning = true;             // false = dibuja la pose estatica sin huesos

    // targetHeight > 0 : escala el modelo a esa altura, lo centra en XZ y apoya su base en y = 0
    // targetHeight <= 0: usa el modelo tal cual viene (por ejemplo el suelo)
    explicit SkinnedModel(
        const fs::path& path,
        float targetHeight = 2.0f,
        bool flipUV = true,
        float pitchFixDeg = 0.0f
    ) {
        boneMatrices.assign(128, glm::mat4(1.0f));
        flipUV_ = flipUV;
        if (std::abs(pitchFixDeg) > 1e-4f) {
            uprightFix = glm::rotate(glm::mat4(1.0f), glm::radians(pitchFixDeg), glm::vec3(1.0f, 0.0f, 0.0f));
        }
        loadModel(path, targetHeight);
    }

    ~SkinnedModel() {
        for (auto& m : meshes) {
            if (m.ebo) glDeleteBuffers(1, &m.ebo);
            if (m.vbo) glDeleteBuffers(1, &m.vbo);
            if (m.vao) glDeleteVertexArrays(1, &m.vao);
        }
        for (auto& kv : texCache_) {
            if (kv.second != 0) glDeleteTextures(1, &kv.second);
        }
    }

    void updateAnimation(float timeSec) {
        if (!loadedOk || !scene_ || !hasAnimations || scene_->mNumAnimations == 0) return;
        const aiAnimation* anim = scene_->mAnimations[0];
        float ticksPerSecond = (anim->mTicksPerSecond != 0.0) ? static_cast<float>(anim->mTicksPerSecond) : 25.0f;
        float duration = static_cast<float>(anim->mDuration);
        float timeInTicks = timeSec * ticksPerSecond;
        float animTime = (duration > 0.0f) ? std::fmod(timeInTicks, duration) : 0.0f;

        std::fill(boneMatrices.begin(), boneMatrices.end(), glm::mat4(1.0f));
        glm::mat4 globalInv = glm::inverse(aiToGlm(scene_->mRootNode->mTransformation));
        readNodeHierarchy(anim, scene_->mRootNode, animTime, glm::mat4(1.0f), globalInv);
    }

    void draw(const ShaderProgram& shader, const glm::mat4& modelMat) const {
        if (!loadedOk || meshes.empty()) return;

        shader.use();
        const bool skin = hasAnimations && useSkinning;
        shader.setInt("uUseSkinning", skin ? 1 : 0);
        if (skin) {
            glUniformMatrix4fv(
                glGetUniformLocation(shader.id, "uBones"),
                static_cast<GLsizei>(boneMatrices.size()),
                GL_FALSE,
                glm::value_ptr(boneMatrices[0])
            );
        }

        for (const auto& part : meshes) {
            glm::mat4 finalModel = skin
                ? (modelMat * uprightFix * autoNormMatrix)
                : (modelMat * uprightFix * autoNormStatic * part.nodeLocalMat);

            shader.setMat4("uModel", finalModel);
            shader.setInt("uHasTexture", part.hasTexture ? 1 : 0);
            shader.setVec3("uBaseColor", part.baseColor);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, (part.hasTexture && part.diffuseTex != 0) ? part.diffuseTex : 0);
            shader.setInt("uDiffuseMap", 0);

            glBindVertexArray(part.vao);
            glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(part.indexCount), GL_UNSIGNED_INT, nullptr);
        }
        glBindVertexArray(0);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

private:
    Assimp::Importer importer_;
    const aiScene* scene_ = nullptr;
    fs::path modelDir_;
    bool flipUV_ = true;
    std::vector<std::pair<std::string, glm::mat4>> boneOffsets_;
    std::unordered_map<std::string, unsigned int> texCache_;
    glm::vec3 minB_{ std::numeric_limits<float>::max() };
    glm::vec3 maxB_{ std::numeric_limits<float>::lowest() };
    glm::vec3 nMinB_{ std::numeric_limits<float>::max() };      // bbox con transformaciones de nodo
    glm::vec3 nMaxB_{ std::numeric_limits<float>::lowest() };

    // Matriz que escala a targetHeight, centra en XZ y apoya la base en y = 0 (con uprightFix aplicado)
    glm::mat4 computeNorm(const glm::vec3& bmin, const glm::vec3& bmax, float targetHeight, const char* label) const {
        glm::vec3 rotMin(std::numeric_limits<float>::max());
        glm::vec3 rotMax(std::numeric_limits<float>::lowest());
        glm::vec3 corners[8] = {
            { bmin.x, bmin.y, bmin.z },{ bmax.x, bmin.y, bmin.z },
            { bmin.x, bmax.y, bmin.z },{ bmax.x, bmax.y, bmin.z },
            { bmin.x, bmin.y, bmax.z },{ bmax.x, bmin.y, bmax.z },
            { bmin.x, bmax.y, bmax.z },{ bmax.x, bmax.y, bmax.z }
        };
        for (const auto& c : corners) {
            glm::vec3 rc = glm::vec3(uprightFix * glm::vec4(c, 1.0f));
            rotMin = glm::min(rotMin, rc);
            rotMax = glm::max(rotMax, rc);
        }

        float height = rotMax.y - rotMin.y;
        float maxDim = std::max({ rotMax.x - rotMin.x, height, rotMax.z - rotMin.z });
        float denom = (height > 1e-4f) ? height : maxDim;
        float scale = (denom > 1e-4f) ? (targetHeight / denom) : 1.0f;

        std::cout << "[Debug] " << label << " bbox min(" << rotMin.x << ", " << rotMin.y << ", " << rotMin.z
            << ") max(" << rotMax.x << ", " << rotMax.y << ", " << rotMax.z << ") escala=" << scale << "\n";

        glm::vec3 footCenter((rotMin.x + rotMax.x) * 0.5f, rotMin.y, (rotMin.z + rotMax.z) * 0.5f);
        return glm::scale(glm::mat4(1.0f), glm::vec3(scale))
            * glm::translate(glm::mat4(1.0f), -footCenter);
    }

    void loadModel(const fs::path& path, float targetHeight) {
        modelDir_ = path.parent_path();
        unsigned int flags = aiProcess_Triangulate | aiProcess_LimitBoneWeights;
        scene_ = importer_.ReadFile(path.string(), flags);
        if (!scene_ || (scene_->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene_->mRootNode) {
            std::cerr << "[Assimp Error] No se pudo cargar: " << path.string()
                << " -> " << importer_.GetErrorString() << "\n";
            scene_ = nullptr;
            return;
        }
        loadedOk = true;
        hasAnimations = (scene_->mNumAnimations > 0);
        std::cout << "[OK] Cargado: " << path.string()
            << " | Meshes: " << scene_->mNumMeshes
            << " | Anims: " << scene_->mNumAnimations << "\n";

        if (hasAnimations) {
            const aiAnimation* a0 = scene_->mAnimations[0];
            std::cout << "[Debug] Animacion 0: \"" << a0->mName.C_Str() << "\" duracion=" << a0->mDuration
                << " ticks/seg=" << a0->mTicksPerSecond << " canales=" << a0->mNumChannels << "\n";
        }

        collectMeshesFromNode(scene_->mRootNode, glm::mat4(1.0f));

        if (targetHeight <= 0.0f) return;   // modelo tal cual (suelo)

        autoNormMatrix = computeNorm(minB_, maxB_, targetHeight, "malla cruda (respaldo)");
        if (hasAnimations) {
            // Modo con huesos: se mide la malla ya deformada por la pose del instante 0,
            // porque su tamano y posicion pueden diferir de la malla cruda.
            updateAnimation(0.0f);
            glm::vec3 sMin(std::numeric_limits<float>::max());
            glm::vec3 sMax(std::numeric_limits<float>::lowest());
            for (const auto& part : meshes) {
                for (const auto& v : part.cpuVerts) {
                    glm::mat4 skinMat(0.0f);
                    float totalW = 0.0f;
                    for (int k = 0; k < 4; ++k) {
                        int id = v.boneIds[k];
                        float wgt = v.weights[k];
                        if (id >= 0 && id < 128 && wgt > 0.0f) {
                            skinMat += boneMatrices[id] * wgt;
                            totalW += wgt;
                        }
                    }
                    glm::vec3 p = v.position;
                    if (totalW > 0.0001f) p = glm::vec3(skinMat * glm::vec4(p, 1.0f));
                    if (std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z)) {
                        sMin = glm::min(sMin, p);
                        sMax = glm::max(sMax, p);
                    }
                }
            }
            glm::vec3 size = sMax - sMin;
            bool okBox = (sMax.x >= sMin.x) && (sMax.y >= sMin.y) && (sMax.z >= sMin.z)
                && std::max({ size.x, size.y, size.z }) > 1e-6f;
            if (okBox) {
                autoNormMatrix = computeNorm(sMin, sMax, targetHeight, "malla con huesos (t=0)");
            }
            else {
                std::cerr << "[Aviso] La malla con huesos no tiene medidas validas; se usa la pose estatica.\n";
                useSkinning = false;
            }
        }
        autoNormStatic = computeNorm(nMinB_, nMaxB_, targetHeight, "pose estatica");
        std::cout << "[Debug] Huesos: " << boneOffsets_.size() << "\n";
    }

    void collectMeshesFromNode(const aiNode* node, const glm::mat4& parentTransform) {
        glm::mat4 globalTransform = parentTransform * aiToGlm(node->mTransformation);
        for (unsigned int i = 0; i < node->mNumMeshes; ++i) {
            const aiMesh* aMesh = scene_->mMeshes[node->mMeshes[i]];
            MeshPart part = processMesh(aMesh);
            part.nodeLocalMat = globalTransform;
            meshes.push_back(part);

            // bbox de la pose estatica (vertices transformados por el nodo)
            for (unsigned int v = 0; v < aMesh->mNumVertices; ++v) {
                glm::vec3 p(aMesh->mVertices[v].x, aMesh->mVertices[v].y, aMesh->mVertices[v].z);
                glm::vec3 q = glm::vec3(globalTransform * glm::vec4(p, 1.0f));
                nMinB_ = glm::min(nMinB_, q);
                nMaxB_ = glm::max(nMaxB_, q);
            }
        }
        for (unsigned int i = 0; i < node->mNumChildren; ++i) {
            collectMeshesFromNode(node->mChildren[i], globalTransform);
        }
    }

    int findOrAddBone(const std::string& name, const glm::mat4& offset) {
        for (size_t i = 0; i < boneOffsets_.size(); ++i) {
            if (boneOffsets_[i].first == name) return static_cast<int>(i);
        }
        if (boneOffsets_.size() >= 128) return -1;
        int idx = static_cast<int>(boneOffsets_.size());
        boneOffsets_.push_back({ name, offset });
        return idx;
    }

    static void addBoneWeight(Vertex& v, int boneId, float weight) {
        for (int i = 0; i < 4; ++i) {
            if (v.weights[i] == 0.0f) {
                v.boneIds[i] = boneId;
                v.weights[i] = weight;
                return;
            }
        }
    }

    MeshPart processMesh(const aiMesh* mesh) {
        std::vector<Vertex> vertices(mesh->mNumVertices);
        for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
            glm::vec3 p(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);
            vertices[i].position = p;
            minB_ = glm::min(minB_, p);
            maxB_ = glm::max(maxB_, p);

            if (mesh->HasNormals()) {
                vertices[i].normal = glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z);
            }
            if (mesh->mTextureCoords[0]) {
                vertices[i].texCoord = glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y);
            }
        }

        for (unsigned int b = 0; b < mesh->mNumBones; ++b) {
            const aiBone* bone = mesh->mBones[b];
            int boneIdx = findOrAddBone(bone->mName.C_Str(), aiToGlm(bone->mOffsetMatrix));
            if (boneIdx < 0) continue;
            for (unsigned int w = 0; w < bone->mNumWeights; ++w) {
                addBoneWeight(vertices[bone->mWeights[w].mVertexId], boneIdx, bone->mWeights[w].mWeight);
            }
        }

        std::vector<unsigned int> indices;
        indices.reserve(mesh->mNumFaces * 3);
        for (unsigned int f = 0; f < mesh->mNumFaces; ++f) {
            const aiFace& face = mesh->mFaces[f];
            for (unsigned int j = 0; j < face.mNumIndices; ++j) {
                indices.push_back(face.mIndices[j]);
            }
        }

        MeshPart part;
        part.indexCount = static_cast<unsigned int>(indices.size());

        if (mesh->mMaterialIndex < scene_->mNumMaterials) {
            const aiMaterial* mat = scene_->mMaterials[mesh->mMaterialIndex];
            aiColor4D baseCol(1.0f, 1.0f, 1.0f, 1.0f);
            if (AI_SUCCESS == mat->Get(AI_MATKEY_BASE_COLOR, baseCol) ||
                AI_SUCCESS == mat->Get(AI_MATKEY_COLOR_DIFFUSE, baseCol)) {
                part.baseColor = glm::vec3(baseCol.r, baseCol.g, baseCol.b);
            }

            aiString texPath;
            if (mat->GetTexture(aiTextureType_BASE_COLOR, 0, &texPath) == AI_SUCCESS ||
                mat->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS) {
                part.diffuseTex = getOrLoadTexture(texPath.C_Str());
                part.hasTexture = (part.diffuseTex != 0);
            }
        }

        glGenVertexArrays(1, &part.vao);
        glGenBuffers(1, &part.vbo);
        glGenBuffers(1, &part.ebo);

        glBindVertexArray(part.vao);
        glBindBuffer(GL_ARRAY_BUFFER, part.vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, part.ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, position)));

        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, normal)));

        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, texCoord)));

        glEnableVertexAttribArray(3);
        glVertexAttribIPointer(3, 4, GL_INT, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, boneIds)));

        glEnableVertexAttribArray(4);
        glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, weights)));

        glBindVertexArray(0);
        part.cpuVerts = vertices;
        return part;
    }

    unsigned int getOrLoadTexture(const std::string& rawPath) {
        auto it = texCache_.find(rawPath);
        if (it != texCache_.end()) return it->second;

        stbi_set_flip_vertically_on_load(flipUV_ ? 1 : 0);

        int w = 0, h = 0, ch = 0;
        unsigned char* data = nullptr;

        if (!rawPath.empty() && rawPath[0] == '*') {
            int embIdx = std::atoi(rawPath.c_str() + 1);
            if (scene_ && embIdx >= 0 && embIdx < static_cast<int>(scene_->mNumTextures)) {
                const aiTexture* emb = scene_->mTextures[embIdx];
                if (emb->mHeight == 0) {
                    data = stbi_load_from_memory(
                        reinterpret_cast<const unsigned char*>(emb->pcData),
                        static_cast<int>(emb->mWidth), &w, &h, &ch, 0
                    );
                }
            }
        }
        else {
            fs::path rel(rawPath);
            std::vector<fs::path> candidates;
            if (rel.is_absolute()) {
                candidates.push_back(rel);
            }
            else {
                candidates.push_back(modelDir_ / rel);
                candidates.push_back(modelDir_ / "textures" / rel.filename());
                candidates.push_back(rel);
            }
            for (const auto& c : candidates) {
                std::error_code ec;
                if (fs::exists(c, ec)) {
                    data = stbi_load(c.string().c_str(), &w, &h, &ch, 0);
                    if (data) break;
                }
            }
        }

        if (!data) {
            std::cerr << "[Aviso] No se pudo cargar la textura del modelo: " << rawPath << "\n";
            texCache_[rawPath] = 0;
            return 0;
        }

        GLenum fmt = GL_RGB;
        if (ch == 1) fmt = GL_RED;
        else if (ch == 4) fmt = GL_RGBA;

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        unsigned int tex = 0;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);

        stbi_image_free(data);
        texCache_[rawPath] = tex;
        return tex;
    }

    static const aiNodeAnim* findChannel(const aiAnimation* anim, const std::string& nodeName) {
        for (unsigned int i = 0; i < anim->mNumChannels; ++i) {
            if (nodeName == anim->mChannels[i]->mNodeName.C_Str()) {
                return anim->mChannels[i];
            }
        }
        return nullptr;
    }

    static glm::vec3 interpVec3(const aiVectorKey* keys, unsigned int count, float t) {
        if (count == 0) return glm::vec3(0.0f);
        if (count == 1 || t <= static_cast<float>(keys[0].mTime)) {
            return glm::vec3(keys[0].mValue.x, keys[0].mValue.y, keys[0].mValue.z);
        }
        for (unsigned int i = 0; i + 1 < count; ++i) {
            float t0 = static_cast<float>(keys[i].mTime);
            float t1 = static_cast<float>(keys[i + 1].mTime);
            if (t <= t1) {
                float factor = (t1 > t0) ? ((t - t0) / (t1 - t0)) : 0.0f;
                glm::vec3 a(keys[i].mValue.x, keys[i].mValue.y, keys[i].mValue.z);
                glm::vec3 b(keys[i + 1].mValue.x, keys[i + 1].mValue.y, keys[i + 1].mValue.z);
                return glm::mix(a, b, factor);
            }
        }
        return glm::vec3(keys[count - 1].mValue.x, keys[count - 1].mValue.y, keys[count - 1].mValue.z);
    }

    static glm::quat interpQuat(const aiQuatKey* keys, unsigned int count, float t) {
        if (count == 0) return glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        if (count == 1 || t <= static_cast<float>(keys[0].mTime)) {
            return glm::quat(keys[0].mValue.w, keys[0].mValue.x, keys[0].mValue.y, keys[0].mValue.z);
        }
        for (unsigned int i = 0; i + 1 < count; ++i) {
            float t0 = static_cast<float>(keys[i].mTime);
            float t1 = static_cast<float>(keys[i + 1].mTime);
            if (t <= t1) {
                float factor = (t1 > t0) ? ((t - t0) / (t1 - t0)) : 0.0f;
                glm::quat a(keys[i].mValue.w, keys[i].mValue.x, keys[i].mValue.y, keys[i].mValue.z);
                glm::quat b(keys[i + 1].mValue.w, keys[i + 1].mValue.x, keys[i + 1].mValue.y, keys[i + 1].mValue.z);
                return glm::normalize(glm::slerp(a, b, factor));
            }
        }
        const auto& last = keys[count - 1].mValue;
        return glm::normalize(glm::quat(last.w, last.x, last.y, last.z));
    }

    void readNodeHierarchy(
        const aiAnimation* anim,
        const aiNode* node,
        float animTime,
        const glm::mat4& parentTransform,
        const glm::mat4& globalInv
    ) {
        glm::mat4 nodeTransform = aiToGlm(node->mTransformation);
        if (const aiNodeAnim* ch = findChannel(anim, node->mName.C_Str())) {
            // Valores por defecto del nodo, por si el canal no anima alguno de los tres componentes
            aiVector3D dScale, dPos;
            aiQuaternion dRot;
            node->mTransformation.Decompose(dScale, dRot, dPos);

            glm::vec3 pos = (ch->mNumPositionKeys > 0)
                ? interpVec3(ch->mPositionKeys, ch->mNumPositionKeys, animTime)
                : glm::vec3(dPos.x, dPos.y, dPos.z);
            glm::quat rot = (ch->mNumRotationKeys > 0)
                ? interpQuat(ch->mRotationKeys, ch->mNumRotationKeys, animTime)
                : glm::normalize(glm::quat(dRot.w, dRot.x, dRot.y, dRot.z));
            glm::vec3 scl = (ch->mNumScalingKeys > 0)
                ? interpVec3(ch->mScalingKeys, ch->mNumScalingKeys, animTime)
                : glm::vec3(dScale.x, dScale.y, dScale.z);

            glm::mat4 T = glm::translate(glm::mat4(1.0f), pos);
            glm::mat4 R = glm::mat4_cast(rot);
            glm::mat4 S = glm::scale(glm::mat4(1.0f), scl);
            nodeTransform = T * R * S;
        }

        glm::mat4 globalTransform = parentTransform * nodeTransform;
        std::string name(node->mName.C_Str());
        for (size_t i = 0; i < boneOffsets_.size(); ++i) {
            if (boneOffsets_[i].first == name) {
                boneMatrices[i] = globalInv * globalTransform * boneOffsets_[i].second;
            }
        }

        for (unsigned int i = 0; i < node->mNumChildren; ++i) {
            readNodeHierarchy(anim, node->mChildren[i], animTime, globalTransform, globalInv);
        }
    }
};

// ----------------------------------------------------------------------------------------------------------------------------------------8
//  Estado del objeto (esqueleto) controlado por teclado e ImGui
// ----------------------------------------------------------------------------
struct ObjectState {
    glm::vec3 position{ 0.0f, 0.0f, 0.0f };
    glm::vec3 rotationDeg{ 0.0f, 0.0f, 0.0f };   // X, Y, Z en grados
    float scale = 1.0f;
};

static glm::mat4 buildModelMatrix(const ObjectState& o) {
    glm::mat4 m(1.0f);
    m = glm::translate(m, o.position);                                              // traslacion
    m = glm::rotate(m, glm::radians(o.rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f)); // rotacion Y
    m = glm::rotate(m, glm::radians(o.rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f)); // rotacion X
    m = glm::rotate(m, glm::radians(o.rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f)); // rotacion Z
    m = glm::scale(m, glm::vec3(o.scale));                                          // escala
    return m;
}
//------------------------------------------------------------------------------------------------------------------MAIN--------------------10----
int main() {
    if (!glfwInit()) {
        std::cerr << "[Error] No se pudo inicializar GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Esqueleto y Dinosaurio GLTF - OpenGL", nullptr, nullptr);
    if (!window) {
        std::cerr << "[Error] No se pudo crear la ventana GLFW\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "[Error] No se pudo inicializar GLAD\n";
        return -1;
    }

    // Callbacks propios ANTES de iniciar ImGui (ImGui los encadena)
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // ---- Dear ImGui ----
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    ShaderProgram meshShader(kMeshVertShader, kMeshFragShader);
    ShaderProgram lineShader(kLineVert, kLineFrag);

    // ---- Carga de modelos (rutas relativas a Assets) ----
    fs::path assets = findAssetsRoot();
    std::cout << "[Info] Carpeta Assets: " << fs::absolute(assets).string() << "\n";

    fs::path floorFile = resolveFloorFile(assets);
    fs::path skeletonFile = resolveSkeletonFile(assets);
    fs::path dinoFile = resolveDinoFile(assets);

    SkinnedModel floorModel(floorFile, 0.0f, true, 0.0f);        // suelo gris, tal cual
    SkinnedModel skeleton(skeletonFile, 2.0f, true, 0.0f);       // esqueleto: altura 2, base en y = 0
    SkinnedModel dino(dinoFile, 2.0f, true, 0.0f);               // dinosaurio: altura 2, base en y = 0

    for (size_t i = 0; i < skeleton.meshes.size(); ++i) {
        const auto& m = skeleton.meshes[i];
        std::cout << "[Debug] Parte " << i << ": indices=" << m.indexCount
            << " textura=" << (m.hasTexture ? "si" : "no")
            << " color(" << m.baseColor.r << ", " << m.baseColor.g << ", " << m.baseColor.b << ")\n";
    }

    // ---- Buffer para dibujar la curva de Bezier como linea ----
    unsigned int lineVAO = 0, lineVBO = 0;
    glGenVertexArrays(1, &lineVAO);
    glGenBuffers(1, &lineVBO);
    glBindVertexArray(lineVAO);
    glBindBuffer(GL_ARRAY_BUFFER, lineVBO);
    glBufferData(GL_ARRAY_BUFFER, 200 * sizeof(glm::vec3), nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
    glBindVertexArray(0);

    ObjectState obj;
    bool  animate = true;
    float animSpeed = 1.0f;
    float animClock = 0.0f;
    bool  showFloor = true;

    // Oval de Bezier y estado del dinosaurio
    BezierOval oval;
    float ovalRX = 3.0f;         // semieje lateral
    float ovalRZ = 5.0f;         // semieje adelante-atras (mas largo)
    float dinoSpeed = 2.0f;      // unidades/seg (negativo = sentido contrario)
    float dinoDist = 0.0f;
    float dinoScale = 1.0f;
    float dinoYawOffset = 0.0f;  // corrige hacia donde "mira" el modelo
    float dinoHeight = 3.2f;     // altura de vuelo (el esqueleto mide 2, asi que queda ~1.2 sobre su cabeza)
    float dinoPitchDeg = 0.0f;   // inclinacion adelante/atras (cabeza arriba o abajo)
    float dinoRollDeg = 0.0f;    // inclinacion lateral (alas)
    float dinoBob = 0.15f;       // vaiven suave al volar
    bool  showPath = true;
    bool  dinoMove = true;

    // Parametros de iluminacion Phong (editables en ImGui)
    glm::vec3 lightPos(4.0f, 8.0f, -6.0f);
    float lightColor[3] = { 1.0f, 1.0f, 1.0f };
    float ambientStrength = 0.30f;
    float diffuseStrength = 0.80f;
    float specularStrength = 0.40f;
    float shininess = 32.0f;
    float clearColor[3] = { 0.10f, 0.11f, 0.14f };

    double prevTime = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float dt = static_cast<float>(now - prevTime);
        prevTime = now;

        glfwPollEvents();

        ImGuiIO& io = ImGui::GetIO();

        // ------------------ Entrada de teclado ------------------
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        if (!io.WantCaptureKeyboard) {
            // Camara: traslacion del punto objetivo (W/S adelante-atras, A/D izquierda-derecha, Q/E abajo-arriba)
            const float camSpeed = 4.0f * dt;
            float radYawK = glm::radians(gYaw);
            glm::vec3 forward = glm::normalize(glm::vec3(-std::cos(radYawK), 0.0f, -std::sin(radYawK)));
            glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));

            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) gTarget += forward * camSpeed;
            if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) gTarget -= forward * camSpeed;
            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) gTarget += right * camSpeed;
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) gTarget -= right * camSpeed;
            if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) gTarget.y += camSpeed;
            if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) gTarget.y -= camSpeed;

            // Objeto: rotacion con las flechas, R reinicia
            const float rotSpeed = 90.0f * dt;
            if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)  obj.rotationDeg.y -= rotSpeed;
            if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) obj.rotationDeg.y += rotSpeed;
            if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)    obj.rotationDeg.x -= rotSpeed;
            if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)  obj.rotationDeg.x += rotSpeed;
            if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
                obj = ObjectState{};
                gTarget = glm::vec3(0.0f, 1.0f, 0.0f);
            }
        }

        // ------------------ Panel ImGui ------------------
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(340, 700), ImGuiCond_FirstUseEver);
        ImGui::Begin("Controles");
        ImGui::Text("FPS: %.1f", io.Framerate);
        ImGui::TextWrapped("Mouse izq.: orbitar | Rueda: zoom\nW/A/S/D: mover camara | Q/E: bajar/subir\nFlechas: rotar objeto | R: reiniciar | ESC: salir");

        if (ImGui::CollapsingHeader("Objeto (esqueleto)", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::SliderFloat3("Posicion", glm::value_ptr(obj.position), -10.0f, 10.0f);
            ImGui::SliderFloat3("Rotacion (grados)", glm::value_ptr(obj.rotationDeg), -180.0f, 180.0f);
            ImGui::SliderFloat("Escala", &obj.scale, 0.1f, 5.0f);
            if (ImGui::Button("Reiniciar objeto")) obj = ObjectState{};
            ImGui::Checkbox("Usar huesos / animacion (skinning)", &skeleton.useSkinning);
            ImGui::Checkbox("Animar (reproducir)", &animate);
            ImGui::SliderFloat("Velocidad animacion", &animSpeed, 0.0f, 3.0f);
            ImGui::Checkbox("Mostrar suelo", &showFloor);
        }

        if (ImGui::CollapsingHeader("Dinosaurio (curva de Bezier)", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::SliderFloat("Radio lateral (X)", &ovalRX, 1.0f, 15.0f);
            ImGui::SliderFloat("Radio adelante-atras (Z)", &ovalRZ, 1.0f, 15.0f);
            ImGui::SliderFloat("Velocidad dino", &dinoSpeed, -8.0f, 8.0f);
            ImGui::SliderFloat("Escala dino", &dinoScale, 0.1f, 4.0f);
            ImGui::SliderFloat("Giro del modelo (grados)", &dinoYawOffset, -180.0f, 180.0f);
            ImGui::SliderFloat("Altura de vuelo", &dinoHeight, 0.0f, 10.0f);
            ImGui::SliderFloat("Inclinacion (pitch)", &dinoPitchDeg, -180.0f, 180.0f);
            ImGui::SliderFloat("Alabeo (roll)", &dinoRollDeg, -180.0f, 180.0f);
            ImGui::SliderFloat("Vaiven", &dinoBob, 0.0f, 0.5f);
            ImGui::Checkbox("Mover dino", &dinoMove);
            ImGui::Checkbox("Mostrar curva", &showPath);
            ImGui::Checkbox("Usar huesos dino", &dino.useSkinning);
        }

        if (ImGui::CollapsingHeader("Camara", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::SliderFloat("Distancia", &gDist, 1.5f, 60.0f);
            ImGui::SliderFloat("Yaw", &gYaw, -360.0f, 360.0f);
            ImGui::SliderFloat("Pitch", &gPitch, -60.0f, 80.0f);
            ImGui::SliderFloat3("Objetivo", glm::value_ptr(gTarget), -20.0f, 20.0f);
        }

        if (ImGui::CollapsingHeader("Iluminacion Phong", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::SliderFloat3("Posicion luz", glm::value_ptr(lightPos), -20.0f, 20.0f);
            ImGui::ColorEdit3("Color luz", lightColor);
            ImGui::SliderFloat("Ambiente", &ambientStrength, 0.0f, 1.0f);
            ImGui::SliderFloat("Difusa", &diffuseStrength, 0.0f, 1.5f);
            ImGui::SliderFloat("Especular", &specularStrength, 0.0f, 2.0f);
            ImGui::SliderFloat("Brillo (shininess)", &shininess, 1.0f, 256.0f);
        }
        ImGui::ColorEdit3("Color de fondo", clearColor);
        ImGui::End();

        ImGui::Render();

        // ------------------ Escena 3D --------------------------------------------------------------------------------------------------------------
        if (animate) animClock += dt * animSpeed;

        glClearColor(clearColor[0], clearColor[1], clearColor[2], 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        int w = 1, h = 1;
        glfwGetFramebufferSize(window, &w, &h);
        float aspect = static_cast<float>(w) / static_cast<float>(std::max(1, h));

        float radYaw = glm::radians(gYaw);
        float radPitch = glm::radians(gPitch);
        glm::vec3 camPos = gTarget + glm::vec3(
            gDist * std::cos(radPitch) * std::cos(radYaw),
            gDist * std::sin(radPitch),
            gDist * std::cos(radPitch) * std::sin(radYaw)
        );

        glm::mat4 view = glm::lookAt(camPos, gTarget, glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 proj = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 300.0f);

        meshShader.use();
        meshShader.setMat4("uView", view);
        meshShader.setMat4("uProj", proj);
        meshShader.setVec3("uViewPos", camPos);
        meshShader.setVec3("uLightPos", lightPos);
        meshShader.setVec3("uLightColor", glm::vec3(lightColor[0], lightColor[1], lightColor[2]));
        meshShader.setFloat("uAmbientStrength", ambientStrength);
        meshShader.setFloat("uDiffuseStrength", diffuseStrength);
        meshShader.setFloat("uSpecularStrength", specularStrength);
        meshShader.setFloat("uShininess", shininess);

        // Suelo gris (GLTF)
        if (showFloor) {
            floorModel.draw(meshShader, glm::mat4(1.0f));
        }

        // Esqueleto (GLTF) sobre el suelo
        skeleton.updateAnimation(animClock);
        skeleton.draw(meshShader, buildModelMatrix(obj));

        // ---- Dinosaurio volando sobre el oval de Bezier alrededor del esqueleto ----
        oval.build(ovalRX, ovalRZ);
        if (dinoMove) dinoDist += dinoSpeed * dt;

        glm::vec3 center(obj.position.x, 0.0f, obj.position.z);   // el oval sigue al esqueleto
        float tParam = oval.tFromDist(dinoDist);
        glm::vec3 dinoPos = center + oval.point(tParam);
        glm::vec3 tang = oval.tangent(tParam);
        if (dinoSpeed < 0.0f) tang = -tang;
        float yaw = std::atan2(tang.x, tang.z) + glm::radians(dinoYawOffset);

        float bob = dinoBob * std::sin(animClock * 2.0f);
        glm::vec3 flyPos = dinoPos + glm::vec3(0.0f, dinoHeight + bob, 0.0f);

        glm::mat4 dinoModel = glm::translate(glm::mat4(1.0f), flyPos)
            * glm::rotate(glm::mat4(1.0f), yaw, glm::vec3(0, 1, 0))
            * glm::rotate(glm::mat4(1.0f), glm::radians(dinoPitchDeg), glm::vec3(1, 0, 0))
            * glm::rotate(glm::mat4(1.0f), glm::radians(dinoRollDeg), glm::vec3(0, 0, 1))
            * glm::scale(glm::mat4(1.0f), glm::vec3(dinoScale));

        dino.updateAnimation(animClock);
        dino.draw(meshShader, dinoModel);

        // ---- Linea de la curva de Bezier ----
        if (showPath) {
            std::vector<glm::vec3> pts = oval.sample(200);
            for (auto& p : pts) p += center + glm::vec3(0, 0.03f, 0);
            lineShader.use();
            lineShader.setMat4("uVP", proj * view);
            lineShader.setVec3("uColor", glm::vec3(1.0f, 0.85f, 0.1f));
            glBindVertexArray(lineVAO);
            glBindBuffer(GL_ARRAY_BUFFER, lineVBO);
            glBufferSubData(GL_ARRAY_BUFFER, 0, pts.size() * sizeof(glm::vec3), pts.data());
            glDrawArrays(GL_LINE_LOOP, 0, static_cast<GLsizei>(pts.size()));
            glBindVertexArray(0);
        }

        // Interfaz ImGui encima de la escena
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    glDeleteBuffers(1, &lineVBO);
    glDeleteVertexArrays(1, &lineVAO);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}