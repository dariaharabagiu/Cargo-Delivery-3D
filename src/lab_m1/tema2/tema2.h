#pragma once

#include "components/simple_scene.h"
#include "lab_m1/lab5/lab_camera.h"
#include "lab_m1/tema2/track.h"
#include "lab_m1/tema2/train.h"
#include "components/text_renderer.h"


namespace m1
{
    class Tema2 : public gfxc::SimpleScene
    {
    public:
        Tema2();
        ~Tema2();

        void Init() override;

    private:
        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;

        void RenderMesh(Mesh* mesh, Shader* shader, const glm::mat4& modelMatrix, const glm::vec3& color);

        void RenderMeshUI(Mesh* mesh, Shader* shader, const glm::mat4& modelMatrix, const glm::vec3& color);

        void RenderLocomotive(const glm::vec3& position, const glm::vec3& direction);
        void RenderWagon(const glm::vec3& position, const glm::vec3& direction);
        void RenderWheel(const glm::vec3& position, const glm::vec3& axis, float radius);

        void OnInputUpdate(float deltaTime, int mods) override;
        void OnKeyPress(int key, int mods) override;
        void OnKeyRelease(int key, int mods) override;
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) override;
        void OnWindowResize(int width, int height) override;

        void ResetRound();

    protected:
        implemented::Camera* camera;
        glm::mat4 projectionMatrix;
        bool renderCameraTarget;

        glm::mat4 uiProjection;

        Track* map;

        Train* train;

        // Culori pentru componente tren
        glm::vec3 colorLocomotive;
        glm::vec3 colorWagon;
        glm::vec3 colorWheel;

        gfxc::TextRenderer* textRenderer;
        bool timerStarted = false; // Timpul porneste doar dupa Space
        float gameTimer = 60.0f;

        float currentMaxTimer = 60.0f;

        bool allResourcesCollected = false;

        bool gameOver = false;
        std::vector<glm::vec3> requiredResources; // Culorile celor 5 resurse random

        // Matrice pentru UI
        glm::mat4 visMatrix;

        float currentFontSize = 24.0f;
        bool topDownView = false;
    };
}   // namespace m1
