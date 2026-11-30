#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <Shader.h>
#include <Application.h>
#include <Cube.h>
#include <Cylinder.h>
#include <Pyramid.h>
#include <Sphere.h>
#include <Group.h>
#include <Pawn.h>
#include <Rook.h>
#include <Queen.h>
#include <King.h>
#include <Knight.h>
#include <Bishop.h>
#include <Texture.h>
#include <Board.h>
#include <Moviments.h>
#include <ShadowMap.h>
#include <iostream>

bool firstMouse = true;
float lastX = 512.0f;
float lastY = 384.0f;

//fun��o de retorno deslocamento do mouse
void mouse_callback(GLFWwindow* window, double xpos, double ypos) {

    if (!Moviments::mouseAtivo){
     firstMouse = true;
     return;
    }

    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
        return;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;

    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.0005f;

    Moviments::globalXOffset = xoffset * sensitivity;
    Moviments::globalYOffset = yoffset * sensitivity;
}

std::pair<int, int> getBoardCoords(double mouseX, double mouseY, int larguraInt, int alturaInt, glm::mat4 projection, glm::mat4 view) {

    float larguraJanela = static_cast<float>(larguraInt);
    float alturaJanela = static_cast<float>(alturaInt);

    float x_ndc = 2.0f * static_cast<float>(mouseX) / larguraJanela - 1.0f;
    float y_ndc = 1.0f - (2.0f * static_cast<float>(mouseY) / alturaJanela);

    glm::vec4 ray_clip_near = glm::vec4(x_ndc, y_ndc, -1.0f, 1.0f);
    glm::vec4 ray_clip_far  = glm::vec4(x_ndc, y_ndc,  1.0f, 1.0f);

    // 4. Inverte a matriz (Projection * View) para trazer para o Mundo
    glm::mat4 invMatriz = glm::inverse(projection * view);

    glm::vec4 ray_world_near = invMatriz * ray_clip_near;
    glm::vec4 ray_world_far  = invMatriz * ray_clip_far;

    // Normaliza��o homog�nea (divide pelo W)
    if (ray_world_near.w != 0.0f) ray_world_near /= ray_world_near.w;
    if (ray_world_far.w  != 0.0f) ray_world_far  /= ray_world_far.w;

    glm::vec3 pNear = glm::vec3(ray_world_near);
    glm::vec3 pFar  = glm::vec3(ray_world_far);


    // 5. Acha a dire��o do raio e faz a intersec��o com o plano Y = 0
    glm::vec3 direcaoRaio = glm::normalize(pFar - pNear);

    int j = -1;
    int i = -1;

    // Evita divis�o por zero caso o raio esteja perfeitamente paralelo ao plano
    if (std::abs(direcaoRaio.y) > 0.0001f) {
        float t = -pNear.y / direcaoRaio.y;
        glm::vec3 pontoNoTabuleiro = pNear + (direcaoRaio * t);

        // 6. Traduz o X e Z do mundo para os �ndices da sua matriz de xadrez [i][j]
        float startX = -3.5f;
        float startZ = -3.5f;

        j = static_cast<int>(std::floor(pontoNoTabuleiro.x - startX + 0.5f)); // Coluna
        i = static_cast<int>(std::floor(pontoNoTabuleiro.z - startZ + 0.5f)); // Linha
    }

    return {i, j};

}

std::pair<double, double> getMousePosition(GLFWwindow* window, bool mouseAtivo) {

    int largura, altura;
    glfwGetWindowSize(window, &largura, &altura);

    if (mouseAtivo) {
        return {
            largura / 2.0,
            altura / 2.0
        };
    }

    double mouseX, mouseY;
    glfwGetCursorPos(window, &mouseX, &mouseY);

    return {mouseX, mouseY};
}

void drawCrosshair()
{
    static unsigned int VAO = 0;
    static unsigned int VBO = 0;

    if (VAO == 0)
    {
        // Quatro segmentos formando uma mira
        float vertices[] = {
            // Horizontal
            -0.015f,  0.0f,
             0.015f,  0.0f,

            // Vertical
             0.0f, -0.025f,
             0.0f,  0.025f
        };

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
                              2 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
    }

    glBindVertexArray(VAO);

    glDisable(GL_DEPTH_TEST);

    glLineWidth(2.0f);

    glDrawArrays(GL_LINES, 0, 4);

    glEnable(GL_DEPTH_TEST);

    glBindVertexArray(0);
}

// lighting
glm::vec3 lightPos(10.0f, 10.0f, 10.0f);

int main() {
    // Cria janela e inicializa OpenGL
    Application app(1024, 768, "OpenGL_Chess");
    if (!app.init()) return -1;

    glfwSetCursorPosCallback(app.getWindow(), mouse_callback);

    Moviments cameraMovs;
    // Shader
    Shader shader("vertex.glsl", "fragment.glsl");
    Shader crosshairShader("crosshair_vertex.glsl", "crosshair_fragment.glsl");
    Shader shadowShader("vert_shadow_depth.glsl","frag_shadow_depth.glsl");

    shader.use();

    // Carrega texturas
    Texture tex1("wood.jpg");

    //shader.setInt("texture1", 0);

    // Propriedades da luz (Phong: ambiente + difusa + especular)
    glm::vec3 lightColor(1.0f, 0.9f, 0.85f);
    glm::vec3 diffuseColor = lightColor   * glm::vec3(0.9f);
    glm::vec3 ambientColor = diffuseColor * glm::vec3(0.5f);

    shader.setVec3("light.position", lightPos);
    shader.setVec3("light.ambient", ambientColor);
    shader.setVec3("light.diffuse", diffuseColor);
    shader.setVec3("light.specular", 1.0f, 1.0f, 1.0f);

    // Propriedades do material (parte especular)
    // A cor de cada objeto continua vindo do solidColor
    shader.setVec3("material.specular", 0.5f, 0.5f, 0.5f);
    shader.setFloat("material.shininess", 32.0f);


//grupo de pe�as
    Group pecas(
        glm::vec3(0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        glm::vec3(1.0f),
        0.0f
    );

    Cube cubo(glm::vec3(0.0f, 0.0f, 0.0f),
          glm::vec3(0.0f, 0.0f, 0.0f),
          glm::vec3(1.0f, 1.0f, 1.0f),
          0.0f,
          glm::vec4(0.5f, 0.5f, 0.5f, 1.0f),
          true
    );

    Cube cubo2(glm::vec3(1.2f, 0.5f, 2.0f),
          glm::vec3(0.0f, 0.0f, 0.0f),
          glm::vec3(1.0f, 1.0f, 1.0f),
          0.0f,
          glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
          true
    );

    // cubo.scale(glm::vec3(5.0f, 5.0f, 5.0f));

    //cria tabuleiro
    Board tabuleiro(glm::vec3(0.0f),glm::vec4(1.0f,0.0f,0.0f,1.0f));
    tabuleiro.setupInitialPieces();

    // Ativa depth test
    glEnable(GL_DEPTH_TEST);

    glm::mat4 view;
    //controle da tecla i
    bool iKeyPressionadaUltimoFrame = false;
    bool lKeyPressionadaUltimoFrame = false;

    Object* obj_Selected=nullptr;
    int selectedRow = -1;
    int selectedCol = -1;

    int destinationRow = -1;
    int destinationCol = -1;

    bool moveInProgress = false;
    bool moveCancelled = false;
    bool cancelInProgress = false;

    bool escPressionadaUltimoFrame = false;

    float deltaTime = 0.0f;
    float lastFrame = 0.0f;

    //move luz
    float lightSpeed = 8.0f;

float haloRadius = 10.0f;
float haloHeight = 10.0f;
float haloSpeed = 0.7f;

float anguloHalo = 0.0f;

bool movimentaLuzModo = false;
bool chegouNoHalo = false;

float fatorHalo = 0.0f;
glm::vec3 posicaoInicialLuz;

    ShadowMap shadowMap(4096, 4096);
    shadowMap.init();

    while (!glfwWindowShouldClose(app.getWindow())) {

        // Limpa tela e depth buffer
        //glClearColor(0.45f, 0.45f, 0.45f, 1.0f);

        //glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader.use();

        glm::mat4 model = glm::mat4(1.0f);

        shader.setMat4("model", model);

        // Configura projection
        int larguraInt, alturaInt;
        glfwGetWindowSize(app.getWindow(), &larguraInt, &alturaInt);

        glm::mat4 projection = glm::perspective(
            glm::radians(45.0f),
            (float)larguraInt / (float)alturaInt,
            0.1f,
            100.0f
        );

        bool iKeyTriggered = (glfwGetKey(app.getWindow(), GLFW_KEY_I) == GLFW_PRESS);

        //volta as peças para posi��o inicial
        if (iKeyTriggered && !iKeyPressionadaUltimoFrame)
        {
            tabuleiro.setupInitialPieces();
        }
        iKeyPressionadaUltimoFrame = iKeyTriggered;

        //calculo para sincronizar com a taxa de atualização
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

       bool lKeyTriggered = (glfwGetKey(app.getWindow(), GLFW_KEY_L) == GLFW_PRESS);

      if (lKeyTriggered && !lKeyPressionadaUltimoFrame) {
    movimentaLuzModo = !movimentaLuzModo;
    chegouNoHalo = false;

    fatorHalo = 0.0f;
    posicaoInicialLuz = lightPos;
}
       lKeyPressionadaUltimoFrame = lKeyTriggered;

if (movimentaLuzModo) {

    glm::vec3 alvo(10.0f, 10.0f, 0.0f);

    if (!chegouNoHalo) {

    fatorHalo += 0.01f;

    if (fatorHalo >= 1.0f) {
        fatorHalo = 1.0f;
        chegouNoHalo = true;
        anguloHalo = 0.0f;
    }

    lightPos = glm::mix(posicaoInicialLuz, alvo, fatorHalo);

}else {

        anguloHalo += haloSpeed * deltaTime;

        lightPos.x = haloRadius * cos(anguloHalo);
        lightPos.y = haloHeight;
        lightPos.z = haloRadius * sin(anguloHalo);

    }

} else{
        GLFWwindow* window = app.getWindow();
        // 3 controles para o plano XZ
        if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS) {
            lightPos.x -= lightSpeed * deltaTime;
        }
        if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS) {
            lightPos.x += lightSpeed * deltaTime;
        }
        if (glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS) {
            lightPos.z -= lightSpeed * deltaTime;
        }
        if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS) {
            lightPos.z += lightSpeed * deltaTime;
        }

        // 2 controles para o eixo Y (cima / baixo)
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) {
            lightPos.y += lightSpeed * deltaTime;
        }
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) {
                if(lightPos.y > 1){
            lightPos.y -= lightSpeed * deltaTime;
        }}}
       // }
        // movimenta��es de camera
        cameraMovs.update(app.getWindow(),deltaTime);

        // Configura view
        view = cameraMovs.getViewMatrix();

        // Posi��o do mouse ou da mira central
        auto [mouseX, mouseY] = getMousePosition(app.getWindow(), Moviments::mouseAtivo);

        // Identifica a casa apontada
        auto [i, j] = getBoardCoords(
            mouseX,
            mouseY,
            larguraInt,
            alturaInt,
            projection,
            view
        );

        // Atualiza o hover
        if(!cameraMovs.isTransitioning()){
            tabuleiro.setHoveredSquare(i, j);
        }

        shader.setMat4("projection", projection);
        shader.setMat4("view", view);

        // Posi��o da c�mera: necess�ria para o c�lculo da luz especular
        shader.setVec3("viewPos", cameraMovs.getPosition());
//primeira parte shadow
        shadowMap.updateLightMatrix(lightPos, glm::vec3(0.0f), 6.5f, 0.5f, 80.0f);

        shadowMap.bindForWriting();
        shadowShader.use();
        shadowShader.setMat4("lightSpaceMatrix", shadowMap.getLightSpaceMatrix());
        shadowShader.setMat4("model", model);

        pecas.draw(shadowShader, model);
        tabuleiro.draw(shadowShader, model);

        shadowMap.unbind(larguraInt, alturaInt);
        // CONTROLE DE SELE��O E MOVIMENTA��O DAS PE�AS

        // ESC cancela a sele��o ou o movimento.
        // Sem pe�a selecionada, n�o executa nenhuma a��o.
        bool escPressionada =
            glfwGetKey(app.getWindow(), GLFW_KEY_ESCAPE) == GLFW_PRESS;

        if (escPressionada && !escPressionadaUltimoFrame) {

            if (obj_Selected != nullptr) {

                cancelInProgress = true;

                if (moveInProgress) {
                    moveCancelled = true;
                }

                obj_Selected->cancelMovement();
            }
        }

        escPressionadaUltimoFrame = escPressionada;


        // Atualiza a anima��o da pe�a selecionada.
        if (obj_Selected != nullptr) {

            obj_Selected->updateMovement(deltaTime);

            // A anima��o terminou.
            if (!obj_Selected->isAnimating() &&
                !obj_Selected->isSelected()) {

                // Se havia um movimento, atualiza a matriz.
                if (moveInProgress && !moveCancelled) {

                    tabuleiro.movePieceInGrid(
                        selectedRow,
                        selectedCol,
                        destinationRow,
                        destinationCol
                    );
                }

                // Limpa o estado da sele��o.
                if (moveInProgress || cancelInProgress) {

                    obj_Selected = nullptr;

                    selectedRow = -1;
                    selectedCol = -1;

                    destinationRow = -1;
                    destinationCol = -1;

                    moveInProgress = false;
                    moveCancelled = false;
                    cancelInProgress = false;

                    tabuleiro.clearMoveHighlights();
                }
            }
        }


        // Detecta o clique do mouse.
        bool mouseLeftPressed = glfwGetMouseButton(app.getWindow(), GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;

       static bool clickUltimoFrame = false;

        if (mouseLeftPressed && !clickUltimoFrame) {

            // N�o aceita novos cliques enquanto a pe�a est� animando
            // ou retornando � posi��o original.
            bool podeInteragir =
                obj_Selected == nullptr ||
                (!obj_Selected->isAnimating() &&
                 !moveInProgress &&
                 !cancelInProgress);

            if (podeInteragir) {

                double mouseX, mouseY;

                if (Moviments::mouseAtivo) {
                    // Primeira pessoa: utiliza o centro da tela.
                    mouseX = larguraInt / 2.0;
                    mouseY = alturaInt / 2.0;
                }
                else {
                    glfwGetCursorPos(app.getWindow(), &mouseX, &mouseY);
                }



                // S� processa cliques dentro do tabuleiro.
                if (i >= 0 && i < 8 && j >= 0 && j < 8) {

                    // =============================================
                    // NENHUMA PE�A SELECIONADA
                    // =============================================

                    if (obj_Selected == nullptr) {

                        Object* clickedPiece = tabuleiro.grid[i][j];

                        // S� permite selecionar casas ocupadas.
                        if (clickedPiece != nullptr) {

                            if (clickedPiece->selectForMovement()) {

                                obj_Selected = clickedPiece;

                                selectedRow = i;
                                selectedCol = j;

                                tabuleiro.highlightOccupiedSquares();
                                tabuleiro.setMovementMode(true);
                            }
                        }
                    }

                    // =============================================
                    // J� EXISTE UMA PE�A SELECIONADA
                    // =============================================

                    else {

                        // Clicou novamente na casa original:
                        // cancela a sele��o.
                        if (i == selectedRow && j == selectedCol) {

                            cancelInProgress = true;

                            obj_Selected->cancelMovement();
                            tabuleiro.setMovementMode(false);
                        }

                        // Clicou em uma casa vazia:
                        // inicia a movimenta��o.
                        else if (tabuleiro.isSquareEmpty(i, j)) {

                            destinationRow = i;
                            destinationCol = j;

                            glm::vec3 destination =
                                tabuleiro.getSquarePosition(i, j);

                            if (obj_Selected->moveTo(destination)) {

                                moveInProgress = true;
                                moveCancelled = false;
                            }
                            tabuleiro.setMovementMode(false);
                        }

                        // Casa ocupada: n�o faz nada.
                    }
                }
            }
        }

        clickUltimoFrame = mouseLeftPressed;

        // Bind texturas
        tex1.bind(0);
glClearColor(0.45f, 0.45f, 0.45f, 1.0f);
glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

shader.use();
shader.setMat4("model", model);
shader.setMat4("projection", projection);
shader.setMat4("view", view);
shader.setMat4("lightSpaceMatrix", shadowMap.getLightSpaceMatrix());
shader.setVec3("viewPos", cameraMovs.getPosition());
shader.setVec3("light.position", lightPos);

shadowMap.bindForReading(GL_TEXTURE1);
shader.setInt("shadowMap", 1);
        pecas.draw(shader, model);
        tabuleiro.draw(shader,model);
        //cubo.draw(shader, model);
        //cubo2.draw(shader, model);

        // Crosshair
        if (Moviments::mouseAtivo && cameraMovs.isInFirstPerson())
        {
            crosshairShader.use();
            drawCrosshair();

            shader.use();
        }


        // Swap buffers e eventos
        glfwSwapBuffers(app.getWindow());
        glfwPollEvents();
    }

    return 0;
}
