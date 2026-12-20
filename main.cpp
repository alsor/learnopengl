#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <shader.h>
#include <model.h>
#include <stb_image.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <random>

void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void processInput(GLFWwindow *window);
void mouse_callback(GLFWwindow *window, double xpos, double ypos);
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset);
unsigned int loadTexture(const char *path);
unsigned int loadTextureGammaCorrected(char const *path);
unsigned int loadCubemap(vector<std::string> faces);
void renderCube();
void renderSkybox();
void renderPlane();
void renderQuad();
void renderQuadWithTangents();
void printCameraSetup();

const unsigned int SCREEN_WIDTH = 900;
const unsigned int SCREEN_HEIGHT = 900;
const unsigned int BUFFER_WIDTH = SCREEN_WIDTH * 2;
const unsigned int BUFFER_HEIGHT = SCREEN_HEIGHT * 2;
const float NEAR_PLANE = 0.1f;
const float FAR_PLANE = 1000.0f;
const unsigned int SHADOW_WIDTH = 2048, SHADOW_HEIGHT = 2048;

float deltaTime = 0.0f;
float lastFrame = 0.0f;
float lastFPSTime = 0.0f;
int frameCount = 0;

float lastX = SCREEN_WIDTH / 2.0f;
float lastY = SCREEN_HEIGHT / 2.0f;
bool firstMouse = true;

// camera setup
float yaw = -90.0;
float pitch = 0.0;
glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 2.0f);
glm::vec3 cameraFront = glm::normalize(glm::vec3(0.0f, 0.0f, -1.0f));

float fov = 45.0;
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

glm::vec3 pointLight1Position = glm::vec3(1.5f, 1.0f, 0.5f);

glm::vec3 lightPos(0.0f, 0.0f, 0.0f);

bool isPaused = false;
float elapsedTime = 0.0f;

struct Scene1
{
    Shader modelShader;
    Shader skyboxShader;
    Shader reflectionShader;
    Shader refractionShader;
    Shader lightCubeShader;
    unsigned int cubemapTexture;
    Model ourModel;
};

Scene1 setupScene1()
{
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_FRAMEBUFFER_SRGB);

    vector<std::string> faces{
        "../resources/skybox/right.jpg",
        "../resources/skybox/left.jpg",
        "../resources/skybox/top.jpg",
        "../resources/skybox/bottom.jpg",
        "../resources/skybox/front.jpg",
        "../resources/skybox/back.jpg",
    };
    unsigned int cubemapTexture = loadCubemap(faces);

    Model ourModel("../resources/backpack/backpack.obj");

    Shader modelShader("../resources/lighting.vs", "../resources/lighting.fs");
    Shader skyboxShader("../resources/skybox.vs", "../resources/skybox.fs");
    Shader reflectionShader("../resources/reflection.vs", "../resources/reflection.fs");
    Shader refractionShader("../resources/refraction.vs", "../resources/refraction.fs");
    Shader lightCubeShader("../resources/light_cube.vs", "../resources/light_cube.fs");

    skyboxShader.use();
    skyboxShader.setInt("skybox", 0);

    reflectionShader.use();
    reflectionShader.setInt("skybox", 0);

    struct Scene1 scene = {
        .modelShader = modelShader,
        .skyboxShader = skyboxShader,
        .reflectionShader = reflectionShader,
        .refractionShader = refractionShader,
        .lightCubeShader = lightCubeShader,
        .cubemapTexture = cubemapTexture,
        .ourModel = ourModel};

    return scene;
}

void renderScene1(Scene1 &scene)
{
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 projection = glm::perspective(glm::radians(fov), (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT, NEAR_PLANE, FAR_PLANE);
    glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);

    scene.modelShader.use();
    scene.modelShader.setMat4("projection", projection);
    scene.modelShader.setMat4("view", view);
    scene.modelShader.setVec3("viewPos", cameraPos);
    scene.modelShader.setFloat("material.shininess", 32.0f);

    // directional light
    scene.modelShader.setVec3("dirLight.direction", -0.2f, -1.0f, -0.3f);
    scene.modelShader.setVec3("dirLight.ambient", 0.1f);
    scene.modelShader.setVec3("dirLight.diffuse", 0.2f);
    scene.modelShader.setVec3("dirLight.specular", 0.5f, 0.5f, 0.5f);
    // spotlight
    scene.modelShader.setVec3("spotLight.position", cameraPos);
    scene.modelShader.setVec3("spotLight.direction", cameraFront);
    scene.modelShader.setVec3("spotLight.ambient", 0.01f);
    scene.modelShader.setVec3("spotLight.diffuse", 0.8f);
    scene.modelShader.setVec3("spotLight.specular", 1.0f);
    scene.modelShader.setFloat("spotLight.constant", 1.0f);
    scene.modelShader.setFloat("spotLight.linear", 0.09f);
    scene.modelShader.setFloat("spotLight.quadratic", 0.032f);
    scene.modelShader.setFloat("spotLight.cutOff", glm::cos(glm::radians(12.5f)));
    scene.modelShader.setFloat("spotLight.outerCutOff", glm::cos(glm::radians(15.0f)));
    // point light 1
    scene.modelShader.setVec3("pointLights[0].position", pointLight1Position);
    scene.modelShader.setVec3("pointLights[0].ambient", 0.01f);
    scene.modelShader.setVec3("pointLights[0].diffuse", 0.8f);
    scene.modelShader.setVec3("pointLights[0].specular", 1.0f, 1.0f, 1.0f);
    scene.modelShader.setFloat("pointLights[0].constant", 1.0f);
    scene.modelShader.setFloat("pointLights[0].linear", 0.09f);
    scene.modelShader.setFloat("pointLights[0].quadratic", 0.032f);

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::scale(model, glm::vec3(0.4f));
    model = glm::translate(model, glm::vec3(0.0f, 0.0f, 0.0f));
    model = glm::rotate(model, (float)elapsedTime, glm::vec3(0.0, 1.0, 0.0));
    scene.modelShader.setMat4("model", model);
    scene.ourModel.Draw(scene.modelShader);

    glDisable(GL_CULL_FACE);

    // mirror cube
    scene.reflectionShader.use();
    scene.reflectionShader.setMat4("projection", projection);
    scene.reflectionShader.setMat4("view", view);
    scene.reflectionShader.setVec3("cameraPos", cameraPos);
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(-2.0f, 0.0f, 0.0f));
    model = glm::rotate(model, (float)elapsedTime, glm::vec3(0.0, 1.0, 0.0));
    model = glm::scale(model, glm::vec3(0.5));
    scene.reflectionShader.setMat4("model", model);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, scene.cubemapTexture);
    renderCube();

    // glass cube
    scene.refractionShader.use();
    scene.refractionShader.setMat4("projection", projection);
    scene.refractionShader.setMat4("view", view);
    scene.refractionShader.setVec3("cameraPos", cameraPos);
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(2.0f, 0.0f, 0.0f));
    model = glm::rotate(model, (float)elapsedTime, glm::vec3(0.0, 1.0, 0.0));
    model = glm::scale(model, glm::vec3(0.5));
    scene.refractionShader.setMat4("model", model);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, scene.cubemapTexture);
    renderCube();

    // point light visual representation
    scene.lightCubeShader.use();
    scene.lightCubeShader.setMat4("projection", projection);
    scene.lightCubeShader.setMat4("view", view);
    scene.lightCubeShader.setVec3("lightColor", glm::vec3(1.0f));
    model = glm::mat4(1.0f);
    model = glm::translate(model, pointLight1Position);
    model = glm::scale(model, glm::vec3(0.15f));
    scene.lightCubeShader.setMat4("model", model);
    renderCube();

    // skybox
    glDepthFunc(GL_LEQUAL);
    scene.skyboxShader.use();
    scene.skyboxShader.setMat4("projection", projection);
    scene.skyboxShader.setMat4("view", glm::mat4(glm::mat3(view)));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, scene.cubemapTexture);
    renderSkybox();
    glDepthFunc(GL_LESS);
}

struct PlanetAndAsteroidsScene
{
    unsigned int amount;
    Shader planetShader;
    Shader asteroidShader;
    Model planet;
    Model rock;
};

PlanetAndAsteroidsScene setupPlanetAndAsteroidsScene()
{
    cameraPos = glm::vec3(0.0f, 50.0f, 100.0f);
    lightPos = glm::vec3(-1.0f, 1.0f, 0.0f);

    yaw = -92.1001;
    pitch = -18.6;
    cameraPos = glm::vec3(51.5657f, 38.9345f, 160.366f);
    cameraFront = glm::normalize(glm::vec3(-0.0347309f, -0.318959f, -0.947132f));

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    Shader planetShader("../resources/directional_light_only.vs", "../resources/directional_light_only.fs");
    Shader asteroidShader("../resources/instancing.vs", "../resources/directional_light_only.fs");

    Model planet("../resources/planet/planet.obj");
    Model rock("../resources/rock/rock.obj");

    // asteroid belt
    unsigned int amount = 200000;
    glm::mat4 *modelMatrices;
    modelMatrices = new glm::mat4[amount];
    srand(glfwGetTime());
    float radius = 175.0;
    float offset = 45.0f;
    for (unsigned int i = 0; i < amount; i++)
    {
        glm::mat4 model = glm::mat4(1.0f);

        // translate
        float angle = (float)i / (float)amount * 360.0f;
        float displacement = (rand() % (int)(2 * offset * 100)) / 100.0f - offset;
        float x = sin(angle) * radius + displacement;
        displacement = (rand() % (int)(2 * offset * 100)) / 100.0f - offset;
        float y = displacement * 0.4f;
        displacement = (rand() % (int)(2 * offset * 100)) / 100.0f - offset;
        float z = cos(angle) * radius + displacement;
        model = glm::translate(model, glm::vec3(x, y, z));

        // scale
        float scale = (rand() % 20) / 100.0f + 0.05;
        model = glm::scale(model, glm::vec3(scale));

        // rotate
        float rotAngle = (rand() % 360);
        model = glm::rotate(model, rotAngle, glm::vec3(0.4f, 0.6f, 0.8f));

        modelMatrices[i] = model;
    }
    // configure instance array
    unsigned int buffer;
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, amount * sizeof(glm::mat4), &modelMatrices[0], GL_STATIC_DRAW);
    for (unsigned int i = 0; i < rock.meshes.size(); i++)
    {
        unsigned int VAO = rock.meshes[i].VAO;
        glBindVertexArray(VAO);

        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void *)0);
        glEnableVertexAttribArray(4);
        glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void *)(sizeof(glm::vec4)));
        glEnableVertexAttribArray(5);
        glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void *)(2 * sizeof(glm::vec4)));
        glEnableVertexAttribArray(6);
        glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void *)(3 * sizeof(glm::vec4)));

        glVertexAttribDivisor(3, 1);
        glVertexAttribDivisor(4, 1);
        glVertexAttribDivisor(5, 1);
        glVertexAttribDivisor(6, 1);

        glBindVertexArray(0);
    }

    struct PlanetAndAsteroidsScene scene = {
        .amount = amount,
        .planetShader = planetShader,
        .asteroidShader = asteroidShader,
        .planet = planet,
        .rock = rock};

    return scene;
}

void renderPlanetAndAsteroidsScene(PlanetAndAsteroidsScene &scene)
{
    lightPos.x = sin(elapsedTime * 0.8f) * 1.5f;
    lightPos.y = cos(elapsedTime * 0.8f) * 1.5f;

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 projection = glm::perspective(glm::radians(fov), (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT, NEAR_PLANE, FAR_PLANE);
    glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
    scene.planetShader.use();
    scene.planetShader.setMat4("projection", projection);
    scene.planetShader.setMat4("view", view);
    scene.planetShader.setVec3("viewPos", cameraPos);
    scene.planetShader.setVec3("dirLight.direction", glm::vec3(-lightPos));
    scene.planetShader.setVec3("dirLight.ambient", 0.1f);
    scene.planetShader.setVec3("dirLight.diffuse", 0.9f);
    scene.planetShader.setVec3("dirLight.specular", 0.5f);

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, -3.0f, 0.0f));
    model = glm::scale(model, glm::vec3(4.0f, 4.0f, 4.0f));
    scene.planetShader.setMat4("model", model);
    scene.planetShader.setInt("texture_diffuse1", 0);
    scene.planet.Draw(scene.planetShader);

    scene.asteroidShader.use();
    scene.asteroidShader.setMat4("projection", projection);
    scene.asteroidShader.setMat4("view", view);
    scene.asteroidShader.setInt("material.texture_diffuse1", 0);
    scene.asteroidShader.setVec3("viewPos", cameraPos);
    scene.asteroidShader.setVec3("dirLight.direction", glm::vec3(-lightPos));
    scene.asteroidShader.setVec3("dirLight.ambient", 0.1f);
    scene.asteroidShader.setVec3("dirLight.diffuse", 0.9f);
    scene.asteroidShader.setVec3("dirLight.specular", 0.5f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scene.rock.textures_loaded[0].id);
    for (unsigned int i = 0; i < scene.rock.meshes.size(); i++)
    {
        glBindVertexArray(scene.rock.meshes[i].VAO);
        glDrawElementsInstanced(GL_TRIANGLES, (unsigned int)scene.rock.meshes[i].indices.size(), GL_UNSIGNED_INT, 0, scene.amount);
        glBindVertexArray(0);
    }
}

struct DirectionalLightShadowsScene
{
    unsigned int depthMapFBO;
    unsigned int depthMap;
    unsigned int woodTexture;
    unsigned int marbleTexture;
    unsigned int metalTexture;
    Shader shadowMapShader;
    Shader sceneShader;
    Shader lightCubeShader;
    Shader debugQuadShader;
};

DirectionalLightShadowsScene setupDirectionalLightShadowsScene()
{
    lightPos = glm::vec3(-2.0f, 4.0f, -1.0f);
    yaw = -68.5;
    pitch = -37;
    cameraPos = glm::vec3(-3.15382f, 7.52993f, 8.44137f);
    cameraFront = glm::normalize(glm::vec3(0.292701f, -0.601815f, -0.743065f));

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    // glEnable(GL_FRAMEBUFFER_SRGB);

    unsigned int depthMapFBO;
    glGenFramebuffers(1, &depthMapFBO);

    unsigned int depthMap;
    glGenTextures(1, &depthMap);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT,
                 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    // framebuffer to render shadow map into
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
    glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depthMap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    Shader lightCubeShader("../resources/light_cube.vs", "../resources/light_cube.fs");
    Shader shadowMapShader("../resources/shadow_map.vs", "../resources/shadow_map.fs");
    Shader debugQuadShader("../resources/debug_quad.vs", "../resources/debug_quad.fs");
    Shader sceneShader("../resources/directional_light_with_shadows.vs", "../resources/directional_light_with_shadows.fs");
    sceneShader.use();
    sceneShader.setInt("material.texture_diffuse1", 0);
    sceneShader.setInt("shadowMap", 1);

    unsigned int woodTexture = loadTexture("../resources/textures/wood.png");
    unsigned int marbleTexture = loadTexture("../resources/textures/marble.jpg");
    unsigned int metalTexture = loadTexture("../resources/textures/metal.png");

    debugQuadShader.use();
    debugQuadShader.setInt("depthMap", 0);

    struct DirectionalLightShadowsScene scene = {
        .depthMapFBO = depthMapFBO,
        .depthMap = depthMap,
        .woodTexture = woodTexture,
        .marbleTexture = marbleTexture,
        .metalTexture = metalTexture,
        .shadowMapShader = shadowMapShader,
        .sceneShader = sceneShader,
        .lightCubeShader = lightCubeShader,
        .debugQuadShader = debugQuadShader};

    return scene;
}

void renderDirectionalLightShadowsSceneObjects(Shader &shader, DirectionalLightShadowsScene &scene)
{
    glDisable(GL_CULL_FACE);
    shader.use();
    // floor
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scene.marbleTexture);
    glm::mat4 model = glm::mat4(1.0f);
    shader.setMat4("model", model);
    renderPlane();
    glEnable(GL_CULL_FACE);
    // cubes
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scene.metalTexture);
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, 1.5f, 0.0));
    model = glm::scale(model, glm::vec3(0.5f));
    shader.setMat4("model", model);
    renderCube();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scene.woodTexture);
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(2.0f, 0.0f, 1.0));
    model = glm::scale(model, glm::vec3(0.5f));
    shader.setMat4("model", model);
    renderCube();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scene.metalTexture);
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(-1.0f, 0.0f, 2.0));
    model = glm::rotate(model, glm::radians(60.0f), glm::normalize(glm::vec3(1.0, 0.0, 1.0)));
    model = glm::scale(model, glm::vec3(0.5f));
    shader.setMat4("model", model);
    renderCube();
}

void renderDirectionalLightShadowsScene(DirectionalLightShadowsScene scene)
{
    // move light in a circle with vertical oscillation
    lightPos.x = sin(elapsedTime * 2.0f) * 3.0f;
    lightPos.z = cos(elapsedTime * 2.0f) * 3.0f;
    lightPos.y = 2.0f + sin(elapsedTime * 2.0f) * 1.0f;

    // shadow map pass
    float near_plane = 0.5f, far_plane = 30.0f;
    glm::mat4 lightProjection = glm::ortho(-10.0f, 10.0f, -10.0f, 10.0f, near_plane, far_plane);
    glm::mat4 lightView = glm::lookAt(
        lightPos,
        glm::vec3(0.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 lightSpaceMatrix = lightProjection * lightView;
    scene.shadowMapShader.use();
    scene.shadowMapShader.setMat4("lightSpaceMatrix", lightSpaceMatrix);

    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, scene.depthMapFBO);
    glClear(GL_DEPTH_BUFFER_BIT);
    scene.shadowMapShader.use();
    scene.shadowMapShader.setMat4("lightSpaceMatrix", lightSpaceMatrix);
    renderDirectionalLightShadowsSceneObjects(scene.shadowMapShader, scene);

    // reset for rendering to screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, BUFFER_WIDTH, BUFFER_HEIGHT);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // render scene pass
    scene.sceneShader.use();
    glm::mat4 projection = glm::perspective(glm::radians(fov), (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT, NEAR_PLANE, FAR_PLANE);
    glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
    scene.sceneShader.use();
    scene.sceneShader.setMat4("projection", projection);
    scene.sceneShader.setMat4("view", view);
    scene.sceneShader.setVec3("viewPos", cameraPos);
    scene.sceneShader.setMat4("lightSpaceMatrix", lightSpaceMatrix);
    // directional light
    scene.sceneShader.setVec3("dirLight.direction", glm::vec3(0.0f) - lightPos);
    scene.sceneShader.setVec3("dirLight.ambient", 0.15f);
    scene.sceneShader.setVec3("dirLight.diffuse", 0.5f);
    scene.sceneShader.setVec3("dirLight.specular", 0.4f, 0.4f, 0.4f);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, scene.depthMap);
    renderDirectionalLightShadowsSceneObjects(scene.sceneShader, scene);

    // point light representation
    scene.lightCubeShader.use();
    scene.lightCubeShader.setMat4("projection", projection);
    scene.lightCubeShader.setMat4("view", view);
    scene.lightCubeShader.setVec3("lightColor", glm::vec3(1.0f));
    scene.lightCubeShader.use();
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(lightPos));
    model = glm::scale(model, glm::vec3(0.2f));
    scene.lightCubeShader.setMat4("model", model);
    renderCube();

    // render debug quar with shadow map depth values
    // scene.debugQuadShader.use();
    // scene.debugQuadShader.setFloat("near_plane", near_plane);
    // scene.debugQuadShader.setFloat("far_plane", far_plane);
    // glActiveTexture(GL_TEXTURE0);
    // glBindTexture(GL_TEXTURE_2D, scene.depthMap);
    // renderQuad();
}

struct PointLightShadowsScene
{
    unsigned int depthMapFBO;
    unsigned int depthCubemap;
    unsigned int woodTexture;
    unsigned int marbleTexture;
    unsigned int metalTexture;
    Shader shadowMapShader;
    Shader sceneShader;
    Shader lightCubeShader;
};

PointLightShadowsScene setupPointLightShadowsScene()
{
    lightPos = glm::vec3(0.0f);
    yaw = -207.4;
    pitch = 19.7;
    cameraPos = glm::vec3(4.24005f, -2.26034f, -3.69516f);
    cameraFront = glm::normalize(glm::vec3(-0.835849f, 0.337095f, 0.43327f));

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    // glEnable(GL_FRAMEBUFFER_SRGB);

    unsigned int depthMapFBO;
    glGenFramebuffers(1, &depthMapFBO);

    unsigned int depthCubemap;
    glGenTextures(1, &depthCubemap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, depthCubemap);
    for (unsigned int i = 0; i < 6; i++)
    {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_DEPTH_COMPONENT,
                     SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    // framebuffer to render shadow map into
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
    glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depthCubemap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Shader lightingShader("../resources/lighting.vs", "../resources/lighting.fs");
    Shader lightCubeShader("../resources/light_cube.vs", "../resources/light_cube.fs");
    Shader sceneShader("../resources/point_light_with_shadows.vs", "../resources/point_light_with_shadows.fs");
    Shader shadowMapShader("../resources/shadow_cubemap.vs", "../resources/shadow_cubemap.fs", "../resources/shadow_cubemap.gs");
    sceneShader.use();
    sceneShader.setInt("material.texture_diffuse1", 0);
    sceneShader.setInt("shadowMap", 1);

    unsigned int woodTexture = loadTexture("../resources/textures/wood.png");
    unsigned int marbleTexture = loadTexture("../resources/textures/marble.jpg");
    unsigned int metalTexture = loadTexture("../resources/textures/metal.png");

    struct PointLightShadowsScene scene = {
        .depthMapFBO = depthMapFBO,
        .depthCubemap = depthCubemap,
        .woodTexture = woodTexture,
        .marbleTexture = marbleTexture,
        .metalTexture = metalTexture,
        .shadowMapShader = shadowMapShader,
        .sceneShader = sceneShader,
        .lightCubeShader = lightCubeShader};

    return scene;
}

void renderPointLightShadowsSceneObjects(Shader &shader, PointLightShadowsScene &scene)
{
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scene.woodTexture);
    shader.use();

    // room cube
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::scale(model, glm::vec3(5.0f));
    shader.setMat4("model", model);
    glDisable(GL_CULL_FACE);
    shader.setInt("reverse_normals", 1);
    renderCube();
    shader.setInt("reverse_normals", 0);
    glEnable(GL_CULL_FACE);
    // cubes
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(4.0f, -3.5f, 0.0));
    model = glm::scale(model, glm::vec3(0.5f));
    shader.setMat4("model", model);
    renderCube();
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(2.0f, 3.0f, 1.0));
    model = glm::scale(model, glm::vec3(0.75f));
    shader.setMat4("model", model);
    renderCube();
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(-3.0f, -1.0f, 0.0));
    model = glm::scale(model, glm::vec3(0.5f));
    shader.setMat4("model", model);
    renderCube();
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(-1.5f, 1.0f, 1.5));
    model = glm::scale(model, glm::vec3(0.5f));
    shader.setMat4("model", model);
    renderCube();
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(-1.5f, 2.0f, -3.0));
    model = glm::rotate(model, glm::radians(60.0f), glm::normalize(glm::vec3(1.0, 0.0, 1.0)));
    model = glm::scale(model, glm::vec3(0.75f));
    shader.setMat4("model", model);
    renderCube();
}

void renderPointLightShadowsScene(PointLightShadowsScene scene)
{
    lightPos.z = static_cast<float>(sin(elapsedTime * 0.5) * 3.0);

    // shadow map pass
    float aspect = (float)SHADOW_WIDTH / (float)SHADOW_HEIGHT;
    float near_plane = 1.0f;
    float far_plane = 25.0f;
    glm::mat4 shadowProj = glm::perspective(glm::radians(90.0f), aspect, near_plane, far_plane);
    std::vector<glm::mat4> shadowTransforms;
    shadowTransforms.push_back(shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(1.0, 0.0, 0.0), glm::vec3(0.0, -1.0, 0.0)));
    shadowTransforms.push_back(shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(-1.0, 0.0, 0.0), glm::vec3(0.0, -1.0, 0.0)));
    shadowTransforms.push_back(shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(0.0, 1.0, 0.0), glm::vec3(0.0, 0.0, 1.0)));
    shadowTransforms.push_back(shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(0.0, -1.0, 0.0), glm::vec3(0.0, 0.0, -1.0)));
    shadowTransforms.push_back(shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(0.0, 0.0, 1.0), glm::vec3(0.0, -1.0, 0.0)));
    shadowTransforms.push_back(shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(0.0, 0.0, -1.0), glm::vec3(0.0, -1.0, 0.0)));

    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, scene.depthMapFBO);
    glClear(GL_DEPTH_BUFFER_BIT);
    scene.shadowMapShader.use();
    for (unsigned int i = 0; i < 6; ++i)
        scene.shadowMapShader.setMat4("shadowMatrices[" + std::to_string(i) + "]", shadowTransforms[i]);
    scene.shadowMapShader.setVec3("lightPos", lightPos);
    scene.shadowMapShader.setFloat("far_plane", far_plane);
    renderPointLightShadowsSceneObjects(scene.shadowMapShader, scene);

    // reset for rendering to screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, BUFFER_WIDTH, BUFFER_HEIGHT);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // render scene pass
    scene.sceneShader.use();
    glm::mat4 projection = glm::perspective(glm::radians(fov), (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT, NEAR_PLANE, FAR_PLANE);
    glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
    scene.sceneShader.use();
    scene.sceneShader.setMat4("projection", projection);
    scene.sceneShader.setMat4("view", view);
    scene.sceneShader.setVec3("viewPos", cameraPos);
    scene.sceneShader.setFloat("far_plane", far_plane);
    // point light 1
    scene.sceneShader.setVec3("pointLights[0].position", lightPos);
    scene.sceneShader.setVec3("pointLights[0].ambient", 0.05f);
    scene.sceneShader.setVec3("pointLights[0].diffuse", 0.95f);
    scene.sceneShader.setVec3("pointLights[0].specular", 0.7f, 0.7f, 0.7f);

    // for directional light
    // glActiveTexture(GL_TEXTURE1);
    // glBindTexture(GL_TEXTURE_2D, scene.depthMap);

    // for point light
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_CUBE_MAP, scene.depthCubemap);

    renderPointLightShadowsSceneObjects(scene.sceneShader, scene);

    // point light representation
    scene.lightCubeShader.use();
    scene.lightCubeShader.setMat4("projection", projection);
    scene.lightCubeShader.setMat4("view", view);
    scene.lightCubeShader.setVec3("lightColor", glm::vec3(1.0f));
    scene.lightCubeShader.use();
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(lightPos));
    model = glm::scale(model, glm::vec3(0.2f));
    scene.lightCubeShader.setMat4("model", model);
    renderCube();
}

struct NormalMappingScene
{
    unsigned int brickwallTexture;
    unsigned int brickwallNormalMap;
    Shader lightCubeShader;
    Shader shader;
};

NormalMappingScene setupNormalMappingScene()
{
    glEnable(GL_DEPTH_TEST);

    lightPos = glm::vec3(0.0f, 0.0f, 1.0f);
    yaw = -61.7;
    pitch = -9.89999;
    cameraPos = glm::vec3(-1.82168f, 0.629387f, 3.94418f);
    cameraFront = glm::normalize(glm::vec3(0.467029f, -0.171929f, -0.867366f));

    unsigned int brickwallTexture = loadTexture("../resources/brickwall.jpg");
    unsigned int brickwallNormalMap = loadTexture("../resources/brickwall_normal.jpg");

    Shader lightCubeShader("../resources/light_cube.vs", "../resources/light_cube.fs");
    Shader shader("../resources/point_light_with_normal_mapping.vs", "../resources/point_light_with_normal_mapping.fs");
    shader.use();
    shader.setInt("material.texture_diffuse1", 0);
    shader.setInt("material.texture_normal1", 1);

    struct NormalMappingScene result = {
        .brickwallTexture = brickwallTexture,
        .brickwallNormalMap = brickwallNormalMap,
        .lightCubeShader = lightCubeShader,
        .shader = shader};
    return result;
}

void renderNormalMappingScene(NormalMappingScene scene)
{
    lightPos.x = sin(elapsedTime * 1.0f) * 2.0f;
    lightPos.y = cos(elapsedTime * 1.0f) * 2.0f;

    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 projection = glm::perspective(glm::radians(fov), (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT, NEAR_PLANE, FAR_PLANE);
    glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
    scene.shader.use();
    scene.shader.setMat4("projection", projection);
    scene.shader.setMat4("view", view);
    scene.shader.setVec3("viewPos", cameraPos);
    // point light 1
    scene.shader.setVec3("lightPos", lightPos);
    scene.shader.setVec3("pointLights[0].ambient", 0.05f);
    scene.shader.setVec3("pointLights[0].diffuse", 0.95f);
    scene.shader.setVec3("pointLights[0].specular", 0.7f, 0.7f, 0.7f);

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0, 0.0, -1.0));
    model = glm::rotate(model, glm::radians(sin(elapsedTime * 1.5f) * 20.0f), glm::normalize(glm::vec3(0.0, 1.0, 0.0)));
    // model = glm::scale(model, glm::vec3(0.2));
    scene.shader.setMat4("model", model);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scene.brickwallTexture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, scene.brickwallNormalMap);

    renderQuadWithTangents();

    // point light representation
    scene.lightCubeShader.use();
    scene.lightCubeShader.setMat4("projection", projection);
    scene.lightCubeShader.setMat4("view", view);
    scene.lightCubeShader.setVec3("lightColor", glm::vec3(1.0f));
    scene.lightCubeShader.use();
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(lightPos));
    model = glm::scale(model, glm::vec3(0.2f));
    scene.lightCubeShader.setMat4("model", model);
    renderCube();
}

struct SingleModelScene
{
    unsigned int depthMapFBO;
    unsigned int depthCubemap;
    Model model;
    Shader shader;
    Shader shadowMapShader;
    Shader lightCubeShader;
};

SingleModelScene setupSingleModelScene()
{
    lightPos = glm::vec3(0.0f, 0.0f, 1.5f);
    yaw = -61.7;
    pitch = -9.89999;
    cameraPos = glm::vec3(-1.82168f, 0.629387f, 3.94418f);
    cameraFront = glm::normalize(glm::vec3(0.467029f, -0.171929f, -0.867366f));

    stbi_set_flip_vertically_on_load(true);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    // glEnable(GL_BLEND);
    // glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_FRAMEBUFFER_SRGB);

    unsigned int depthMapFBO;
    glGenFramebuffers(1, &depthMapFBO);

    unsigned int depthCubemap;
    glGenTextures(1, &depthCubemap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, depthCubemap);
    for (unsigned int i = 0; i < 6; i++)
    {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_DEPTH_COMPONENT,
                     SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    // framebuffer to render shadow map into
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
    glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depthCubemap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    Model model("../resources/backpack/backpack.obj");
    Shader shader("../resources/point_light_with_specular_normal_and_shadows.vs", "../resources/point_light_with_specular_normal_and_shadows.fs");
    // Shader shader("../resources/point_light_only.vs", "../resources/point_light_only.fs");
    Shader shadowMapShader("../resources/shadow_cubemap.vs", "../resources/shadow_cubemap.fs", "../resources/shadow_cubemap.gs");
    Shader lightCubeShader("../resources/light_cube.vs", "../resources/light_cube.fs");

    struct SingleModelScene result = {
        .depthMapFBO = depthMapFBO,
        .depthCubemap = depthCubemap,
        .model = model,
        .shader = shader,
        .shadowMapShader = shadowMapShader,
        .lightCubeShader = lightCubeShader};
    return result;
}

void renderSingleModelScene(SingleModelScene &scene)
{
    lightPos.x = sin(elapsedTime * 0.2f) * 2.0f;
    lightPos.y = cos(elapsedTime * 0.2f) * 2.0f;

    // shadow map pass
    float aspect = (float)SHADOW_WIDTH / (float)SHADOW_HEIGHT;
    float near_plane = 0.1f;
    float far_plane = 15.0f;
    glm::mat4 shadowProj = glm::perspective(glm::radians(90.0f), aspect, near_plane, far_plane);
    std::vector<glm::mat4> shadowTransforms;
    shadowTransforms.push_back(shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(1.0, 0.0, 0.0), glm::vec3(0.0, -1.0, 0.0)));
    shadowTransforms.push_back(shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(-1.0, 0.0, 0.0), glm::vec3(0.0, -1.0, 0.0)));
    shadowTransforms.push_back(shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(0.0, 1.0, 0.0), glm::vec3(0.0, 0.0, 1.0)));
    shadowTransforms.push_back(shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(0.0, -1.0, 0.0), glm::vec3(0.0, 0.0, -1.0)));
    shadowTransforms.push_back(shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(0.0, 0.0, 1.0), glm::vec3(0.0, -1.0, 0.0)));
    shadowTransforms.push_back(shadowProj * glm::lookAt(lightPos, lightPos + glm::vec3(0.0, 0.0, -1.0), glm::vec3(0.0, -1.0, 0.0)));

    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, scene.depthMapFBO);
    glClear(GL_DEPTH_BUFFER_BIT);
    scene.shadowMapShader.use();
    for (unsigned int i = 0; i < 6; ++i)
        scene.shadowMapShader.setMat4("shadowMatrices[" + std::to_string(i) + "]", shadowTransforms[i]);
    scene.shadowMapShader.setVec3("lightPos", lightPos);
    scene.shadowMapShader.setFloat("far_plane", far_plane);

    // model matrix used for both passees (shadow map and scene itself)
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::scale(model, glm::vec3(0.5f));
    model = glm::translate(model, glm::vec3(0.0f, 0.0f, 0.0f));
    model = glm::rotate(model, (float)elapsedTime * 0.3f, glm::vec3(0.0, 1.0, 0.0));
    // model = glm::rotate(model, (float)elapsedTime * 1.1f, glm::vec3(1.0, 0.0, 0.0));
    // model = glm::rotate(model, (float)elapsedTime * 0.5f, glm::vec3(0.0, 0.0, 1.0));

    scene.shadowMapShader.setMat4("model", model);
    scene.model.Draw(scene.shadowMapShader);

    // reset for rendering to screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, BUFFER_WIDTH, BUFFER_HEIGHT);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 projection = glm::perspective(glm::radians(fov), (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT, NEAR_PLANE, FAR_PLANE);
    glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);

    scene.shader.use();
    scene.shader.setMat4("projection", projection);
    scene.shader.setMat4("view", view);
    scene.shader.setVec3("viewPos", cameraPos);
    scene.shader.setFloat("far_plane", far_plane);
    scene.shader.setFloat("material.shininess", 64.0f);

    // point light 1
    scene.shader.setVec3("lightPos", lightPos);
    scene.shader.setVec3("lightAmbient", 0.1f);
    scene.shader.setVec3("lightDiffuse", 0.9f);
    scene.shader.setVec3("lightSpecular", 1.0f);

    scene.shader.setMat4("model", model);
    // bind shadow map
    scene.shader.setInt("shadowMap", 10);
    glActiveTexture(GL_TEXTURE10);
    glBindTexture(GL_TEXTURE_CUBE_MAP, scene.depthCubemap);
    scene.model.Draw(scene.shader);

    // point light representation
    scene.lightCubeShader.use();
    scene.lightCubeShader.setMat4("projection", projection);
    scene.lightCubeShader.setMat4("view", view);
    scene.lightCubeShader.setVec3("lightColor", glm::vec3(1.0f));
    scene.lightCubeShader.use();
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(lightPos));
    model = glm::scale(model, glm::vec3(0.2f));
    scene.lightCubeShader.setMat4("model", model);
    renderCube();
}

struct ParallaxMappingScene
{
    unsigned int bricks2DiffuseMap;
    unsigned int bricks2NormalMap;
    unsigned int bricks2DepthMap;
    Shader lightCubeShader;
    Shader shader;
};

ParallaxMappingScene setupParallaxMappingScene()
{
    glEnable(GL_DEPTH_TEST);

    lightPos = glm::vec3(0.0f, 0.0f, 1.0f);
    yaw = -61.7;
    pitch = -9.89999;
    cameraPos = glm::vec3(-1.82168f, 0.629387f, 3.94418f);
    cameraFront = glm::normalize(glm::vec3(0.467029f, -0.171929f, -0.867366f));

    // unsigned int bricks2DiffuseMap = loadTexture("../resources/textures/bricks2.jpg");
    // unsigned int bricks2NormalMap = loadTexture("../resources/textures/bricks2_normal.jpg");
    // unsigned int bricks2DepthMap = loadTexture("../resources/textures/bricks2_disp.jpg");
    unsigned int bricks2DiffuseMap = loadTexture("../resources/textures/wood.png");
    unsigned int bricks2NormalMap = loadTexture("../resources/textures/toy_box_normal.png");
    unsigned int bricks2DepthMap = loadTexture("../resources/textures/toy_box_disp.png");

    Shader lightCubeShader("../resources/light_cube.vs", "../resources/light_cube.fs");
    // Shader shader("../resources/point_light_with_normal_mapping.vs", "../resources/point_light_with_normal_mapping.fs");
    Shader shader("../resources/point_light_with_normal_and_parallax_mapping.vs", "../resources/point_light_with_normal_and_parallax_mapping.fs");
    shader.use();
    shader.setFloat("height_scale", 0.12f);
    shader.setInt("material.texture_diffuse1", 0);
    shader.setInt("material.texture_normal1", 1);
    shader.setInt("material.texture_depth1", 2);

    struct ParallaxMappingScene result = {
        .bricks2DiffuseMap = bricks2DiffuseMap,
        .bricks2NormalMap = bricks2NormalMap,
        .bricks2DepthMap = bricks2DepthMap,
        .lightCubeShader = lightCubeShader,
        .shader = shader};
    return result;
}

void renderParallaxMappingScene(ParallaxMappingScene &scene)
{
    lightPos.x = sin(elapsedTime * 1.0f) * 2.0f;
    lightPos.y = cos(elapsedTime * 1.0f) * 2.0f;

    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 projection = glm::perspective(glm::radians(fov), (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT, NEAR_PLANE, FAR_PLANE);
    glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
    scene.shader.use();
    scene.shader.setMat4("projection", projection);
    scene.shader.setMat4("view", view);
    scene.shader.setVec3("viewPos", cameraPos);
    // point light 1
    scene.shader.setVec3("lightPos", lightPos);
    scene.shader.setVec3("pointLights[0].ambient", 0.05f);
    scene.shader.setVec3("pointLights[0].diffuse", 0.95f);
    scene.shader.setVec3("pointLights[0].specular", 0.7f, 0.7f, 0.7f);

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0, 0.0, -1.0));
    model = glm::scale(model, glm::vec3(1.5f));
    model = glm::rotate(model, glm::radians(sin(elapsedTime * 1.5f) * 20.0f), glm::normalize(glm::vec3(0.0, 1.0, 0.0)));
    scene.shader.setMat4("model", model);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scene.bricks2DiffuseMap);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, scene.bricks2NormalMap);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, scene.bricks2DepthMap);

    renderQuadWithTangents();

    // point light representation
    scene.lightCubeShader.use();
    scene.lightCubeShader.setMat4("projection", projection);
    scene.lightCubeShader.setMat4("view", view);
    scene.lightCubeShader.setVec3("lightColor", glm::vec3(1.0f));
    scene.lightCubeShader.use();
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(lightPos));
    model = glm::scale(model, glm::vec3(0.2f));
    scene.lightCubeShader.setMat4("model", model);
    renderCube();
}

struct DeferredShadingScene
{
    unsigned int gBuffer;
    unsigned int gPosition;
    unsigned int gNormal;
    unsigned int gAlbedoSpec;
    Model backpackModel;
    Shader geometryPassShader;
    Shader lightingPassShader;
    Shader lightCubeShader;
};

DeferredShadingScene setupDeferredShadingScene()
{
    yaw = -90;
    pitch = 0.0;
    cameraPos = glm::vec3(0.0f, 0.0f, 4.0f);
    cameraFront = glm::normalize(glm::vec3(0.0f, 0.0f, -1.0f));

    lightPos = glm::vec3(0.0f, 0.0f, 0.0f);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_FRAMEBUFFER_SRGB);

    // prepare gBuffer
    unsigned int gBuffer;
    glGenFramebuffers(1, &gBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, gBuffer);
    unsigned int gPosition, gNormal, gAlbedoSpec;

    // position buffer
    glGenTextures(1, &gPosition);
    glBindTexture(GL_TEXTURE_2D, gPosition);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, BUFFER_WIDTH, BUFFER_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gPosition, 0);

    // normal buffer
    glGenTextures(1, &gNormal);
    glBindTexture(GL_TEXTURE_2D, gNormal);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, BUFFER_WIDTH, BUFFER_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, gNormal, 0);

    // color + specular buffer
    glGenTextures(1, &gAlbedoSpec);
    glBindTexture(GL_TEXTURE_2D, gAlbedoSpec);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, BUFFER_WIDTH, BUFFER_HEIGHT, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, gAlbedoSpec, 0);

    // enable multiple render targets
    unsigned int attachments[3] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2};
    glDrawBuffers(3, attachments);

    // depth buffer
    unsigned int rboDepth;
    glGenRenderbuffers(1, &rboDepth);
    glBindRenderbuffer(GL_RENDERBUFFER, rboDepth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, BUFFER_WIDTH, BUFFER_HEIGHT);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rboDepth);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cout << "Framebuffer is not complete!" << std::endl;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // load model
    stbi_set_flip_vertically_on_load(true);
    Model backpackModel("../resources/backpack/backpack.obj");

    // shaders
    Shader geometryPassShader("../resources/g_buffer.vs", "../resources/g_buffer.fs");
    Shader lightingPassShader("../resources/deferred_shading.vs", "../resources/deferred_shading.fs");
    Shader lightCubeShader("../resources/light_cube.vs", "../resources/light_cube.fs");

    lightingPassShader.use();
    lightingPassShader.setInt("gPosition", 0);
    lightingPassShader.setInt("gNormal", 1);
    lightingPassShader.setInt("gAlbedoSpec", 2);

    struct DeferredShadingScene result = {
        .gBuffer = gBuffer,
        .gPosition = gPosition,
        .gNormal = gNormal,
        .gAlbedoSpec = gAlbedoSpec,
        .backpackModel = backpackModel,
        .geometryPassShader = geometryPassShader,
        .lightingPassShader = lightingPassShader,
        .lightCubeShader = lightCubeShader};
    return result;
}

void renderDeferredShadingScene(DeferredShadingScene &scene)
{
    lightPos.x = sin(elapsedTime * 0.8f) * 1.5f;
    lightPos.z = cos(elapsedTime * 0.8f) * 1.5f;

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // geometry pass
    glBindFramebuffer(GL_FRAMEBUFFER, scene.gBuffer);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glm::mat4 projection = glm::perspective(glm::radians(fov), (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT, NEAR_PLANE, FAR_PLANE);
    glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
    scene.geometryPassShader.use();
    scene.geometryPassShader.setMat4("view", view);
    scene.geometryPassShader.setMat4("projection", projection);
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, 0.0f, 0.0f));
    model = glm::scale(model, glm::vec3(0.25f));
    scene.geometryPassShader.setMat4("model", model);
    scene.backpackModel.Draw(scene.geometryPassShader);

    // lighting pass
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    scene.lightingPassShader.use();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scene.gPosition);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, scene.gNormal);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, scene.gAlbedoSpec);
    scene.lightingPassShader.setVec3("lightPos", lightPos);
    scene.lightingPassShader.setVec3("lightDiffuse", glm::vec3(0.6f, 0.6f, 0.6f));
    scene.lightingPassShader.setVec3("viewPos", cameraPos);
    renderQuad();

    // copy depth buffer
    glBindFramebuffer(GL_READ_FRAMEBUFFER, scene.gBuffer);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0, 0, BUFFER_WIDTH, BUFFER_HEIGHT, 0, 0, BUFFER_WIDTH, BUFFER_HEIGHT, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // render point light representation;
    scene.lightCubeShader.use();
    scene.lightCubeShader.setMat4("view", view);
    scene.lightCubeShader.setMat4("projection", projection);
    scene.lightCubeShader.setVec3("lightColor", glm::vec3(1.0f));
    model = glm::mat4(1.0f);
    model = glm::translate(model, lightPos);
    model = glm::scale(model, glm::vec3(0.12f));
    scene.lightCubeShader.setMat4("model", model);
    renderCube();
}

struct DeferredShadingWithInstancingScene
{
    unsigned int amount;
    Model planet;
    Model rock;
    unsigned int gBuffer;
    unsigned int gPosition;
    unsigned int gNormal;
    unsigned int gAlbedoSpec;
    Shader planetShader;
    Shader geometryPassShader;
    Shader lightingPassShader;
};

DeferredShadingWithInstancingScene setupDeferredShadingWithInstancingScene()
{
    lightPos = glm::vec3(-1.0f, 1.0f, 0.0f);

    yaw = -69.4001;
    pitch = -13;
    cameraPos = glm::vec3(-5.16829f, 31.836f, 168.59f);
    cameraFront = glm::normalize(glm::vec3(0.342823f, -0.224951f, -0.912069f));

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    // shaders
    Shader planetShader("../resources/directional_light_only.vs", "../resources/directional_light_only.fs");
    Shader geometryPassShader("../resources/g_buffer_with_instancing.vs", "../resources/g_buffer_with_instancing.fs");
    Shader lightingPassShader("../resources/deferred_shading_directional_light_only.vs", "../resources/deferred_shading_directional_light_only.fs");
    lightingPassShader.use();
    lightingPassShader.setInt("gPosition", 0);
    lightingPassShader.setInt("gNormal", 1);
    lightingPassShader.setInt("gAlbedoSpec", 2);

    // models
    Model planet("../resources/planet/planet.obj");
    Model rock("../resources/rock/rock.obj");

    // asteroid belt
    unsigned int amount = 200000;
    glm::mat4 *modelMatrices;
    modelMatrices = new glm::mat4[amount];
    srand(glfwGetTime());
    float radius = 175.0;
    float offset = 45.0f;
    for (unsigned int i = 0; i < amount; i++)
    {
        glm::mat4 model = glm::mat4(1.0f);

        // translate
        float angle = (float)i / (float)amount * 360.0f;
        float displacement = (rand() % (int)(2 * offset * 100)) / 100.0f - offset;
        float x = sin(angle) * radius + displacement;
        displacement = (rand() % (int)(2 * offset * 100)) / 100.0f - offset;
        float y = displacement * 0.4f;
        displacement = (rand() % (int)(2 * offset * 100)) / 100.0f - offset;
        float z = cos(angle) * radius + displacement;
        model = glm::translate(model, glm::vec3(x, y, z));

        // scale
        float scale = (rand() % 20) / 100.0f + 0.05;
        model = glm::scale(model, glm::vec3(scale));

        // rotate
        float rotAngle = (rand() % 360);
        model = glm::rotate(model, rotAngle, glm::vec3(0.4f, 0.6f, 0.8f));

        modelMatrices[i] = model;
    }
    // configure instance array
    unsigned int buffer;
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, amount * sizeof(glm::mat4), &modelMatrices[0], GL_STATIC_DRAW);
    for (unsigned int i = 0; i < rock.meshes.size(); i++)
    {
        unsigned int VAO = rock.meshes[i].VAO;
        glBindVertexArray(VAO);

        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void *)0);
        glEnableVertexAttribArray(4);
        glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void *)(sizeof(glm::vec4)));
        glEnableVertexAttribArray(5);
        glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void *)(2 * sizeof(glm::vec4)));
        glEnableVertexAttribArray(6);
        glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void *)(3 * sizeof(glm::vec4)));

        glVertexAttribDivisor(3, 1);
        glVertexAttribDivisor(4, 1);
        glVertexAttribDivisor(5, 1);
        glVertexAttribDivisor(6, 1);

        glBindVertexArray(0);
    }

    // prepare gBuffer
    unsigned int gBuffer;
    glGenFramebuffers(1, &gBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, gBuffer);
    unsigned int gPosition, gNormal, gAlbedoSpec;

    // position buffer
    glGenTextures(1, &gPosition);
    glBindTexture(GL_TEXTURE_2D, gPosition);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, BUFFER_WIDTH, BUFFER_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gPosition, 0);

    // normal buffer
    glGenTextures(1, &gNormal);
    glBindTexture(GL_TEXTURE_2D, gNormal);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, BUFFER_WIDTH, BUFFER_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, gNormal, 0);

    // color + specular buffer
    glGenTextures(1, &gAlbedoSpec);
    glBindTexture(GL_TEXTURE_2D, gAlbedoSpec);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, BUFFER_WIDTH, BUFFER_HEIGHT, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, gAlbedoSpec, 0);

    // enable multiple render targets
    unsigned int attachments[3] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2};
    glDrawBuffers(3, attachments);

    // depth buffer
    unsigned int rboDepth;
    glGenRenderbuffers(1, &rboDepth);
    glBindRenderbuffer(GL_RENDERBUFFER, rboDepth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, BUFFER_WIDTH, BUFFER_HEIGHT);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rboDepth);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cout << "Framebuffer is not complete!" << std::endl;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    struct DeferredShadingWithInstancingScene scene = {
        .amount = amount,
        .planet = planet,
        .rock = rock,
        .gBuffer = gBuffer,
        .gPosition = gPosition,
        .gNormal = gNormal,
        .gAlbedoSpec = gAlbedoSpec,
        .planetShader = planetShader,
        .geometryPassShader = geometryPassShader,
        .lightingPassShader = lightingPassShader};

    return scene;
}

void renderDeferredShadingWithInstacingScene(DeferredShadingWithInstancingScene &scene)
{
    lightPos.x = sin(elapsedTime * 0.8f) * 1.5f;
    lightPos.y = cos(elapsedTime * 0.8f) * 1.5f;

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // gBuffer pass
    glBindFramebuffer(GL_FRAMEBUFFER, scene.gBuffer);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glm::mat4 projection = glm::perspective(glm::radians(fov), (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT, NEAR_PLANE, FAR_PLANE);
    glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
    scene.geometryPassShader.use();
    scene.geometryPassShader.setMat4("projection", projection);
    scene.geometryPassShader.setMat4("view", view);
    scene.geometryPassShader.setInt("texture_diffuse1", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scene.rock.textures_loaded[0].id);

    for (unsigned int i = 0; i < scene.rock.meshes.size(); i++)
    {
        glBindVertexArray(scene.rock.meshes[i].VAO);
        glDrawElementsInstanced(GL_TRIANGLES, (unsigned int)scene.rock.meshes[i].indices.size(), GL_UNSIGNED_INT, 0, scene.amount);
        glBindVertexArray(0);
    }

    // lighting pass
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    scene.lightingPassShader.use();
    scene.lightingPassShader.setVec3("viewPos", cameraPos);
    scene.lightingPassShader.setVec3("dirLight.direction", glm::vec3(-lightPos));
    scene.lightingPassShader.setVec3("dirLight.ambient", 0.1f);
    scene.lightingPassShader.setVec3("dirLight.diffuse", 0.9f);
    scene.lightingPassShader.setVec3("dirLight.specular", 0.5f);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scene.gPosition);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, scene.gNormal);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, scene.gAlbedoSpec);
    renderQuad();

    // copy depth buffer
    glBindFramebuffer(GL_READ_FRAMEBUFFER, scene.gBuffer);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0, 0, BUFFER_WIDTH, BUFFER_HEIGHT, 0, 0, BUFFER_WIDTH, BUFFER_HEIGHT, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // render planet
    scene.planetShader.use();
    scene.planetShader.setMat4("projection", projection);
    scene.planetShader.setMat4("view", view);
    scene.planetShader.setVec3("viewPos", cameraPos);
    scene.planetShader.setVec3("dirLight.direction", glm::vec3(-lightPos));
    scene.planetShader.setVec3("dirLight.ambient", 0.1f);
    scene.planetShader.setVec3("dirLight.diffuse", 0.9f);
    scene.planetShader.setVec3("dirLight.specular", 0.5f);
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, -3.0f, 0.0f));
    model = glm::scale(model, glm::vec3(4.0f, 4.0f, 4.0f));
    scene.planetShader.setMat4("model", model);
    scene.planet.Draw(scene.planetShader);
}

struct SSAOScene
{
    unsigned int gBuffer;
    unsigned int ssaoFBO;
    unsigned int ssaoBlurFBO;
    unsigned int gPosition;
    unsigned int gNormal;
    unsigned int gAlbedoSpec;
    unsigned int noiseTexture;
    unsigned int ssaoColorBuffer;
    unsigned int ssaoBlurColorBuffer;
    Shader geometryPassShader;
    Shader ssaoShader;
    Shader ssaoBlurShader;
    Shader lightingPassShader;
    Model backpackModel;
};

float ourLerp(float a, float b, float f)
{
    return a + f * (b - a);
}

SSAOScene setupSSAOScene()
{
    lightPos = glm::vec3(2.0, 4.0, -2.0);

    yaw = -215.465;
    pitch = -23.7766;
    cameraPos = glm::vec3(6.04198f, 3.48352f, -4.70943f);
    cameraFront = glm::normalize(glm::vec3(-0.745341f, -0.403171f, 0.530961f));

    glEnable(GL_DEPTH_TEST);

    Shader geometryPassShader("../resources/g_buffer_in_view_space.vs", "../resources/g_buffer_albedo_only.fs");
    Shader ssaoShader("../resources/full_screen_quad.vs", "../resources/ssao.fs");
    Shader ssaoBlurShader("../resources/full_screen_quad.vs", "../resources/ssao_blur.fs");
    Shader lightingPassShader("../resources/full_screen_quad.vs", "../resources/ssao_lighting.fs");

    Model backpackModel("../resources/backpack/backpack.obj");

    // prepare gBuffer
    unsigned int gBuffer;
    glGenFramebuffers(1, &gBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, gBuffer);
    unsigned int gPosition, gNormal, gAlbedoSpec;

    // position buffer
    glGenTextures(1, &gPosition);
    glBindTexture(GL_TEXTURE_2D, gPosition);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, BUFFER_WIDTH, BUFFER_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gPosition, 0);

    // normal buffer
    glGenTextures(1, &gNormal);
    glBindTexture(GL_TEXTURE_2D, gNormal);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, BUFFER_WIDTH, BUFFER_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, gNormal, 0);

    // color + specular buffer
    glGenTextures(1, &gAlbedoSpec);
    glBindTexture(GL_TEXTURE_2D, gAlbedoSpec);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, BUFFER_WIDTH, BUFFER_HEIGHT, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, gAlbedoSpec, 0);

    // enable multiple render targets
    unsigned int attachments[3] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2};
    glDrawBuffers(3, attachments);

    // depth buffer
    unsigned int rboDepth;
    glGenRenderbuffers(1, &rboDepth);
    glBindRenderbuffer(GL_RENDERBUFFER, rboDepth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, BUFFER_WIDTH, BUFFER_HEIGHT);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rboDepth);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cout << "gBuffer is not complete!" << std::endl;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // SSAO frambuffers
    unsigned int ssaoFBO, ssaoBlurFBO;
    unsigned int ssaoColorBuffer, ssaoBlurColorBuffer;

    glGenFramebuffers(1, &ssaoFBO);
    glGenFramebuffers(1, &ssaoBlurFBO);

    glBindFramebuffer(GL_FRAMEBUFFER, ssaoFBO);
    glGenTextures(1, &ssaoColorBuffer);
    glBindTexture(GL_TEXTURE_2D, ssaoColorBuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, BUFFER_WIDTH, BUFFER_HEIGHT, 0, GL_RED, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, ssaoColorBuffer, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cout << "SSAO Framebuffer is not complete!" << std::endl;

    glBindFramebuffer(GL_FRAMEBUFFER, ssaoBlurFBO);
    glGenTextures(1, &ssaoBlurColorBuffer);
    glBindTexture(GL_TEXTURE_2D, ssaoBlurColorBuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, BUFFER_WIDTH, BUFFER_HEIGHT, 0, GL_RED, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, ssaoBlurColorBuffer, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cout << "SSAO Blur Framebuffer is not complete!" << std::endl;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // generate sample kernel
    std::uniform_real_distribution<GLfloat> randomFloats(0.0, 1.0);
    std::default_random_engine generator;
    // std::vector<glm::vec3> ssaoKernel;
    ssaoShader.use();
    for (unsigned int i = 0; i < 64; ++i)
    {
        glm::vec3 sample(randomFloats(generator) * 2.0 - 1.0, randomFloats(generator) * 2.0 - 1.0, randomFloats(generator));
        sample = glm::normalize(sample);
        sample *= randomFloats(generator);

        float scale = float(i) / 64.0f;
        scale = ourLerp(0.1f, 1.0f, scale * scale);
        sample *= scale;
        // ssaoKernel.push_back(sample);
        ssaoShader.setVec3("samples[" + std::to_string(i) + "]", sample);
    }

    // generate noise texture
    std::vector<glm::vec3> ssaoNoise;
    for (unsigned int i = 0; i < 16; i++)
    {
        glm::vec3 noise(randomFloats(generator) * 2.0 - 1.0, randomFloats(generator) * 2.0 - 1.0, 0.0f);
        ssaoNoise.push_back(noise);
    }
    unsigned int noiseTexture;
    glGenTextures(1, &noiseTexture);
    glBindTexture(GL_TEXTURE_2D, noiseTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, 4, 4, 0, GL_RGB, GL_FLOAT, &ssaoNoise[0]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    ssaoShader.use();
    ssaoShader.setInt("gPosition", 0);
    ssaoShader.setInt("gNormal", 1);
    ssaoShader.setInt("texNoise", 2);

    ssaoBlurShader.use();
    ssaoBlurShader.setInt("ssaoInput", 0);

    lightingPassShader.use();
    lightingPassShader.setInt("gPosition", 0);
    lightingPassShader.setInt("gNormal", 1);
    lightingPassShader.setInt("gAlbedo", 2);
    lightingPassShader.setInt("ssao", 3);

    struct SSAOScene result = {
        .gBuffer = gBuffer,
        .ssaoFBO = ssaoFBO,
        .ssaoBlurFBO = ssaoBlurFBO,
        .gPosition = gPosition,
        .gNormal = gNormal,
        .gAlbedoSpec = gAlbedoSpec,
        .noiseTexture = noiseTexture,
        .ssaoColorBuffer = ssaoColorBuffer,
        .ssaoBlurColorBuffer = ssaoBlurColorBuffer,
        .geometryPassShader = geometryPassShader,
        .ssaoShader = ssaoShader,
        .ssaoBlurShader = ssaoBlurShader,
        .lightingPassShader = lightingPassShader,
        .backpackModel = backpackModel};
    return result;
}

void renderSSAOScene(SSAOScene &scene)
{
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // geometry pass
    glBindFramebuffer(GL_FRAMEBUFFER, scene.gBuffer);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glm::mat4 projection = glm::perspective(glm::radians(fov), (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT, 0.1f, 50.0f);
    glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
    scene.geometryPassShader.use();
    scene.geometryPassShader.setMat4("projection", projection);
    scene.geometryPassShader.setMat4("view", view);
    // room
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, 7.0f, 0.0f));
    model = glm::scale(model, glm::vec3(7.5f, 7.5f, 7.5f));
    scene.geometryPassShader.setMat4("model", model);
    scene.geometryPassShader.setBool("invertedNormals", 1);
    renderCube();
    scene.geometryPassShader.setBool("invertedNormals", 0);
    // backpack model
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, 0.5f, 0.0f));
    model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::scale(model, glm::vec3(1.0f));
    scene.geometryPassShader.setMat4("model", model);
    scene.backpackModel.Draw(scene.geometryPassShader);

    // generate SSAO texture
    glBindFramebuffer(GL_FRAMEBUFFER, scene.ssaoFBO);
    glClear(GL_COLOR_BUFFER_BIT);
    scene.ssaoShader.use();
    scene.ssaoShader.setMat4("projection", projection);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scene.gPosition);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, scene.gNormal);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, scene.noiseTexture);
    renderQuad();

    // blur SSAO texture to remove noise
    glBindFramebuffer(GL_FRAMEBUFFER, scene.ssaoBlurFBO);
    glClear(GL_COLOR_BUFFER_BIT);
    scene.ssaoBlurShader.use();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scene.ssaoColorBuffer);
    renderQuad();

    // lighting pass
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    scene.lightingPassShader.use();
    glm::vec3 lightPosViewSpace = glm::vec3(view * glm::vec4(lightPos, 1.0f));
    scene.lightingPassShader.setVec3("light.Position", lightPosViewSpace);
    scene.lightingPassShader.setVec3("light.Color", glm::vec3(0.2, 0.2, 0.7));
    scene.lightingPassShader.setFloat("light.Linear", 0.09f);
    scene.lightingPassShader.setFloat("light.Quadratic", 0.032f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scene.gPosition);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, scene.gNormal);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, scene.gAlbedoSpec);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, scene.ssaoBlurColorBuffer);
    renderQuad();
}

int main()
{
    // Create window
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    // glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow *window = glfwCreateWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "LearnOpenGL", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        glfwTerminate();
        return -1;
    }

    // stbi_set_flip_vertically_on_load(true);

    // int nrAttributes;
    // glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &nrAttributes);
    // std::cout << "Maximum vertex attributes: " << nrAttributes << std::endl;

    // glCullFace(GL_FRONT);
    // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

    // glEnable(GL_MULTISAMPLE);

    // Scene1 scene = setupScene1();
    // PlanetAndAsteroidsScene scene = setupPlanetAndAsteroidsScene();
    // DirectionalLightShadowsScene scene = setupDirectionalLightShadowsScene();
    // PointLightShadowsScene scene = setupPointLightShadowsScene();
    // NormalMappingScene scene = setupNormalMappingScene();
    // ParallaxMappingScene scene = setupParallaxMappingScene();
    // SingleModelScene scene = setupSingleModelScene();
    // DeferredShadingScene scene = setupDeferredShadingScene();
    // DeferredShadingWithInstancingScene scene = setupDeferredShadingWithInstancingScene();
    SSAOScene scene = setupSSAOScene();

    // Render loop
    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        frameCount++;
        if (currentFrame - lastFPSTime >= 1.0f)
        {
            std::cout << "FPS: " << frameCount << std::endl;
            frameCount = 0;
            lastFPSTime = currentFrame;
        }

        processInput(window);

        if (!isPaused)
            elapsedTime += deltaTime;

        // render scene
        // renderScene1(scene);
        // renderPlanetAndAsteroidsScene(scene);
        // renderDirectionalLightShadowsScene(scene);
        // renderPointLightShadowsScene(scene);
        // renderNormalMappingScene(scene);
        // renderParallaxMappingScene(scene);
        // renderSingleModelScene(scene);
        // renderDeferredShadingScene(scene);
        // renderDeferredShadingWithInstacingScene(scene);
        renderSSAOScene(scene);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup

    glfwTerminate();
    return 0;
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    std::cout << "set viewport to " << width << "x" << height << std::endl;
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    static bool wasSpacePressed = false;
    bool spacePressed = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
    if (spacePressed && !wasSpacePressed)
        isPaused = !isPaused;
    wasSpacePressed = spacePressed;

    static bool wasF12Pressed = false;
    bool F12Pressed = glfwGetKey(window, GLFW_KEY_F12) == GLFW_PRESS;
    if (F12Pressed && !wasF12Pressed)
        printCameraSetup();
    wasF12Pressed = F12Pressed;

    if (glfwGetKey(window, GLFW_KEY_F1) == GLFW_PRESS)
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    if (glfwGetKey(window, GLFW_KEY_F2) == GLFW_PRESS)
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    if (glfwGetKey(window, GLFW_KEY_F3) == GLFW_PRESS)
        glEnable(GL_CULL_FACE);
    if (glfwGetKey(window, GLFW_KEY_F4) == GLFW_PRESS)
        glDisable(GL_CULL_FACE);

    const float cameraSpeed = 2.5f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    {
        cameraPos += cameraSpeed * cameraFront;
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    {
        cameraPos -= cameraSpeed * cameraFront;
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    {
        cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    {
        cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
    }
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
    {
        cameraPos.y += cameraSpeed;
    }
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS)
    {
        cameraPos.y -= cameraSpeed;
    }
}

void mouse_callback(GLFWwindow *window, double xpos, double ypos)
{
    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;

    const float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f)
        pitch = 89.0f;
    if (pitch < -89.0f)
        pitch = -89.0f;

    glm::vec3 direction;
    direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    direction.y = sin(glm::radians(pitch));
    direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(direction);
}

void scroll_callback(GLFWwindow *window, double xoffset, double yoffset)
{
    fov -= (float)yoffset;
    if (fov < 1.0f)
        fov = 1.0f;
    if (fov > 45.0f)
        fov = 45.0f;
}

unsigned int loadTexture(char const *path)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data)
    {
        GLenum format;
        if (nrComponents == 1)
        {
            format = GL_RED;
        }
        else if (nrComponents == 3)
        {
            format = GL_RGB;
        }
        else if (nrComponents == 4)
        {
            format = GL_RGBA;
        }

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, format == GL_RGBA ? GL_CLAMP_TO_EDGE : GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, format == GL_RGBA ? GL_CLAMP_TO_EDGE : GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    }
    else
    {
        std::cout << "Filed to load texture from path: " << path << std::endl;
        stbi_image_free(data);
    }

    return textureID;
}

unsigned int loadTextureGammaCorrected(char const *path)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data)
    {
        GLenum dataFormat;
        GLenum internalFormat;
        if (nrComponents == 1)
        {
            internalFormat = dataFormat = GL_RED;
        }
        else if (nrComponents == 3)
        {
            internalFormat = GL_SRGB;
            dataFormat = GL_RGB;
        }
        else if (nrComponents == 4)
        {
            internalFormat = GL_SRGB_ALPHA;
            dataFormat = GL_RGBA;
        }

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, dataFormat, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    }
    else
    {
        std::cout << "Filed to load texture from path: " << path << std::endl;
        stbi_image_free(data);
    }

    return textureID;
}

unsigned int loadCubemap(vector<std::string> faces)
{
    stbi_set_flip_vertically_on_load(false);
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);

    int width, height, nrChannels;
    for (unsigned int i = 0; i < faces.size(); i++)
    {
        unsigned char *data = stbi_load(faces[i].c_str(), &width, &height, &nrChannels, 0);
        if (data)
        {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_SRGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
            stbi_image_free(data);
        }
        else
        {
            std::cout << "Failed to load cubemap face texture from " << faces[i] << std::endl;
            stbi_image_free(data);
        }
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    }

    stbi_set_flip_vertically_on_load(true);

    return textureID;
}

unsigned int cubeVAO = 0;
unsigned int cubeVBO = 0;
void renderCube()
{
    if (cubeVAO == 0)
    {
        float vertices[] = {
            // back face
            -1.0f, -1.0f, -1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, // bottom-left
            1.0f, 1.0f, -1.0f, 0.0f, 0.0f, -1.0f, 1.0f, 1.0f,   // top-right
            1.0f, -1.0f, -1.0f, 0.0f, 0.0f, -1.0f, 1.0f, 0.0f,  // bottom-right
            1.0f, 1.0f, -1.0f, 0.0f, 0.0f, -1.0f, 1.0f, 1.0f,   // top-right
            -1.0f, -1.0f, -1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, // bottom-left
            -1.0f, 1.0f, -1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f,  // top-left
            // front face
            -1.0f, -1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, // bottom-left
            1.0f, -1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f,  // bottom-right
            1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f,   // top-right
            1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f,   // top-right
            -1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f,  // top-left
            -1.0f, -1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, // bottom-left
            // left face
            -1.0f, 1.0f, 1.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f,   // top-right
            -1.0f, 1.0f, -1.0f, -1.0f, 0.0f, 0.0f, 1.0f, 1.0f,  // top-left
            -1.0f, -1.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f, // bottom-left
            -1.0f, -1.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f, // bottom-left
            -1.0f, -1.0f, 1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f,  // bottom-right
            -1.0f, 1.0f, 1.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f,   // top-right
            // right face
            1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f,   // top-left
            1.0f, -1.0f, -1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, // bottom-right
            1.0f, 1.0f, -1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f,  // top-right
            1.0f, -1.0f, -1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, // bottom-right
            1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f,   // top-left
            1.0f, -1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,  // bottom-left
            // bottom face
            -1.0f, -1.0f, -1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f, // top-right
            1.0f, -1.0f, -1.0f, 0.0f, -1.0f, 0.0f, 1.0f, 1.0f,  // top-left
            1.0f, -1.0f, 1.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f,   // bottom-left
            1.0f, -1.0f, 1.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f,   // bottom-left
            -1.0f, -1.0f, 1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f,  // bottom-right
            -1.0f, -1.0f, -1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f, // top-right
            // top face
            -1.0f, 1.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, // top-left
            1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f,   // bottom-right
            1.0f, 1.0f, -1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f,  // top-right
            1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f,   // bottom-right
            -1.0f, 1.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, // top-left
            -1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f   // bottom-left
        };
        glGenVertexArrays(1, &cubeVAO);
        glGenBuffers(1, &cubeVBO);
        glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        glBindVertexArray(cubeVAO);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(6 * sizeof(float)));

        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);
    }
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);
}

unsigned int skyboxVAO = 0;
unsigned int skyboxVBO = 0;
void renderSkybox()
{
    if (skyboxVAO == 0)
    {
        float skyboxVertices[] = {
            // positions
            -1.0f, 1.0f, -1.0f,
            -1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,
            1.0f, 1.0f, -1.0f,
            -1.0f, 1.0f, -1.0f,

            -1.0f, -1.0f, 1.0f,
            -1.0f, -1.0f, -1.0f,
            -1.0f, 1.0f, -1.0f,
            -1.0f, 1.0f, -1.0f,
            -1.0f, 1.0f, 1.0f,
            -1.0f, -1.0f, 1.0f,

            1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, 1.0f,
            1.0f, 1.0f, 1.0f,
            1.0f, 1.0f, 1.0f,
            1.0f, 1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,

            -1.0f, -1.0f, 1.0f,
            -1.0f, 1.0f, 1.0f,
            1.0f, 1.0f, 1.0f,
            1.0f, 1.0f, 1.0f,
            1.0f, -1.0f, 1.0f,
            -1.0f, -1.0f, 1.0f,

            -1.0f, 1.0f, -1.0f,
            1.0f, 1.0f, -1.0f,
            1.0f, 1.0f, 1.0f,
            1.0f, 1.0f, 1.0f,
            -1.0f, 1.0f, 1.0f,
            -1.0f, 1.0f, -1.0f,

            -1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f, 1.0f,
            1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f, 1.0f,
            1.0f, -1.0f, 1.0f};

        glGenVertexArrays(1, &skyboxVAO);
        glGenBuffers(1, &skyboxVBO);
        glBindVertexArray(skyboxVAO);
        glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);

        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);
    }
    glBindVertexArray(skyboxVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);
}

unsigned int planeVAO = 0;
unsigned int planeVBO = 0;
void renderPlane()
{
    if (planeVAO == 0)
    {
        float planeVertices[] = {
            // positions            // normals         // texcoords
            25.0f, -0.5f, 25.0f, 0.0f, 1.0f, 0.0f, 25.0f, 0.0f,
            -25.0f, -0.5f, 25.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
            -25.0f, -0.5f, -25.0f, 0.0f, 1.0f, 0.0f, 0.0f, 25.0f,

            25.0f, -0.5f, 25.0f, 0.0f, 1.0f, 0.0f, 25.0f, 0.0f,
            -25.0f, -0.5f, -25.0f, 0.0f, 1.0f, 0.0f, 0.0f, 25.0f,
            25.0f, -0.5f, -25.0f, 0.0f, 1.0f, 0.0f, 25.0f, 25.0f};
        glGenVertexArrays(1, &planeVAO);
        glGenBuffers(1, &planeVBO);
        glBindVertexArray(planeVAO);
        glBindBuffer(GL_ARRAY_BUFFER, planeVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(planeVertices), planeVertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(6 * sizeof(float)));
        glBindVertexArray(0);
    }
    glBindVertexArray(planeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

unsigned int quadVAO = 0;
unsigned int quadVBO;
void renderQuad()
{
    if (quadVAO == 0)
    {
        float quadVertices[] = {
            // positions        // texture Coords
            -1.0f,
            1.0f,
            0.0f,
            0.0f,
            1.0f,
            -1.0f,
            -1.0f,
            0.0f,
            0.0f,
            0.0f,
            1.0f,
            1.0f,
            0.0f,
            1.0f,
            1.0f,
            1.0f,
            -1.0f,
            0.0f,
            1.0f,
            0.0f,
        };
        glGenVertexArrays(1, &quadVAO);
        glGenBuffers(1, &quadVBO);
        glBindVertexArray(quadVAO);
        glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)(3 * sizeof(float)));
    }
    glBindVertexArray(quadVAO);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindVertexArray(0);
}

unsigned int quadWithTangentsVAO;
unsigned int quadWithTangentsVBO;
void renderQuadWithTangents()
{
    if (quadWithTangentsVAO == 0)
    {
        // positions
        glm::vec3 pos1(-1.0f, 1.0f, 0.0f);
        glm::vec3 pos2(-1.0f, -1.0f, 0.0f);
        glm::vec3 pos3(1.0f, -1.0f, 0.0f);
        glm::vec3 pos4(1.0f, 1.0f, 0.0f);
        // texture coordinates
        glm::vec2 uv1(0.0f, 1.0f);
        glm::vec2 uv2(0.0f, 0.0f);
        glm::vec2 uv3(1.0f, 0.0f);
        glm::vec2 uv4(1.0f, 1.0f);
        // normal vector
        glm::vec3 nm(0.0f, 0.0f, 1.0f);

        // calculate tangent/bitangent
        glm::vec3 tangent1, bitangent1;
        glm::vec3 tangent2, bitangent2;

        // triangle 1
        glm::vec3 edge1 = pos2 - pos1;
        glm::vec3 edge2 = pos3 - pos1;
        glm::vec2 deltaUV1 = uv2 - uv1;
        glm::vec2 deltaUV2 = uv3 - uv1;

        float f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);

        tangent1.x = f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x);
        tangent1.y = f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y);
        tangent1.z = f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z);

        bitangent1.x = f * (-deltaUV2.x * edge1.x + deltaUV1.x * edge2.x);
        bitangent1.y = f * (-deltaUV2.x * edge1.y + deltaUV1.x * edge2.y);
        bitangent1.z = f * (-deltaUV2.x * edge1.z + deltaUV1.x * edge2.z);

        // triangle 2
        edge1 = pos3 - pos1;
        edge2 = pos4 - pos1;
        deltaUV1 = uv3 - uv1;
        deltaUV2 = uv4 - uv1;

        f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);

        tangent2.x = f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x);
        tangent2.y = f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y);
        tangent2.z = f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z);

        bitangent2.x = f * (-deltaUV2.x * edge1.x + deltaUV1.x * edge2.x);
        bitangent2.y = f * (-deltaUV2.x * edge1.y + deltaUV1.x * edge2.y);
        bitangent2.z = f * (-deltaUV2.x * edge1.z + deltaUV1.x * edge2.z);

        // setup buffers
        float quadVertices[] = {
            pos1.x, pos1.y, pos1.z, nm.x, nm.y, nm.z, uv1.x, uv1.y, tangent1.x, tangent1.y, tangent1.z, bitangent1.x, bitangent1.y, bitangent1.z,
            pos2.x, pos2.y, pos2.z, nm.x, nm.y, nm.z, uv2.x, uv2.y, tangent1.x, tangent1.y, tangent1.z, bitangent1.x, bitangent1.y, bitangent1.z,
            pos3.x, pos3.y, pos3.z, nm.x, nm.y, nm.z, uv3.x, uv3.y, tangent1.x, tangent1.y, tangent1.z, bitangent1.x, bitangent1.y, bitangent1.z,

            pos1.x, pos1.y, pos1.z, nm.x, nm.y, nm.z, uv1.x, uv1.y, tangent2.x, tangent2.y, tangent2.z, bitangent2.x, bitangent2.y, bitangent2.z,
            pos3.x, pos3.y, pos3.z, nm.x, nm.y, nm.z, uv3.x, uv3.y, tangent2.x, tangent2.y, tangent2.z, bitangent2.x, bitangent2.y, bitangent2.z,
            pos4.x, pos4.y, pos4.z, nm.x, nm.y, nm.z, uv4.x, uv4.y, tangent2.x, tangent2.y, tangent2.z, bitangent2.x, bitangent2.y, bitangent2.z};

        glGenVertexArrays(1, &quadWithTangentsVAO);
        glGenBuffers(1, &quadWithTangentsVBO);
        glBindVertexArray(quadWithTangentsVAO);
        glBindBuffer(GL_ARRAY_BUFFER, quadWithTangentsVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void *)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void *)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void *)(6 * sizeof(float)));
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void *)(8 * sizeof(float)));
        glEnableVertexAttribArray(4);
        glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void *)(11 * sizeof(float)));
    }
    glBindVertexArray(quadWithTangentsVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

void printCameraSetup()
{
    std::cout << "yaw = " << yaw << ";" << std::endl;
    std::cout << "pitch = " << pitch << ";" << std::endl;
    std::cout << "cameraPos = glm::vec3(" << cameraPos.x << "f, " << cameraPos.y << "f, " << cameraPos.z << "f);" << std::endl;
    std::cout << "cameraFront = glm::normalize(glm::vec3(" << cameraFront.x << "f, " << cameraFront.y << "f, " << cameraFront.z << "f));" << std::endl;
}