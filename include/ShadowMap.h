#ifndef SHADOW_MAP_H
#define SHADOW_MAP_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class ShadowMap {
public:
    ShadowMap(unsigned int width = 1024, unsigned int height = 1024);
    ~ShadowMap();

    // Cria o FBO e a textura de profundidade
    bool init();

    // Calcula e guarda a lightSpaceMatrix a partir da posição da luz
    void updateLightMatrix(const glm::vec3& lightPos,
                           const glm::vec3& target = glm::vec3(0.0f),
                           float orthoSize = 12.0f,
                           float nearPlane = 1.0f,
                           float farPlane = 30.0f);

    // 1ª passada: ativa o FBO e ajusta o viewport para o depth map
    void bindForWriting();

    // Encerra a 1ª passada e restaura o framebuffer e viewport da janela
    void unbind(unsigned int screenWidth, unsigned int screenHeight);

    // 2ª passada: vincula a textura depthMap na unidade de textura informada
    void bindForReading(GLenum textureUnit = GL_TEXTURE1);

    glm::mat4 getLightSpaceMatrix() const { return lightSpaceMatrix; }
    GLuint getDepthMap() const { return depthMap; }

private:
    unsigned int shadowWidth;
    unsigned int shadowHeight;
    GLuint depthMapFBO;
    GLuint depthMap;
    glm::mat4 lightSpaceMatrix;
};

#endif
