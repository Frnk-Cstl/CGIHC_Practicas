// práctica 3: Modelado Geométrico y Cámara Sintética.
#include <stdio.h>
#include <string.h>
#include <cmath>
#include <vector>
#include <glew.h>
#include <glfw3.h>
// glm
#include <glm.hpp>
#include <gtc/matrix_transform.hpp>
#include <gtc/type_ptr.hpp>
#include <gtc/random.hpp>
// clases auxiliares
#include "Mesh.h"
#include "Shader.h"
#include "Sphere.h"
#include "Window.h"
#include "Camera.h"

// teclas:
// E: Rotar sobre el eje X
// R: Rotar sobre el eje Y
// T: Rotar sobre el eje Z

using std::vector;

// Dimensiones de la ventana
const float toRadians = 3.14159265f / 180.0;
const float PI = 3.14159265f;
GLfloat deltaTime = 0.0f;
GLfloat lastTime = 0.0f;
static double limitFPS = 1.0 / 60.0;
Camera camera;
Window mainWindow;
vector<Mesh*> meshList;
vector<Shader> shaderList;
// Shaders
static const char* vShader = "shaders/shader.vert";
static const char* fShader = "shaders/shader.frag";
static const char* vShaderColor = "shaders/shadercolor.vert";
Sphere sp = Sphere(1.0, 20, 20);

// =======================================================
// utils para la pirámide tipo Rubik
static inline glm::vec3 Lerp(const glm::vec3& a, const glm::vec3& b, float t) {
    return a + t * (b - a);
}

static void AddTriangle(const glm::vec3& a,
    const glm::vec3& b,
    const glm::vec3& c,
    std::vector<GLfloat>& verts,
    std::vector<unsigned int>& idx)
{
    unsigned int base = (unsigned int)(verts.size() / 3);
    verts.push_back(a.x); verts.push_back(a.y); verts.push_back(a.z);
    verts.push_back(b.x); verts.push_back(b.y); verts.push_back(b.z);
    verts.push_back(c.x); verts.push_back(c.y); verts.push_back(c.z);

    idx.push_back(base + 0);
    idx.push_back(base + 1);
    idx.push_back(base + 2);
}

// subdivide cara triangular en n=3 (9 triangulitos)
static void AddSubdividedFace(const glm::vec3& v0,
    const glm::vec3& v1,
    const glm::vec3& v2,
    std::vector<GLfloat>& verts,
    std::vector<unsigned int>& idx,
    int n = 3)
{
    for (int i = 0; i < n; ++i) {
        float ti0 = (float)i / n;
        float ti1 = (float)(i + 1) / n;

        glm::vec3 rowStart0 = Lerp(v0, v2, ti0);
        glm::vec3 rowEnd0 = Lerp(v1, v2, ti0);
        glm::vec3 rowStart1 = Lerp(v0, v2, ti1);
        glm::vec3 rowEnd1 = Lerp(v1, v2, ti1);

        int cols = n - i;
        for (int j = 0; j < cols; ++j) {
            float s0 = (float)j / cols;
            float s1 = (float)(j + 1) / cols;

            glm::vec3 a = Lerp(rowStart0, rowEnd0, s0);
            glm::vec3 b = Lerp(rowStart0, rowEnd0, s1);
            glm::vec3 c = Lerp(rowStart1, rowEnd1, s0);
            glm::vec3 d = Lerp(rowStart1, rowEnd1, s1);

            AddTriangle(a, c, b, verts, idx);
            if (j + 1 < cols) {
                AddTriangle(b, c, d, verts, idx);
            }
        }
    }
}

// crea 4 caras de la pirámide triangular subdividida
void CrearPiramideTriangularRubik()
{
    // vértices de base y ápice
    glm::vec3 A(-0.5f, -0.5f, 0.0f);
    glm::vec3 B(0.5f, -0.5f, 0.0f);
    glm::vec3 D(0.0f, -0.5f, -0.5f);
    glm::vec3 C(0.0f, 0.5f, -0.25f); // ápice

    // cara 0
    {
        std::vector<GLfloat> verts;
        std::vector<unsigned int> idx;
        AddSubdividedFace(A, B, C, verts, idx, 3);
        Mesh* cara = new Mesh();
        cara->CreateMesh(verts.data(), idx.data(),
            (unsigned int)verts.size(),
            (unsigned int)idx.size());
        meshList.push_back(cara); // ROJO
    }
    // cara 1
    {
        std::vector<GLfloat> verts;
        std::vector<unsigned int> idx;
        AddSubdividedFace(B, D, C, verts, idx, 3);
        Mesh* cara = new Mesh();
        cara->CreateMesh(verts.data(), idx.data(),
            (unsigned int)verts.size(),
            (unsigned int)idx.size());
        meshList.push_back(cara); // VERDE
    }
    // cara 2
    {
        std::vector<GLfloat> verts;
        std::vector<unsigned int> idx;
        AddSubdividedFace(D, A, C, verts, idx, 3);
        Mesh* cara = new Mesh();
        cara->CreateMesh(verts.data(), idx.data(),
            (unsigned int)verts.size(),
            (unsigned int)idx.size());
        meshList.push_back(cara); // AZUL
    }
    // cara 3 (base)
    {
        std::vector<GLfloat> verts;
        std::vector<unsigned int> idx;
        AddSubdividedFace(A, B, D, verts, idx, 3);
        Mesh* cara = new Mesh();
        cara->CreateMesh(verts.data(), idx.data(),
            (unsigned int)verts.size(),
            (unsigned int)idx.size());
        meshList.push_back(cara); // AMARILLO
    }
}

// =======================================================

void CreateShaders()
{
    Shader* shader1 = new Shader();
    shader1->CreateFromFiles(vShader, fShader);
    shaderList.push_back(*shader1);

    Shader* shader2 = new Shader();
    shader2->CreateFromFiles(vShaderColor, fShader);
    shaderList.push_back(*shader2);
}

int main()
{
    mainWindow = Window(800, 600);
    mainWindow.Initialise();

    // --- objetos
    CrearPiramideTriangularRubik(); // <<<< pirámide subdividida
    CreateShaders();

    camera = Camera(glm::vec3(0.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        -60.0f, 0.0f, 0.3f, 0.3f);

    GLuint uniformProjection = 0;
    GLuint uniformModel = 0;
    GLuint uniformView = 0;
    GLuint uniformColor = 0;

    glm::mat4 projection = glm::perspective(glm::radians(60.0f),
        mainWindow.getBufferWidth() / mainWindow.getBufferHeight(),
        0.1f, 100.0f);

    glm::mat4 model(1.0);
    glm::vec3 color(1.0f, 1.0f, 1.0f);

    while (!mainWindow.getShouldClose())
    {
        GLfloat now = glfwGetTime();
        deltaTime = now - lastTime;
        deltaTime += (now - lastTime) / limitFPS;
        lastTime = now;

        glfwPollEvents();
        camera.keyControl(mainWindow.getsKeys(), deltaTime);
        camera.mouseControl(mainWindow.getXChange(), mainWindow.getYChange());

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shaderList[0].useShader();
        uniformModel = shaderList[0].getModelLocation();
        uniformProjection = shaderList[0].getProjectLocation();
        uniformView = shaderList[0].getViewLocation();
        uniformColor = shaderList[0].getColorLocation();

        model = glm::mat4(1.0);
        model = glm::translate(model, glm::vec3(0.0f, 0.0f, -4.0f));
        model = glm::rotate(model, glm::radians(mainWindow.getrotax()), glm::vec3(1.0f, 0.0f, 0.0f));
        model = glm::rotate(model, glm::radians(mainWindow.getrotay()), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::rotate(model, glm::radians(mainWindow.getrotaz()), glm::vec3(0.0f, 0.0f, 1.0f));

        glUniformMatrix4fv(uniformModel, 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(uniformProjection, 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(uniformView, 1, GL_FALSE, glm::value_ptr(camera.calculateViewMatrix()));

        // dibujar cada cara con color sólido + líneas negras
        glm::vec3 colores[4] = {
            glm::vec3(1.0f, 0.0f, 0.0f), // rojo
            glm::vec3(0.0f, 1.0f, 0.0f), // verde
            glm::vec3(0.0f, 0.0f, 1.0f), // azul
            glm::vec3(1.0f, 1.0f, 0.0f)  // amarillo
        };

        for (int i = 0; i < 4; i++) {
            // --- relleno
            color = colores[i];
            glUniform3fv(uniformColor, 1, glm::value_ptr(color));
            meshList[i]->RenderMesh();

            // --- líneas negras
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            glLineWidth(3.0f);
            color = glm::vec3(0.0f, 0.0f, 0.0f);
            glUniform3fv(uniformColor, 1, glm::value_ptr(color));
            meshList[i]->RenderMesh();
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }

        glUseProgram(0);
        mainWindow.swapBuffers();
    }

    return 0;
}
