/* Gato Robot 3D - versión corregida
   Basado en la práctica de la grúa. Se usan variables locales art1..art11
   para controlar articulaciones mediante mainWindow.getsKeys().
*/

#include <stdio.h>
#include <string.h>
#include <cmath>
#include <vector>
#include <glew.h>
#include <glfw3.h>
#include <glm.hpp>
#include <gtc/matrix_transform.hpp>
#include <gtc/type_ptr.hpp>
#include <gtc/random.hpp>

#include "Mesh.h"
#include "Shader.h"
#include "Sphere.h"
#include "Window.h"
#include "Camera.h"

using std::vector;
const float PI = 3.14159265f;
GLfloat deltaTime = 0.0f;
GLfloat lastTime = 0.0f;
static double limitFPS = 1.0 / 60.0;

Camera camera;
Window mainWindow;
vector<Mesh*> meshList;
vector<Shader> shaderList;
Sphere sp = Sphere(1.0, 20, 20);

static const char* vShader = "shaders/shader.vert";
static const char* fShader = "shaders/shader.frag";

void CrearCubo() {
    unsigned int cubo_indices[] = {
        0,1,2, 2,3,0,
        1,5,6, 6,2,1,
        7,6,5, 5,4,7,
        4,0,3, 3,7,4,
        4,5,1, 1,0,4,
        3,2,6, 6,7,3
    };
    GLfloat cubo_vertices[] = {
        -0.5f,-0.5f,0.5f,  0.5f,-0.5f,0.5f,  0.5f,0.5f,0.5f,  -0.5f,0.5f,0.5f,
        -0.5f,-0.5f,-0.5f, 0.5f,-0.5f,-0.5f, 0.5f,0.5f,-0.5f, -0.5f,0.5f,-0.5f
    };
    Mesh* cubo = new Mesh();
    cubo->CreateMesh(cubo_vertices, cubo_indices, 24, 36);
    meshList.push_back(cubo);
}

void CrearCilindro(int res, float R) {
    int n, i; GLfloat dt = 2 * PI / res, x, z, y = -0.5f;
    vector<GLfloat> vertices; vector<unsigned int> indices;
    for (n = 0; n <= res; n++) {
        if (n != res) { x = R * cos(n * dt); z = R * sin(n * dt); }
        else { x = R * cos(0); z = R * sin(0); }
        for (i = 0; i < 6; i++) {
            switch (i) {
            case 0: vertices.push_back(x); break;
            case 1: vertices.push_back(y); break;
            case 2: vertices.push_back(z); break;
            case 3: vertices.push_back(x); break;
            case 4: vertices.push_back(0.5); break;
            case 5: vertices.push_back(z); break;
            }
        }
    }
    for (n = 0; n <= res; n++) { x = R * cos(n * dt); z = R * sin(n * dt); vertices.push_back(x); vertices.push_back(-0.5f); vertices.push_back(z); }
    for (n = 0; n <= res; n++) { x = R * cos(n * dt); z = R * sin(n * dt); vertices.push_back(x); vertices.push_back(0.5f); vertices.push_back(z); }
    for (i = 0; i < vertices.size(); i++) indices.push_back(i);
    Mesh* cilindro = new Mesh();
    cilindro->CreateMeshGeometry(vertices, indices, vertices.size(), indices.size());
    meshList.push_back(cilindro);
}

void CrearCono(int res, float R) {
    int n, i; GLfloat dt = 2 * PI / res, x, z, y = -0.5f; vector<GLfloat> vertices; vector<unsigned int> indices;
    vertices.push_back(0.0); vertices.push_back(0.5); vertices.push_back(0.0);
    for (n = 0; n <= res; n++) { x = R * cos(n * dt); z = R * sin(n * dt); vertices.push_back(x); vertices.push_back(y); vertices.push_back(z); }
    vertices.push_back(R * cos(0) * dt); vertices.push_back(-0.5); vertices.push_back(R * sin(0) * dt);
    for (i = 0; i < res + 2; i++) indices.push_back(i);
    Mesh* cono = new Mesh();
    cono->CreateMeshGeometry(vertices, indices, vertices.size(), res + 2);
    meshList.push_back(cono);
}

void CreateShaders() {
    Shader* shader1 = new Shader();
    shader1->CreateFromFiles(vShader, fShader);
    shaderList.push_back(*shader1);
}

int main() {
    mainWindow = Window(800, 600);
    mainWindow.Initialise();

    // crear primitivas
    CrearCubo();        // meshList[0]
    CrearCilindro(15, 1.0f); // meshList[1]
    CrearCono(25, 1.0f);     // meshList[2]
    CreateShaders();

    // activar z-buffer
    glEnable(GL_DEPTH_TEST);

    // Cámara
    camera = Camera(glm::vec3(0.0f, 3.0f, 10.0f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, 0.0f, 0.3f, 0.3f);

    GLuint uniformProjection = 0, uniformModel = 0, uniformView = 0, uniformColor = 0;
    glm::mat4 projection = glm::perspective(glm::radians(60.0f), mainWindow.getBufferWidth() / mainWindow.getBufferHeight(), 0.1f, 100.0f);

    sp.init(); sp.load();

    glm::mat4 model(1.0f), modelaux(1.0f);
    glm::vec3 color(0.8f, 0.8f, 0.8f);

    // ----------------------
    // Articulaciones locales (grados)
    float art1 = 0, art2 = 0, art3 = 0, art4 = 0, art5 = 0, art6 = 0, art7 = 0, art8 = 0, art9 = 0, art10 = 0, art11 = 0;
    // art1..art8 = patas (2 articulaciones por pata)
    // art9 = cola
    // art10 = oreja izquierda, art11 = oreja derecha

    const float speedDeg = 90.0f; // grados por segundo al mantener tecla
    // ----------------------

    while (!mainWindow.getShouldClose()) {
        GLfloat now = glfwGetTime();
        deltaTime = now - lastTime;
        deltaTime += (now - lastTime) / limitFPS;
        lastTime = now;

        glfwPollEvents();
        camera.keyControl(mainWindow.getsKeys(), deltaTime);
        camera.mouseControl(mainWindow.getXChange(), mainWindow.getYChange());

        // --- actualizar articulaciones desde teclado ---
        // Delantera izquierda: Q/A (art1), W/S (art2)
        if (mainWindow.getsKeys()[GLFW_KEY_Q]) art1 += speedDeg * deltaTime;
        if (mainWindow.getsKeys()[GLFW_KEY_A]) art1 -= speedDeg * deltaTime;
        if (mainWindow.getsKeys()[GLFW_KEY_W]) art2 += speedDeg * deltaTime;
        if (mainWindow.getsKeys()[GLFW_KEY_S]) art2 -= speedDeg * deltaTime;

        // Delantera derecha: E/D (art3), R/F (art4)
        if (mainWindow.getsKeys()[GLFW_KEY_E]) art3 += speedDeg * deltaTime;
        if (mainWindow.getsKeys()[GLFW_KEY_D]) art3 -= speedDeg * deltaTime;
        if (mainWindow.getsKeys()[GLFW_KEY_R]) art4 += speedDeg * deltaTime;
        if (mainWindow.getsKeys()[GLFW_KEY_F]) art4 -= speedDeg * deltaTime;

        // Trasera izquierda: Z/X (art5), C/V (art6)
        if (mainWindow.getsKeys()[GLFW_KEY_Z]) art5 += speedDeg * deltaTime;
        if (mainWindow.getsKeys()[GLFW_KEY_X]) art5 -= speedDeg * deltaTime;
        if (mainWindow.getsKeys()[GLFW_KEY_C]) art6 += speedDeg * deltaTime;
        if (mainWindow.getsKeys()[GLFW_KEY_V]) art6 -= speedDeg * deltaTime;

        // Trasera derecha: T/G (art7), Y/H (art8)
        if (mainWindow.getsKeys()[GLFW_KEY_T]) art7 += speedDeg * deltaTime;
        if (mainWindow.getsKeys()[GLFW_KEY_G]) art7 -= speedDeg * deltaTime;
        if (mainWindow.getsKeys()[GLFW_KEY_Y]) art8 += speedDeg * deltaTime;
        if (mainWindow.getsKeys()[GLFW_KEY_H]) art8 -= speedDeg * deltaTime;

        // Cola: U/J (art9)
        if (mainWindow.getsKeys()[GLFW_KEY_U]) art9 += speedDeg * deltaTime;
        if (mainWindow.getsKeys()[GLFW_KEY_J]) art9 -= speedDeg * deltaTime;

        // Orejas: O/L (izq = art10), P/; (der = art11)
        if (mainWindow.getsKeys()[GLFW_KEY_O]) art10 += speedDeg * deltaTime;
        if (mainWindow.getsKeys()[GLFW_KEY_L]) art10 -= speedDeg * deltaTime;
        if (mainWindow.getsKeys()[GLFW_KEY_P]) art11 += speedDeg * deltaTime;
        if (mainWindow.getsKeys()[GLFW_KEY_SEMICOLON]) art11 -= speedDeg * deltaTime;

        // Limitar rangos (opcional)
        auto clamp = [](float& v, float lo, float hi) { if (v < lo)v = lo; if (v > hi)v = hi; };
        clamp(art1, -90.0f, 90.0f); clamp(art2, -90.0f, 90.0f);
        clamp(art3, -90.0f, 90.0f); clamp(art4, -90.0f, 90.0f);
        clamp(art5, -90.0f, 90.0f); clamp(art6, -90.0f, 90.0f);
        clamp(art7, -90.0f, 90.0f); clamp(art8, -90.0f, 90.0f);
        clamp(art9, -180.0f, 180.0f); clamp(art10, -60.0f, 60.0f); clamp(art11, -60.0f, 60.0f);

        // --------- render ----------
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shaderList[0].useShader();
        uniformModel = shaderList[0].getModelLocation();
        uniformProjection = shaderList[0].getProjectLocation();
        uniformView = shaderList[0].getViewLocation();
        uniformColor = shaderList[0].getColorLocation();

        // CUERPO
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.0f, 3.0f, -4.0f));
        modelaux = model;
        model = glm::scale(model, glm::vec3(6.0f, 2.0f, 3.0f));
        glUniformMatrix4fv(uniformModel, 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(uniformProjection, 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(uniformView, 1, GL_FALSE, glm::value_ptr(camera.calculateViewMatrix()));
        color = glm::vec3(0.6f, 0.6f, 0.9f); glUniform3fv(uniformColor, 1, glm::value_ptr(color));
        meshList[0]->RenderMesh();

        // CABEZA (esfera)
        model = modelaux;
        model = glm::translate(model, glm::vec3(0.0f, 1.5f, 2.5f));
        model = glm::scale(model, glm::vec3(1.5f, 1.5f, 1.5f));
        glUniformMatrix4fv(uniformModel, 1, GL_FALSE, glm::value_ptr(model));
        color = glm::vec3(0.9f, 0.8f, 0.6f); glUniform3fv(uniformColor, 1, glm::value_ptr(color));
        sp.render();

        // OREJAS (usa art10, art11)
        model = modelaux;
        model = glm::translate(model, glm::vec3(-1.0f, 4.8f, 2.5f));
        model = glm::rotate(model, glm::radians(art10), glm::vec3(1.0f, 0.0f, 0.0f)); // <-- CORREGIDO
        model = glm::scale(model, glm::vec3(0.5f, 0.8f, 0.5f));
        glUniformMatrix4fv(uniformModel, 1, GL_FALSE, glm::value_ptr(model));
        color = glm::vec3(0.9f, 0.6f, 0.6f); glUniform3fv(uniformColor, 1, glm::value_ptr(color));
        meshList[2]->RenderMeshGeometry(); // cono

        model = modelaux;
        model = glm::translate(model, glm::vec3(1.0f, 4.8f, 2.5f));
        model = glm::rotate(model, glm::radians(art11), glm::vec3(1.0f, 0.0f, 0.0f));
        model = glm::scale(model, glm::vec3(0.5f, 0.8f, 0.5f));
        glUniformMatrix4fv(uniformModel, 1, GL_FALSE, glm::value_ptr(model));
        meshList[2]->RenderMeshGeometry();

        // COLA (art9) - cilindro
        model = modelaux;
        model = glm::translate(model, glm::vec3(0.0f, 0.5f, -2.5f));
        model = glm::rotate(model, glm::radians(art9), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(0.5f, 2.5f, 0.5f));
        glUniformMatrix4fv(uniformModel, 1, GL_FALSE, glm::value_ptr(model));
        color = glm::vec3(0.5f, 0.3f, 0.8f); glUniform3fv(uniformColor, 1, glm::value_ptr(color));
        meshList[1]->RenderMeshGeometry();

        // PATAS: cada pata 2 segmentos (art1..art8)
        // Delantera izquierda (art1, art2)
        model = modelaux;
        model = glm::translate(model, glm::vec3(-2.0f, 2.0f, 2.0f));
        model = glm::rotate(model, glm::radians(art1), glm::vec3(1.0f, 0.0f, 0.0f));
        modelaux = model;
        model = glm::scale(model, glm::vec3(0.7f, 2.0f, 0.7f)); glUniformMatrix4fv(uniformModel, 1, GL_FALSE, glm::value_ptr(model));
        meshList[0]->RenderMesh();
        model = modelaux; model = glm::translate(model, glm::vec3(0.0f, -2.0f, 0.0f));
        model = glm::rotate(model, glm::radians(art2), glm::vec3(1.0f, 0.0f, 0.0f)); model = glm::scale(model, glm::vec3(0.7f, 2.0f, 0.7f));
        glUniformMatrix4fv(uniformModel, 1, GL_FALSE, glm::value_ptr(model)); meshList[0]->RenderMesh();

        // Delantera derecha (art3, art4)
        model = modelaux;
        model = glm::translate(model, glm::vec3(2.0f, 2.0f, 2.0f)); model = glm::rotate(model, glm::radians(art3), glm::vec3(1.0f, 0.0f, 0.0f));
        modelaux = model; model = glm::scale(model, glm::vec3(0.7f, 2.0f, 0.7f)); glUniformMatrix4fv(uniformModel, 1, GL_FALSE, glm::value_ptr(model)); meshList[0]->RenderMesh();
        model = modelaux; model = glm::translate(model, glm::vec3(0.0f, -2.0f, 0.0f)); model = glm::rotate(model, glm::radians(art4), glm::vec3(1.0f, 0.0f, 0.0f));
        model = glm::scale(model, glm::vec3(0.7f, 2.0f, 0.7f)); glUniformMatrix4fv(uniformModel, 1, GL_FALSE, glm::value_ptr(model)); meshList[0]->RenderMesh();

        // Trasera izquierda (art5, art6)
        model = modelaux;
        model = glm::translate(model, glm::vec3(-2.0f, 2.0f, -2.0f)); model = glm::rotate(model, glm::radians(art5), glm::vec3(1.0f, 0.0f, 0.0f));
        modelaux = model; model = glm::scale(model, glm::vec3(0.7f, 2.0f, 0.7f)); glUniformMatrix4fv(uniformModel, 1, GL_FALSE, glm::value_ptr(model)); meshList[0]->RenderMesh();
        model = modelaux; model = glm::translate(model, glm::vec3(0.0f, -2.0f, 0.0f)); model = glm::rotate(model, glm::radians(art6), glm::vec3(1.0f, 0.0f, 0.0f));
        model = glm::scale(model, glm::vec3(0.7f, 2.0f, 0.7f)); glUniformMatrix4fv(uniformModel, 1, GL_FALSE, glm::value_ptr(model)); meshList[0]->RenderMesh();

        // Trasera derecha (art7, art8)
        model = modelaux;
        model = glm::translate(model, glm::vec3(2.0f, 2.0f, -2.0f)); model = glm::rotate(model, glm::radians(art7), glm::vec3(1.0f, 0.0f, 0.0f));
        modelaux = model; model = glm::scale(model, glm::vec3(0.7f, 2.0f, 0.7f)); glUniformMatrix4fv(uniformModel, 1, GL_FALSE, glm::value_ptr(model)); meshList[0]->RenderMesh();
        model = modelaux; model = glm::translate(model, glm::vec3(0.0f, -2.0f, 0.0f)); model = glm::rotate(model, glm::radians(art8), glm::vec3(1.0f, 0.0f, 0.0f));
        model = glm::scale(model, glm::vec3(0.7f, 2.0f, 0.7f)); glUniformMatrix4fv(uniformModel, 1, GL_FALSE, glm::value_ptr(model)); meshList[0]->RenderMesh();

        glUseProgram(0);
        mainWindow.swapBuffers();
    }

    return 0;
}
