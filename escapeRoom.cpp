#define STB_IMAGE_IMPLEMENTATION
#include <GLFW/stb_image.h>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <BibliotecasCurso/lecturaShader_0_9.h>

#include <iostream>
#include <string>
#include <cmath>

int SCR_WIDTH = 1024;
int SCR_HEIGHT = 768;

float lastTime = 0.0f;
float lapsoTime = 0.0f;

// Camara FPS
glm::vec3 posJugador(0.0f, 1.7f, 3.0f);
glm::vec3 dirMirada(0.0f, 0.0f, -1.0f);
glm::vec3 orientacionCabeza(0.0f, 1.0f, 0.0f);
float rotHorizontal = -90.0f;
float inclinacionVertical = 0.0f;

const float VEL_MOV = 3.0f;
const float VEL_GIRO = 60.0f;
const float LIMITE_X = 4.6f;
const float LIMITE_Z = 4.6f;
const float SUELO_Y = 1.7f;

bool linternaEncendida = true;

GLuint shaderProgram;
GLuint VAOcubo;

GLuint texPared, texSuelo, texTecho, texMadera, texBlanca, texNums[3];
GLuint VAOpanelDeInfo, VBOpanelDeInfo, shaderPanelDeInfo;

glm::vec3 posPapeles[3] = {{-2.2f,0.97f,-1.65f}, {2.5f,1.08f,-4.6f}, {-4.8f,1.5f,1.5f}};
bool papelLeido[3] = {false, false, false};

int papelMostrado = 0; // 0=nada, 1=papel1, 2=papel2, 3=papel3
float tiempoPapel = 0.0f;

glm::vec3 posCofre(-2.5f, 1.05f, -2.0f);
bool cofreAbierto = false;
bool mostrandoCofre = false; // Cuando el jugador pulsa E en el cofre
std::string codigoIntroducido = "";
const std::string CODIGO_CORRECTO = "927";
bool codigoFallado = false;
float tiempoFallo = 0.0f;
float tiempoExito = 0.0f;

bool llaveCogida = false;
glm::vec3 posLlave(-2.5f, 1.35f, -2.0f);

bool puertaAbierta = false;
bool juegoGanado = false;
float anguloPuerta = 0.0f; // 0 = cerrada, 90 = abierta
float tiempoVictoria = 0.0f;
glm::vec3 posPuerta(0.0f, 3.375f, 5.0f);

bool lamparaEncendida = false;
bool lamparaParpadeo = false;
float tiempoParpadeo = 0.0f;
float intensidadLampara = 0.0f;
glm::vec3 posLampara(3.5f, 2.3f, -4.6f); // En el estante del medio

glm::vec3 posBoton(0.8f, 2.0f, 17.85f); // En la pared del fondo del pasillo

void framebuffer_size_callback(GLFWwindow* w, int width, int height) {
    SCR_WIDTH = width; SCR_HEIGHT = height;
    glViewport(0, 0, width, height);
}

// Sensor de interacción
bool cercaDe(glm::vec3 punto, float radio = 1.2f) {
    glm::vec3 diff = posJugador - punto;
    diff.y = 0.0f; // Ignora la altura
    return glm::length(diff) < radio;
}

void key_callback(GLFWwindow* w, int key, int sc, int action, int mods) {
    if (action == GLFW_PRESS) {
        if (key == GLFW_KEY_F) linternaEncendida = !linternaEncendida;

        if (key == GLFW_KEY_ESCAPE) {
            if (mostrandoCofre)
                mostrandoCofre = false;
            else
                glfwSetWindowShouldClose(w, true);
        }

        if (key == GLFW_KEY_E) {
            // Calcular direccion a cada objeto
            auto mirandoHacia = [](glm::vec3 pos) {
                glm::vec3 dir = glm::normalize(pos - posJugador);
                return glm::dot(dirMirada, dir) > 0.4f; // dot compara direcciones
            };

            for (int i = 0; i < 3; i++) {
                if (!papelLeido[i] && cercaDe(posPapeles[i]) && mirandoHacia(posPapeles[i])) {
                    papelLeido[i] = true;
                    papelMostrado = i + 1;
                    tiempoPapel = 3.0f;
                    break;
                }
            }

            if (!cofreAbierto && papelLeido[0] && papelLeido[1] && papelLeido[2] && cercaDe(posCofre) && mirandoHacia(posCofre)) {
                mostrandoCofre = true; 
                codigoIntroducido = ""; 
                codigoFallado = false;
            }

            if (cofreAbierto && !llaveCogida && tiempoExito < 2.5f && cercaDe(posLlave) && mirandoHacia(posLlave))
                llaveCogida = true;

            if (llaveCogida && !puertaAbierta && cercaDe(posPuerta, 1.5f) && mirandoHacia(posPuerta))
                puertaAbierta = true;

            if (!lamparaEncendida && !lamparaParpadeo
                && cercaDe(posLampara, 1.5f) && mirandoHacia(posLampara)) {
                lamparaParpadeo = true; 
                tiempoParpadeo = 2.5f;
            }

            // Boton de salida en el pasillo
            if (puertaAbierta && !juegoGanado && cercaDe(posBoton, 1.5f) && mirandoHacia(posBoton)) {
                juegoGanado = true;
                tiempoVictoria = 999.0f;
            }
        }

        // Introducir digitos cuando el panel esta abierto
        if (mostrandoCofre && !cofreAbierto) {
            if (key >= GLFW_KEY_0 && key <= GLFW_KEY_9) {
                if (codigoIntroducido.size() < 3) {
                    codigoIntroducido += (char)('0' + (key - GLFW_KEY_0));
                }

                if (codigoIntroducido.size() == 3) {
                    if (codigoIntroducido == CODIGO_CORRECTO) {
                        cofreAbierto = true;
                        mostrandoCofre = false;
                        tiempoExito = 3.0f; // Muestra el panel verde 3 segundos
                    }
                    else {
                        codigoFallado = true;
                        tiempoFallo = 2.0f;  // Muestra error 2 segundos
                        codigoIntroducido = "";
                    }
                }
            }

            if (key == GLFW_KEY_BACKSPACE) {
                if (!codigoIntroducido.empty())
                    codigoIntroducido.pop_back();
            }

        }
    }
}

void processInput(GLFWwindow* w) {
    if (juegoGanado) return;

    float vel = VEL_MOV * lapsoTime;
    float giro = VEL_GIRO * lapsoTime;

    if (glfwGetKey(w, GLFW_KEY_LEFT) == GLFW_PRESS) rotHorizontal -= giro;
    if (glfwGetKey(w, GLFW_KEY_RIGHT) == GLFW_PRESS) rotHorizontal += giro;
    if (glfwGetKey(w, GLFW_KEY_UP) == GLFW_PRESS) inclinacionVertical += giro;
    if (glfwGetKey(w, GLFW_KEY_DOWN) == GLFW_PRESS) inclinacionVertical -= giro;
    if (inclinacionVertical > 89.0f) inclinacionVertical = 89.0f;
    if (inclinacionVertical < -89.0f) inclinacionVertical = -89.0f;

    glm::vec3 dir;
    dir.x = cosf(glm::radians(rotHorizontal)) * cosf(glm::radians(inclinacionVertical));
    dir.y = sinf(glm::radians(inclinacionVertical));
    dir.z = sinf(glm::radians(rotHorizontal)) * cosf(glm::radians(inclinacionVertical));
    dirMirada = glm::normalize(dir);

    glm::vec3 haciaDelante = glm::normalize(glm::vec3(dirMirada.x, 0.0f, dirMirada.z));
    glm::vec3 derecha = glm::normalize(glm::cross(haciaDelante, orientacionCabeza));

    glm::vec3 nuevaPos = posJugador;
    if (glfwGetKey(w, GLFW_KEY_W) == GLFW_PRESS) nuevaPos += vel * haciaDelante;
    if (glfwGetKey(w, GLFW_KEY_S) == GLFW_PRESS) nuevaPos -= vel * haciaDelante;
    if (glfwGetKey(w, GLFW_KEY_A) == GLFW_PRESS) nuevaPos -= vel * derecha;
    if (glfwGetKey(w, GLFW_KEY_D) == GLFW_PRESS) nuevaPos += vel * derecha;

    if (nuevaPos.x > LIMITE_X) nuevaPos.x = LIMITE_X;
    if (nuevaPos.x < -LIMITE_X) nuevaPos.x = -LIMITE_X;

    // Si la puerta esta abierta, el jugador puede entrar al pasillo
    if (puertaAbierta) {
        if (nuevaPos.z > 5.0f) {
            if (nuevaPos.x > 0.9f) nuevaPos.x = 0.9f;
            if (nuevaPos.x < -0.9f) nuevaPos.x = -0.9f;
            if (nuevaPos.z > 17.8f) nuevaPos.z = 17.8f;
        }
    }
    else {
        if (nuevaPos.z > LIMITE_Z) nuevaPos.z = LIMITE_Z;
    }

    if (nuevaPos.z < -LIMITE_Z) nuevaPos.z = -LIMITE_Z;

    // No atravesar la mesa
    bool dentroMesaX = (nuevaPos.x > -3.4f && nuevaPos.x < -1.6f);
    bool dentroMesaZ = (nuevaPos.z > -2.45f && nuevaPos.z < -1.55f);
    if (dentroMesaX && dentroMesaZ) {
        nuevaPos.x = posJugador.x;
        nuevaPos.z = posJugador.z;
    }

    // No atravesar las cajas
    bool dentroCajasX = (nuevaPos.x > 3.6f && nuevaPos.x < 4.8f);
    bool dentroCajasZ = (nuevaPos.z > -4.7f && nuevaPos.z < -3.2f);
    if (dentroCajasX && dentroCajasZ) {
        nuevaPos.x = posJugador.x;
        nuevaPos.z = posJugador.z;
    }

    nuevaPos.y = SUELO_Y;
    posJugador = nuevaPos;
}

// Carga textura desde archivo, si falla usa color de sustitucion
GLuint cargarTextura(const char* ruta, unsigned char r, unsigned char g, unsigned char b, bool girar = true) {
    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_set_flip_vertically_on_load(girar);
    int w, h, ch;
    unsigned char* data = stbi_load(ruta, &w, &h, &ch, 0);
    if (data) {
        GLenum fmt = (ch == 4) ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        stbi_image_free(data);
    }
    else {
        // Color de sustitucion
        unsigned char color[3] = { r, g, b };
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, color);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    return texID;
}

void crearVAOCubo() {
    float v[] = {
        // pos(3)  normal(3)  uv(2)
        // Atrás
        -0.5f,-0.5f,-0.5f,  0,0,-1,  0,0,
         0.5f,-0.5f,-0.5f,  0,0,-1,  1,0,
         0.5f, 0.5f,-0.5f,  0,0,-1,  1,1,
         0.5f, 0.5f,-0.5f,  0,0,-1,  1,1,
        -0.5f, 0.5f,-0.5f,  0,0,-1,  0,1,
        -0.5f,-0.5f,-0.5f,  0,0,-1,  0,0,
        // Delante
        -0.5f,-0.5f, 0.5f,  0,0,1,   0,0,
         0.5f,-0.5f, 0.5f,  0,0,1,   1,0,
         0.5f, 0.5f, 0.5f,  0,0,1,   1,1,
         0.5f, 0.5f, 0.5f,  0,0,1,   1,1,
        -0.5f, 0.5f, 0.5f,  0,0,1,   0,1,
        -0.5f,-0.5f, 0.5f,  0,0,1,   0,0,
        // Izquierda
        -0.5f, 0.5f, 0.5f,  -1,0,0,  1,0,
        -0.5f, 0.5f,-0.5f,  -1,0,0,  1,1,
        -0.5f,-0.5f,-0.5f,  -1,0,0,  0,1,
        -0.5f,-0.5f,-0.5f,  -1,0,0,  0,1,
        -0.5f,-0.5f, 0.5f,  -1,0,0,  0,0,
        -0.5f, 0.5f, 0.5f,  -1,0,0,  1,0,
        // Derecha
         0.5f, 0.5f, 0.5f,  1,0,0,   1,0,
         0.5f, 0.5f,-0.5f,  1,0,0,   1,1,
         0.5f,-0.5f,-0.5f,  1,0,0,   0,1,
         0.5f,-0.5f,-0.5f,  1,0,0,   0,1,
         0.5f,-0.5f, 0.5f,  1,0,0,   0,0,
         0.5f, 0.5f, 0.5f,  1,0,0,   1,0,
         // Abajo
         -0.5f,-0.5f,-0.5f,  0,-1,0,  0,1,
          0.5f,-0.5f,-0.5f,  0,-1,0,  1,1,
          0.5f,-0.5f, 0.5f,  0,-1,0,  1,0,
          0.5f,-0.5f, 0.5f,  0,-1,0,  1,0,
         -0.5f,-0.5f, 0.5f,  0,-1,0,  0,0,
         -0.5f,-0.5f,-0.5f,  0,-1,0,  0,1,
         // Arriba
         -0.5f, 0.5f,-0.5f,  0,1,0,   0,1,
          0.5f, 0.5f,-0.5f,  0,1,0,   1,1,
          0.5f, 0.5f, 0.5f,  0,1,0,   1,0,
          0.5f, 0.5f, 0.5f,  0,1,0,   1,0,
         -0.5f, 0.5f, 0.5f,  0,1,0,   0,0,
         -0.5f, 0.5f,-0.5f,  0,1,0,   0,1,
    };

    GLuint VBO;
    glGenVertexArrays(1, &VAOcubo);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAOcubo);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

void crearVAOpanelDeInfo() {
    glGenVertexArrays(1, &VAOpanelDeInfo);
    glGenBuffers(1, &VBOpanelDeInfo);
    glBindVertexArray(VAOpanelDeInfo);
    glBindBuffer(GL_ARRAY_BUFFER, VBOpanelDeInfo);
    glBufferData(GL_ARRAY_BUFFER, 6 * 4 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

void dibujarCuadrado(float x, float y, float w, float h, glm::vec3 col, GLuint tex = 0) {
    if (tex != 0) glBindTexture(GL_TEXTURE_2D, tex);
    float verts[] = {
        x,          y + h,      0.0f,       1.0f,
        x,            y,        0.0f,       0.0f,
        x + w,        y,        1.0f,       0.0f,
        x,          y + h,      0.0f,       1.0f,
        x + w,        y,        1.0f,       0.0f,
        x + w,      y + h,      1.0f,       1.0f,
    };

    glUniform3fv(glGetUniformLocation(shaderPanelDeInfo, "color"), 1, glm::value_ptr(col));
    glBindBuffer(GL_ARRAY_BUFFER, VBOpanelDeInfo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(verts), verts);
    glBindVertexArray(VAOpanelDeInfo);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

// Para dibujar los elementos 2D (contenido de los papeles, pantalla del cofre,...)
void dibujarPanelDeInfo() {
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(shaderPanelDeInfo);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texBlanca);
    glUniform1i(glGetUniformLocation(shaderPanelDeInfo, "textura"), 0);

    // Si no hay nada que mostrar, salir
    if (!mostrandoCofre && tiempoExito <= 0.0f && tiempoVictoria <= 0.0f && tiempoPapel <= 0.0f) {
        glEnable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        return;
    }

    // Panel de exito del cofre
    if (cofreAbierto && tiempoExito > 0.0f) {
        dibujarCuadrado(-0.46f, -0.26f, 0.92f, 0.52f, glm::vec3(0.0f, 0.6f, 0.0f), texBlanca);
        dibujarCuadrado(-0.45f, -0.25f, 0.9f, 0.5f, glm::vec3(0.0f, 0.15f, 0.0f), texBlanca);
        float anchoBloque = 0.08f, altoBloque = 0.14f;
        float inicioX = -0.12f, posY = 0.02f;
        glm::vec3 verde(0.2f, 1.0f, 0.2f);
        for (int i = 0; i < 3; i++) {
            dibujarCuadrado(inicioX + i * (anchoBloque + 0.02f), posY, anchoBloque, altoBloque, verde, texBlanca);
        }
        glEnable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        return;
    }

    // Panel de victoria
    if (juegoGanado && tiempoVictoria > 0.0f) {
        dibujarCuadrado(-0.51f, -0.21f, 1.02f, 0.42f, glm::vec3(0.2f, 0.4f, 1.0f), texBlanca);
        dibujarCuadrado(-0.50f, -0.20f, 1.0f, 0.40f, glm::vec3(0.0f, 0.0f, 0.15f), texBlanca);
        glm::vec3 azul(0.4f, 0.8f, 1.0f);
        dibujarCuadrado(-0.35f, 0.05f, 0.70f, 0.06f, azul, texBlanca);
        dibujarCuadrado(-0.25f, -0.05f, 0.50f, 0.04f, azul, texBlanca);
        dibujarCuadrado(-0.15f, -0.14f, 0.30f, 0.04f, azul, texBlanca);
        glEnable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        return;
    }

    // Panel del cofre (solo si mostrandoCofre)
    if (mostrandoCofre) {
        dibujarCuadrado(-0.35f, -0.30f, 0.70f, 0.55f, glm::vec3(0.05f, 0.04f, 0.03f), texBlanca);

        glm::vec3 dorado(0.8f, 0.65f, 0.1f);
        dibujarCuadrado(-0.33f, 0.18f, 0.66f, 0.02f, dorado, texBlanca);

        float inicioXDecoracion = -0.30f, anchoDecoracion = 0.06f, altoDecoracion = 0.06f, espaciado = 0.025f;
        for (int i = 0; i < 6; i++)
            dibujarCuadrado(inicioXDecoracion + i * (anchoDecoracion + espaciado), 0.09f, anchoDecoracion, altoDecoracion, dorado, texBlanca);

        dibujarCuadrado(-0.33f, 0.07f, 0.66f, 0.015f, dorado, texBlanca);

        float anchoDigito = 0.10f, altoDigito = 0.16f;
        float inicioXDigitos = -0.165f, posYDigitos = -0.10f;
        glm::vec3 colorTexto = codigoFallado ? glm::vec3(1.0f, 0.2f, 0.2f) : glm::vec3(1.0f, 1.0f, 0.8f);
        glm::vec3 colorVacio(0.35f, 0.30f, 0.20f);

        for (int i = 0; i < 3; i++) {
            float posXActual = inicioXDigitos + i * (anchoDigito + 0.04f);
            dibujarCuadrado(posXActual - 0.005f, posYDigitos - 0.005f, anchoDigito + 0.01f, altoDigito + 0.01f, glm::vec3(0.15f, 0.12f, 0.08f), texBlanca);
            bool escrito = i < (int)codigoIntroducido.size();
            if (escrito) {
                dibujarCuadrado(posXActual, posYDigitos, anchoDigito, altoDigito, colorTexto, texBlanca);
            }
            else {
                dibujarCuadrado(posXActual + 0.02f, posYDigitos + altoDigito * 0.45f, anchoDigito - 0.04f, 0.015f, colorVacio, texBlanca);
            }
        }

        if (codigoFallado)
            dibujarCuadrado(-0.30f, -0.26f, 0.60f, 0.03f, glm::vec3(0.8f, 0.1f, 0.1f), texBlanca);

        dibujarCuadrado(-0.20f, -0.27f, 0.40f, 0.012f, glm::vec3(0.4f, 0.35f, 0.25f), texBlanca);
    }

    // Papel recogido (se muestra siempre que toque, independientemente del cofre)
    if (papelMostrado > 0 && tiempoPapel > 0.0f) {
        // Fondo del papel (rectángulo beige)
        glBindTexture(GL_TEXTURE_2D, texBlanca);
        glUniform1i(glGetUniformLocation(shaderPanelDeInfo, "textura"), 0);
        dibujarCuadrado(-0.20f, -0.40f, 0.40f, 0.50f, glm::vec3(0.92f, 0.88f, 0.75f), texBlanca);

        // Número encima
        GLuint texNum = texNums[papelMostrado - 1];
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texNum);
        glUniform1i(glGetUniformLocation(shaderPanelDeInfo, "textura"), 0);
        glUniform3f(glGetUniformLocation(shaderPanelDeInfo, "color"), 0.1f, 0.1f, 0.1f);

        float verts[] = {
            -0.18f,  0.07f,  0.0f, 0.0f,
            -0.18f, -0.38f,  0.0f, 1.0f,
             0.18f, -0.38f,  1.0f, 1.0f,
            -0.18f,  0.07f,  0.0f, 0.0f,
             0.18f, -0.38f,  1.0f, 1.0f,
             0.18f,  0.07f,  1.0f, 0.0f,
        };
        glBindBuffer(GL_ARRAY_BUFFER, VBOpanelDeInfo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(verts), verts);
        glBindVertexArray(VAOpanelDeInfo);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);

        glBindTexture(GL_TEXTURE_2D, texBlanca);
    }

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
}

// Traduce y escala
glm::mat4 cubo(glm::vec3 pos, glm::vec3 escala) {
    return glm::scale(glm::translate(glm::mat4(1.0f), pos), escala);
}

void dibujar(glm::mat4 model, GLuint tex, glm::vec3 color, bool usaTex, bool rotar = false) {
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniform1i(glGetUniformLocation(shaderProgram, "usaTextura"), usaTex ? 1 : 0);
    glUniform1i(glGetUniformLocation(shaderProgram, "rotar"), rotar ? 1 : 0);
    glUniform3fv(glGetUniformLocation(shaderProgram, "colorRespaldo"), 1, glm::value_ptr(color));

    if (usaTex) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        glUniform1i(glGetUniformLocation(shaderProgram, "textura"), 0);
    }

    glBindVertexArray(VAOcubo);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);
}

void dibujarPasillo() {
    if (!puertaAbierta) return;
    const float ancho = 2.0f, alto = 8.0f, largo = 13.0f, grosor = 0.2f;

    dibujar(cubo({ 0, 0, 11.5f }, { ancho,grosor,largo }), texSuelo, { 0.35f,0.25f,0.15f }, true); // Suelo
    dibujar(cubo({ 0, alto, 11.5f}, { ancho,grosor,largo }), texTecho, { 0.2f,0.2f,0.2f }, true); // Techo
    dibujar(cubo({ -ancho / 2,alto / 2,11.5f }, { grosor,alto,largo }), texPared, { 0.4f,0.35f,0.28f }, true); // Pared izq
    dibujar(cubo({ ancho / 2,alto / 2,11.5f }, { grosor,alto,largo }), texPared, { 0.4f,0.35f,0.28f }, true); // Pared der

    // Pared del fondo
    dibujar(cubo({ -0.55f,alto / 2,18.0f }, { 0.9f,alto,grosor }), texPared, { 0.4f,0.35f,0.28f }, true, true); // Izq
    dibujar(cubo({ 0.55f,alto / 2,18.0f }, { 0.9f,alto,grosor }), texPared, { 0.4f,0.35f,0.28f }, true, true); // Der
    dibujar(cubo({ 0, 6.5f,18.0f }, { ancho + 0.2f,3,grosor }), texPared, { 0.4f,0.35f,0.28f }, true, true); // Arriba
    dibujar(cubo({ 0, 1.0f,18.0f }, { ancho + 0.2f,2,grosor }), texPared, { 0.4f,0.35f,0.28f }, true, true); // Abajo

    // Ventana
    dibujar(cubo({ 0,3.8f,18.05f }, { 1.0f,1.5f,0.05f }), 0, { 0.3f,0.4f,0.65f }, false);

    // Botón
    glm::vec3 colorBoton = juegoGanado ? glm::vec3(0.1f, 0.8f, 0.1f) : glm::vec3(0.8f, 0.1f, 0.1f);
    dibujar(cubo({ posBoton.x, posBoton.y, 17.85f }, { 0.25f,0.25f,0.08f }), 0, { 0.2f,0.2f,0.2f }, false); // Marco
    dibujar(cubo({ posBoton.x, posBoton.y, 17.80f }, { 0.15f,0.15f,0.08f }), 0, colorBoton, false); // Botón

    // Antorcha
    dibujar(cubo({ 0.85f,2.5f, 11.0f }, { 0.06f,0.25f,0.06f }), 0, { 0.3f,0.2f,0.1f }, false); // Palo
    dibujar(cubo({ 0.85f,2.75f,11.0f }, { 0.08f,0.1f, 0.08f }), 0, { 1.0f,0.6f,0.1f }, false); // Llama
}

void dibujarHabitacion() {
    const float ancho = 10.0f, alto = 8.0f, profundidad = 10.0f, grosor = 0.2f;

    // Suelo y techo
    dibujar(cubo({ 0,0,0 }, { ancho,grosor,profundidad }), texSuelo, { 0.4f,0.3f,0.2f }, true);
    dibujar(cubo({ 0,alto,0 }, { ancho,grosor,profundidad }), texTecho, { 0.25f,0.25f,0.25f }, true);

    // Paredes
    dibujar(cubo({ 0, alto / 2,-profundidad / 2 }, { ancho,alto,grosor }), texPared, { 0.5f,0.4f,0.3f }, true); // Atrás
    dibujar(cubo({ -3, alto / 2, profundidad / 2 }, { 4, alto, grosor }), texPared, { 0.5f,0.4f,0.3f }, true); // Delante izq
    dibujar(cubo({ 3, alto / 2, profundidad / 2 }, { 4, alto, grosor }), texPared, { 0.5f,0.4f,0.3f }, true); // Delante der
    dibujar(cubo({ 0, 7.375f, profundidad / 2 }, { 2.0f, 1.25f, grosor }), texPared, { 0.5f,0.4f,0.3f }, true); // Franja sobre la puerta
    dibujar(cubo({ -ancho / 2, alto / 2, 0 }, { grosor,alto,profundidad }), texPared, { 0.5f,0.4f,0.3f }, true, true); // Izquierda
    dibujar(cubo({ ancho / 2, alto / 2, 0 }, { grosor,alto,profundidad }), texPared, { 0.5f,0.4f,0.3f }, true, true); // Derecha

    // Mesa (tablero y 4 patas)
    dibujar(cubo({ -2.5f,0.9f,-2.0f }, { 1.8f,0.1f,0.9f }), 0, { 0.45f,0.28f,0.12f }, false);
    float desplazamientoX[4] = { -0.75f,-0.75f,0.75f,0.75f };
    float desplazamientoZ[4] = { -0.35f, 0.35f,-0.35f,0.35f };
    for (int i = 0; i < 4; i++)
        dibujar(cubo({ -2.5f + desplazamientoX[i],0.45f,-2.0f + desplazamientoZ[i] }, { 0.08f,0.9f,0.08f }), 0, { 0.35f,0.20f,0.08f }, false);

    // Estanterías
    for (int e = 0; e < 3; e++)
        dibujar(cubo({ 2.5f, 1.0f + e * 1.2f, -4.8f }, { 2.5f,0.08f,0.5f }), 0, { 0.4f,0.25f,0.1f }, false);

    // Cofre
    glm::vec3 colorCofre = cofreAbierto ? glm::vec3(0.2f, 0.6f, 0.2f) : glm::vec3(0.7f, 0.55f, 0.1f);
    dibujar(cubo(posCofre, { 0.5f,0.35f,0.35f }), 0, colorCofre, false);

    // Llave encima del cofre
    if (cofreAbierto && !llaveCogida) {
        dibujar(cubo(posLlave, { 0.18f,0.04f,0.04f }), 0, { 0.85f,0.75f,0.1f }, false);
        dibujar(cubo({ -2.35f,1.35f,-2.0f }, { 0.06f,0.06f,0.04f }), 0, { 0.85f,0.75f,0.1f }, false);
    }

    // Puerta
    glm::mat4 mPuerta = glm::translate(glm::mat4(1.0f), glm::vec3(-1.0f, 0.0f, profundidad / 2.0f));
    mPuerta = glm::rotate(mPuerta, glm::radians(-anguloPuerta), { 0,1,0 });
    mPuerta = glm::translate(mPuerta, { 1.00f, 3.375f, 0.0f });
    mPuerta = glm::scale(mPuerta, { 2.00f, 6.75f, 0.12f });
    dibujar(mPuerta, texMadera, { 0.25f,0.15f,0.05f }, true);

    // Candado
    if (!puertaAbierta) {
        float pz = profundidad / 2.0f - 0.08f;
        dibujar(cubo({ 0.8f, 2.2f,  pz }, { 0.25f,0.22f,0.08f }), 0, { 0.7f,0.6f,0.1f }, false);
        dibujar(cubo({ 0.71f,2.42f, pz }, { 0.06f,0.18f,0.06f }), 0, { 0.55f,0.48f,0.08f }, false);
        dibujar(cubo({ 0.89f,2.42f, pz }, { 0.06f,0.18f,0.06f }), 0, { 0.55f,0.48f,0.08f }, false);
        dibujar(cubo({ 0.8f, 2.52f, pz }, { 0.24f,0.06f,0.06f }), 0, { 0.55f,0.48f,0.08f }, false);
    }

    // Papeles
    glm::vec3 colorPapel(0.95f, 0.92f, 0.80f);
    if (!papelLeido[0])
        dibujar(cubo(posPapeles[0], { 0.20f,0.02f,0.14f }), 0, colorPapel, false);
    if (!papelLeido[1])
        dibujar(cubo(posPapeles[1], { 0.20f,0.02f,0.14f }), 0, colorPapel, false);
    if (!papelLeido[2]) {
        glm::mat4 m = glm::rotate(glm::translate(glm::mat4(1.0f), { -4.85f,1.5f,1.5f }), glm::radians(90.0f), { 0,0,1 });
        dibujar(glm::scale(m, { 0.20f,0.02f,0.14f }), 0, colorPapel, false);
    }

    // Linterna en mano
    if (!juegoGanado) {
        glm::vec3 derecha = glm::normalize(glm::cross(dirMirada, orientacionCabeza));
        glm::vec3 posLint = posJugador + derecha * 0.3f - orientacionCabeza * 0.3f + dirMirada * 0.5f;
        glm::mat4 mLint = glm::translate(glm::mat4(1), posLint);
        glm::vec3 eje = glm::cross(glm::vec3(1, 0, 0), dirMirada);
        float angulo = acosf(glm::dot(glm::vec3(1, 0, 0), dirMirada));
        if (glm::length(eje) > 0.001f) mLint = glm::rotate(mLint, angulo, glm::normalize(eje));

        glm::vec3 colorMango = linternaEncendida ? glm::vec3(0.25f, 0.25f, 0.25f) : glm::vec3(0.15f, 0.15f, 0.15f);
        glm::vec3 colorCabeza = linternaEncendida ? glm::vec3(0.9f, 0.85f, 0.6f) : glm::vec3(0.3f, 0.3f, 0.3f);
        dibujar(glm::scale(mLint, { 0.18f,0.04f,0.04f }), 0, colorMango, false);
        dibujar(glm::scale(glm::translate(mLint, { 0.1f,0,0 }), { 0.05f,0.06f,0.06f }), 0, colorCabeza, false);
    }

    // Lámpara (base + pantalla + bombilla)
    glm::vec3 colorBombilla = lamparaEncendida ? glm::vec3(1.0f, 0.95f, 0.7f) : lamparaParpadeo ? (intensidadLampara > 0 ? glm::vec3(1.0f, 0.95f, 0.7f) : glm::vec3(0.15f, 0.12f, 0.08f)) : glm::vec3(0.15f, 0.12f, 0.08f);
    dibujar(cubo({ 3.5f,2.25f,-4.6f }, { 0.08f,0.15f,0.08f }), 0, { 0.2f,0.2f,0.2f }, false);
    dibujar(cubo({ 3.5f,2.42f,-4.6f }, { 0.18f,0.12f,0.18f }), 0, { 0.35f,0.3f,0.25f }, false);
    dibujar(cubo({ 3.5f,2.35f,-4.6f }, { 0.06f,0.06f,0.06f }), 0, colorBombilla, false);

    // Silla (asiento + 4 patas + respaldo)
    dibujar(cubo({ -1.2f,0.55f,-2.0f }, { 0.5f,0.05f,0.5f }), 0, { 0.3f,0.18f,0.08f }, false);
    float desplazamientoXSilla[4] = { -0.2f,-0.2f,0.2f,0.2f };
    float desplazamientoZSilla[4] = { -0.2f,0.2f,-0.2f,0.2f };
    for (int i = 0; i < 4; i++)
        dibujar(cubo({ -1.2f + desplazamientoXSilla[i],0.27f,-2.0f + desplazamientoZSilla[i] }, { 0.04f,0.55f,0.04f }), 0, { 0.25f,0.15f,0.06f }, false);
    dibujar(cubo({ -1.2f,0.9f,-2.22f }, { 0.5f,0.7f,0.04f }), 0, { 0.3f,0.18f,0.08f }, false);

    // Alfombra
    dibujar(cubo({ 0,0.11f,0 }, { 4,0.01f,3 }), 0, { 0.35f,0.15f,0.12f }, false);

    // Cajas
    dibujar(cubo({ 4.1f,0.35f,-4.1f }, { 0.7f,0.7f,0.7f }), 0, { 0.4f,0.32f,0.18f }, false);
    dibujar(cubo({ 4.1f,1.05f,-4.1f }, { 0.6f,0.6f,0.6f }), 0, { 0.38f,0.28f,0.15f }, false);
    dibujar(cubo({ 4.4f,0.35f,-3.6f }, { 0.6f,0.6f,0.6f }), 0, { 0.42f,0.30f,0.16f }, false);

    // Libros
    float coloresLibros[4][3] = { {0.6f,0.1f,0.1f},{0.1f,0.2f,0.5f},{0.1f,0.4f,0.15f},{0.5f,0.4f,0.05f} };
    for (int estante = 0; estante < 3; estante++) {
        float alturaEstante = 1.05f + estante * 1.2f;
        for (int libro = 0; libro < 4; libro++) {
            float posLibro = 1.5f + libro * 0.22f;
            float alturaLibro = 0.15f + (libro % 3) * 0.05f;
            dibujar(cubo({ posLibro, alturaEstante + alturaLibro / 2.0f, -4.75f }, { 0.20f,alturaLibro,0.18f }), 0, { coloresLibros[libro][0],coloresLibros[libro][1],coloresLibros[libro][2] }, false);
        }
    }

    // Cuadros
    dibujar(cubo({ 4.85f,3.5f,-1.0f }, { 0.05f,2.0f,1.6f }), 0, { 0.15f,0.10f,0.05f }, false);
    dibujar(cubo({ 4.84f,3.5f,-1.0f }, { 0.03f,1.7f,1.3f }), 0, { 0.05f,0.08f,0.15f }, false);
    dibujar(cubo({ -4.85f,3.5f, 1.0f }, { 0.05f,1.8f,1.4f }), 0, { 0.2f,0.15f,0.05f }, false);
    dibujar(cubo({ -4.84f,3.5f, 1.0f }, { 0.03f,1.5f,1.1f }), 0, { 0.15f,0.05f,0.05f }, false);

    // Llave en mano
    if (llaveCogida && !puertaAbierta) {
        glm::vec3 izq = -glm::normalize(glm::cross(dirMirada, orientacionCabeza));
        glm::vec3 posLlaveM = posJugador + izq * 0.25f - orientacionCabeza * 0.28f + dirMirada * 0.45f;
        glm::mat4 mLlave = glm::translate(glm::mat4(1), posLlaveM);
        glm::vec3 eje = glm::cross(glm::vec3(1, 0, 0), dirMirada);
        float ang = acosf(glm::clamp(glm::dot(glm::vec3(1, 0, 0), dirMirada), -1.0f, 1.0f));
        if (glm::length(eje) > 0.001f) mLlave = glm::rotate(mLlave, ang, glm::normalize(eje));

        dibujar(glm::scale(mLlave, { 0.12f,0.025f,0.025f }), 0, { 0.85f,0.75f,0.1f }, false);
        dibujar(glm::scale(glm::translate(mLlave, { -0.07f,0,0 }), { 0.04f,0.04f,0.025f }), 0, { 0.85f,0.75f,0.1f }, false);
    }
}

void actualizarEstado() {
    // Temporizador de fallo del cofre
    if (tiempoFallo > 0.0f) {
        tiempoFallo -= lapsoTime;
        if (tiempoFallo <= 0.0f) {
            tiempoFallo = 0.0f;
            codigoFallado = false;
        }
    }

    // Temporizador de éxito del cofre
    if (tiempoExito > 0.0f) {
        tiempoExito = std::max(0.0f, tiempoExito - lapsoTime);
    }

    // Animación de apertura de puerta
    if (puertaAbierta && anguloPuerta < 90.0f) {
        anguloPuerta = std::min(90.0f, anguloPuerta + 60.0f * lapsoTime);
    }

    // Temporizador de victoria
    if (tiempoVictoria > 0.0f) {
        tiempoVictoria = std::max(0.0f, tiempoVictoria - lapsoTime);
    }

    // Temporizador de papel mostrado
    if (tiempoPapel > 0.0f) {
        tiempoPapel -= lapsoTime;
        if (tiempoPapel <= 0.0f) {
            tiempoPapel = 0.0f;
            papelMostrado = 0;
        }
    }

    // Parpadeo de lámpara antes de encenderse
    if (lamparaParpadeo) {
        tiempoParpadeo -= lapsoTime;
        intensidadLampara = (sinf(tiempoParpadeo * 20.0f) > 0.0f) ? 0.6f : 0.0f;
        if (tiempoParpadeo <= 0.0f) {
            lamparaParpadeo = false;
            lamparaEncendida = true;
            intensidadLampara = 1.0f;
        }
    }
}

void configurarLuces() {
    // Linterna
    glm::vec3 derecha = glm::normalize(glm::cross(dirMirada, orientacionCabeza));
    glm::vec3 posLinterna = posJugador + derecha * 0.3f - orientacionCabeza * 0.25f + dirMirada * 0.2f;
    glm::vec3 dirLinterna = glm::normalize(dirMirada - orientacionCabeza * 0.05f);

    glUniform1i(glGetUniformLocation(shaderProgram, "linterna.encendida"), linternaEncendida);
    glUniform3fv(glGetUniformLocation(shaderProgram, "linterna.pos"), 1, glm::value_ptr(posLinterna));
    glUniform3fv(glGetUniformLocation(shaderProgram, "linterna.dir"), 1, glm::value_ptr(dirLinterna));
    glUniform1f(glGetUniformLocation(shaderProgram, "linterna.cutoff"), cosf(glm::radians(8.0f)));
    glUniform1f(glGetUniformLocation(shaderProgram, "linterna.outerCutoff"), cosf(glm::radians(12.0f)));
    glUniform1f(glGetUniformLocation(shaderProgram, "linterna.constante"), 1.0f);
    glUniform1f(glGetUniformLocation(shaderProgram, "linterna.lineal"), 0.027f);
    glUniform1f(glGetUniformLocation(shaderProgram, "linterna.cuadratico"), 0.0028f);
    glUniform3f(glGetUniformLocation(shaderProgram, "linterna.color"), 1.0f, 0.95f, 0.85f);
    glUniform3f(glGetUniformLocation(shaderProgram, "luzAmbiente"), 0.15f, 0.12f, 0.10f);

    // Lámpara
    glUniform1i(glGetUniformLocation(shaderProgram, "lampara.encendida"), lamparaEncendida || lamparaParpadeo);
    glUniform3fv(glGetUniformLocation(shaderProgram, "lampara.pos"), 1, glm::value_ptr(posLampara));
    glUniform1f(glGetUniformLocation(shaderProgram, "lampara.intensidad"), intensidadLampara);
    glUniform1f(glGetUniformLocation(shaderProgram, "lampara.constante"), 0.3f);
    glUniform1f(glGetUniformLocation(shaderProgram, "lampara.lineal"), 0.04f);
    glUniform1f(glGetUniformLocation(shaderProgram, "lampara.cuadratico"), 0.008f);
    glUniform3f(glGetUniformLocation(shaderProgram, "lampara.color"), 1.0f, 0.92f, 0.75f);

    // Antorcha del pasillo
    glm::vec3 posAntorcha(0.85f, 2.75f, 11.0f);
    glUniform1i(glGetUniformLocation(shaderProgram, "antorcha.encendida"), puertaAbierta);
    glUniform3fv(glGetUniformLocation(shaderProgram, "antorcha.pos"), 1, glm::value_ptr(posAntorcha));
    glUniform1f(glGetUniformLocation(shaderProgram, "antorcha.intensidad"), 1.0f);
    glUniform1f(glGetUniformLocation(shaderProgram, "antorcha.constante"), 0.5f);
    glUniform1f(glGetUniformLocation(shaderProgram, "antorcha.lineal"), 0.08f);
    glUniform1f(glGetUniformLocation(shaderProgram, "antorcha.cuadratico"), 0.02f);
    glUniform3f(glGetUniformLocation(shaderProgram, "antorcha.color"), 1.0f, 0.6f, 0.2f);
}

void actualizarTituloVentana(GLFWwindow* window) {
    std::string titulo;
    if (mostrandoCofre)
        titulo = codigoFallado ? "Codigo INCORRECTO - intentalo de nuevo" : "Codigo: " + codigoIntroducido + "___";
    else if (juegoGanado) titulo = "HAS ESCAPADO! Enhorabuena!";
    else if (llaveCogida) titulo = "Llave cogida! Ve a la puerta y pulsa E";
    else if (cofreAbierto) titulo = "Cofre abierto! Coge la llave encima del cofre (E)";
    else titulo = "Escape Room | WASD=mover Flechas=mirar F=linterna E=interactuar";
    glfwSetWindowTitle(window, titulo.c_str());
}

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Escape Room  |  WASD=mover  Flechas=mirar  F=linterna  ESC=salir", nullptr, nullptr);
    if (!window) { 
        glfwTerminate(); 
        return -1; 
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    shaderProgram = setShaders("shader.vert", "shader.frag");

    crearVAOCubo();
    shaderPanelDeInfo = setShaders("shader_num.vert", "shader_num.frag");

    // Textura blanca 1x1 para el panel de información
    glGenTextures(1, &texBlanca);
    glBindTexture(GL_TEXTURE_2D, texBlanca);
    unsigned char blanco[3] = {255, 255, 255};
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, blanco);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);

    crearVAOpanelDeInfo();

    // Intenta cargar texturas, si no las encuentra usa color solido automaticamente
    texPared = cargarTextura("texturas/pared.jpg", 110, 90, 70);
    texSuelo = cargarTextura("texturas/suelo.jpg", 80, 60, 40);
    texTecho = cargarTextura("texturas/techo.jpg", 60, 60, 65);
    texMadera = cargarTextura("texturas/madera.jpg", 90, 55, 20);
    texNums[0] = cargarTextura("texturas/9.png", 200, 200, 200, false);
    texNums[1] = cargarTextura("texturas/2.png", 200, 200, 200, false);
    texNums[2] = cargarTextura("texturas/7.png", 200, 200, 200, false);

    lastTime = (float)glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        float now = (float)glfwGetTime();
        lapsoTime = now - lastTime;
        lastTime = now;

        processInput(window);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shaderProgram);

        glm::mat4 view = glm::lookAt(posJugador, posJugador + dirMirada, orientacionCabeza);
        glm::mat4 proj = glm::perspective(glm::radians(70.0f), (float)SCR_WIDTH / SCR_HEIGHT, 0.05f, 100.0f);

        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(proj));

        configurarLuces();
        actualizarEstado();

        dibujarHabitacion();
        dibujarPasillo();
        dibujarPanelDeInfo();
        actualizarTituloVentana(window);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAOcubo);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    return 0;
}