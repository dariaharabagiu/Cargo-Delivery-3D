#include "lab_m1/tema2/tema2.h"

#include <vector>
#include <string>
#include <iostream>
#include <cmath>

using namespace std;
using namespace m1;

Tema2::Tema2()
{
}

Tema2::~Tema2()
{
}

void Tema2::Init()
{
    camera = new implemented::Camera();

    glm::ivec2 resolution = window->GetResolution();
    textRenderer = new gfxc::TextRenderer(window->props.selfDir, resolution.x, resolution.y);

    std::string fontPath = PATH_JOIN(window->props.selfDir, "assets", "fonts", "Hack-Bold.ttf");
    textRenderer->Load(fontPath, 24);

    {
        Mesh* mesh = new Mesh("box");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "box.obj");
        meshes[mesh->GetMeshID()] = mesh;
    }

    {
        Mesh* mesh = new Mesh("sphere");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "sphere.obj");
        meshes[mesh->GetMeshID()] = mesh;
    }

    {
        vector<VertexFormat> vertices = {
            VertexFormat(glm::vec3(-0.5f, 0,  0.5f), glm::vec3(1, 1, 0)), 
            VertexFormat(glm::vec3(0.5f, 0,  0.5f), glm::vec3(1, 1, 0)),
            VertexFormat(glm::vec3(0.5f, 0, -0.5f), glm::vec3(1, 1, 0)),
            VertexFormat(glm::vec3(-0.5f, 0, -0.5f), glm::vec3(1, 1, 0)),
            VertexFormat(glm::vec3(0,    1,  0),    glm::vec3(1, 1, 0))
        };

        vector<unsigned int> indices = {
            0, 1, 2,   0, 2, 3,
            0, 1, 4,   1, 2, 4,
            2, 3, 4,   3, 0, 4
        };

        Mesh* pyramid = new Mesh("pyramid");
        pyramid->InitFromData(vertices, indices);
        meshes[pyramid->GetMeshID()] = pyramid;
    }

    // Incarcarea shader-ului personalizat care gestioneaza culorile si iluminarea
    {
        Shader* shader = new Shader("ColorShader");
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "tema2", "shaders", "ColorShader.VS.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "tema2", "shaders", "ColorShader.FS.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    projectionMatrix = glm::perspective(RADIANS(60), window->props.aspectRatio, 1.0f, 500.0f);

    map = new Track();
    map->CreateTerrain(200, 100);
    
    train = new Train(1, map);

    // Culori pentru componentele trenului
    colorLocomotive = glm::vec3(0.4f, 0.8f, 0.2f);
    colorWagon = glm::vec3(0.4f, 0.8f, 0.2f);
    colorWheel = glm::vec3(0.8f, 0.2f, 0.2f);

    // Pozitionarea initiala a camerei in spatele trenului
    if (train) {
        float distanceBehind = 15.0f;
        float heightAbove = 10.0f;

        glm::vec3 cameraPos = train->position - (train->direction * distanceBehind) + glm::vec3(0, heightAbove, 0);
        glm::vec3 lookAtTarget = train->position + (train->direction * 5.0f);

        camera->Set(cameraPos, lookAtTarget, glm::vec3(0, 1, 0));
    }

    for (int i = 0; i < 5; i++) {
        int r = rand() % 3;
        if (r == 0) requiredResources.push_back(glm::vec3(1.0f, 0.5f, 0.2f)); // Portocaliu
        else if (r == 1) requiredResources.push_back(glm::vec3(0.6f, 0.2f, 0.8f)); // Mov
        else requiredResources.push_back(glm::vec3(1.0f, 0.9f, 0.1f)); // Galben
    }
}

void Tema2::FrameStart()
{
    if (!gameOver) {
        glClearColor(0.5f, 0.8f, 0.9f, 1); // Culoarea cerului
    }
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    glm::ivec2 resolution = window->GetResolution();
    glViewport(0, 0, resolution.x, resolution.y);
}

void Tema2::Update(float deltaTimeSeconds) {
    // Gestionare ecran de Game Over
    if (gameOver) {
        glClearColor(0.2f, 0.0f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::ivec2 resolution = window->GetResolution();

        std::string line1 = "GAME OVER!";
        std::string line2 = "Press Space to Start New Game!";

        float fontSize = 24.0f;
        float scale1 = 5.0f;
        float scale2 = 1.0f;

        float width1 = line1.length() * currentFontSize * scale1 * 0.55f;
        float width2 = line2.length() * currentFontSize * scale2 * 0.55f;

        float x1 = (resolution.x - width1) / 2.0f;
        float x2 = (resolution.x - width2) / 2.0f;

        float y1 = resolution.y / 2.5f;
        float y2 = y1 + (currentFontSize * scale1) * 2.0f;

        textRenderer->RenderText(line1, x1, y1, scale1, glm::vec3(1, 0.9f, 0.1f));
        textRenderer->RenderText(line2, x2, y2, scale2, glm::vec3(0.8f, 0.8f, 0.8f));

        return;
    }

    if (!gameOver) {
        // Logica de timer: scade doar daca trenul a pornit
        if (timerStarted) {
            gameTimer -= deltaTimeSeconds;
            if (gameTimer <= 0) {
                gameOver = true;
                gameTimer = 0;
                std::cout << "GAME OVER! Timpul a expirat!" << std::endl;
            }
        }

        if (train) {
            train->Update(deltaTimeSeconds);
        }

        // Logica de livrare resurse: verifica distanta fata de gari si ordinea culorilor
        if (train && !gameOver) {
            for (const auto& st : map->stations) {
                float dist = glm::distance(train->position, st.position);

                // Colectare din gari colorate
                if (!requiredResources.empty() && st.resourceType != "central") {
                    if (dist < 20.0f && glm::distance(st.color, requiredResources[0]) < 0.2f) {
                        requiredResources.erase(requiredResources.begin());
                        if (requiredResources.empty()) {
                            allResourcesCollected = true;
                        }
                        break;
                    }
                }
                // Finalizare runda la Gara Centrala
                else if (requiredResources.empty() && st.resourceType == "central") {
                    if (dist < 30.0f) {
                        currentMaxTimer -= 5.0f; // Scadem 5 secunde
                        if (currentMaxTimer < 30.0f) {
                            currentMaxTimer = 30.0f; // Limita minima este 30 secunde
                        }

                        gameTimer = currentMaxTimer; // Noua runda incepe cu timpul redus
               
                        for (int i = 0; i < 5; i++) {
                            int r = rand() % 3;
                            if (r == 0) requiredResources.push_back(glm::vec3(0.6f, 0.2f, 0.8f)); // Mov
                            else if (r == 1) requiredResources.push_back(glm::vec3(1.0f, 0.9f, 0.1f)); // Galben
                            else requiredResources.push_back(glm::vec3(1.0f, 0.5f, 0.2f)); // Portocaliu
                        }

                        // Oprim trenul pânã la urmãtorul Space
                        train->isMoving = false;
                        timerStarted = false;

                        ResetRound();

                        break;
                    }
                }
            }
        }

        // 1. Randare Teren: tile-uri scalate pentru a forma o suprafata continua
        for (const auto& tile : map->tiles) {
            glm::mat4 modelMatrix = glm::mat4(1);
            modelMatrix = glm::translate(modelMatrix, tile.position);
            modelMatrix = glm::scale(modelMatrix, glm::vec3(5.52f, 0.01f, 5.52f));
            RenderMesh(meshes["box"], shaders["ColorShader"], modelMatrix, tile.color);
        }
        // 2. Randam Sinele
        for (const auto& seg : map->railSegments) {
            glm::vec3 direction = glm::normalize(seg.endNode - seg.startNode);
            bool isHorizontal = (std::abs(direction.x) > std::abs(direction.z));
            glm::vec3 right;
            if (isHorizontal) {
                right = glm::vec3(0, 0, 1);
            }
            else {
                right = glm::vec3(1, 0, 0);
            }

            for (size_t i = 0; i < seg.railTiles.size(); i++) {
                const auto& rail = seg.railTiles[i];

                if (rail.type == "normal") {                    
                    for (int k = 0; k < 4; k++) {
                        glm::mat4 modelMatrix = glm::mat4(1);
                        float offset = -0.375f + (k * 0.25f);
                        glm::vec3 piecePos = rail.position;

                        if (isHorizontal) piecePos.x += offset;
                        else piecePos.z += offset;

                        modelMatrix = glm::translate(modelMatrix, piecePos);

                        glm::vec3 color = (k % 2 == 0) ? glm::vec3(0.05f) : glm::vec3(0.2f);

                        float railWidth = 2.0f;
                        float scaleX = isHorizontal ? 0.25f : railWidth;
                        float scaleZ = isHorizontal ? railWidth : 0.25f;
                        modelMatrix = glm::scale(modelMatrix, glm::vec3(scaleX, 0.05f, scaleZ));

                        RenderMesh(meshes["box"], shaders["ColorShader"], modelMatrix, glm::vec3(0, 0, 0));
                    }
                }
                else if (rail.type == "bridge") {                    
                    for (int k = 0; k < 4; k++) {
                        glm::mat4 modelMatrix = glm::mat4(1);
                        
                        float lateralOffset = -1.5f + (k * 1.0f); // -1.5, -0.5, 0.5, 1.5
                        glm::vec3 piecePos = rail.position;

                        // Aplicam offset-ul perpendicular
                        piecePos += right * lateralOffset;

                        modelMatrix = glm::translate(modelMatrix, piecePos);

                        // Culori alternante pentru scanduri
                        glm::vec3 color1 = glm::vec3(0.6f, 0.4f, 0.2f); 
                        glm::vec3 color2 = glm::vec3(0.8f, 0.6f, 0.3f); 
                        glm::vec3 color = (k % 2 == 0) ? color1 : color2;

                        
                        if (isHorizontal) {
                            // Merge pe X: scandura e lunga pe X, ingusta pe Z
                            modelMatrix = glm::scale(modelMatrix, glm::vec3(4.0f, 0.25f, 1.1f));
                        }
                        else {
                            // Merge pe Z: scadura e lunga pe Z, ingusta pe X
                            modelMatrix = glm::scale(modelMatrix, glm::vec3(1.1f, 0.25f, 4.0f));
                        }

                        RenderMesh(meshes["box"], shaders["ColorShader"], modelMatrix, color);
                    }
                }
                else if (rail.type == "tunnel") {                    
                    for (int k = 0; k < 4; k++) {
                        glm::mat4 modelMatrix = glm::mat4(1);

                        float longitudinalOffset = -0.3f + (k * 0.2f); // -0.3, -0.1, 0.1, 0.3
                        glm::vec3 piecePos = rail.position;

                        // Aplicam offset pe directia de mers
                        if (isHorizontal) {
                            piecePos.x += longitudinalOffset;
                        }
                        else {
                            piecePos.z += longitudinalOffset;
                        }

                        modelMatrix = glm::translate(modelMatrix, piecePos);
                    
                        glm::vec3 color1 = glm::vec3(0.3f, 0.3f, 0.3f); // Gri închis
                        glm::vec3 color2 = glm::vec3(0.5f, 0.5f, 0.5f); // Gri deschis
                        glm::vec3 color = (k % 2 == 0) ? color1 : color2;
                   
                        if (isHorizontal) {
                            modelMatrix = glm::scale(modelMatrix, glm::vec3(0.15f, 0.5f, 2.5f));
                        }
                        else {
                            modelMatrix = glm::scale(modelMatrix, glm::vec3(2.5f, 0.5f, 0.15f));
                        }

                        RenderMesh(meshes["box"], shaders["ColorShader"], modelMatrix, color);
                    }
                }
            }
        }

        // 4. Randare Gari: cu efect vizual de urgenta pentru gara centrala
        for (const auto& st : map->stations) {
            glm::mat4 modelMatrix = glm::mat4(1);
            modelMatrix = glm::translate(modelMatrix, st.position);
            modelMatrix = glm::scale(modelMatrix, st.scale);

            // Activam shader-ul
            Shader* shader = shaders["ColorShader"];
            shader->Use();

            // Trimitem matricile
            glUniformMatrix4fv(shader->loc_view_matrix, 1, GL_FALSE, glm::value_ptr(camera->GetViewMatrix()));
            glUniformMatrix4fv(shader->loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(projectionMatrix));
            glUniformMatrix4fv(shader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(modelMatrix));

            // Trimitem culoarea de bazã
            int loc_color = glGetUniformLocation(shader->program, "object_color");
            glUniform3fv(loc_color, 1, glm::value_ptr(st.color));

            // Setam uniform-urile pentru shader
            int loc_is_central = glGetUniformLocation(shader->program, "is_central_station");
            int loc_time_factor = glGetUniformLocation(shader->program, "time_factor");

            // Daca statia curenta este Gara Centrala, activam efectul vizual bazat pe timp
            if (st.resourceType == "central") {
                // Notificam shader-ul ca randam gara centrala
                glUniform1i(loc_is_central, 1);

                // Calculam factorul de interpolare: 0.0 (start) -> 1.0 (final runda)
                float factor = 1.0f - (gameTimer / 60.0f);
                factor = glm::clamp(factor, 0.0f, 1.0f);
                glUniform1f(loc_time_factor, factor);
            }
            else {
                // Pentru statiile obisnuite, dezactivam efectul de inrosire
                glUniform1i(loc_is_central, 0);
                glUniform1f(loc_time_factor, 0.0f);
            }

            // Desenarea efectiva a modelului 3D asociat garii (box, sphere sau pyramid)
            meshes[st.meshName]->Render();
        }

        // Gestionarea Trenului si a Camerei
        if (train) {
            // Randarea locomotivei folosind pozitia si directia actualizate in Train::Update
            RenderLocomotive(train->position, train->direction);

            // Calcularea pozitiei vagonului: plasat in spatele locomotivei pe axa directiei de mers
            float wagonGap = 4.0f;
            glm::vec3 wagonPos = train->position - (train->direction * wagonGap);
    
            RenderWagon(wagonPos, train->direction);

            if (!topDownView) {
                // Configurarea camerei pentru a urmari trenul de la o distanta si inaltime fixa
                float distanceBehind = 15.0f; // Distanta pe orizontala fata de tren
                float heightAbove = 10.0f;    // Inaltimea deasupra planului sinei

                // Calcularea noii pozitii a camerei prin vectorul de directie inversat
                glm::vec3 cameraPos = train->position - (train->direction * distanceBehind) + glm::vec3(0, heightAbove, 0);

                // Stabilirea punctului catre care priveste camera
                glm::vec3 lookAtTarget = train->position + (train->direction * 5.0f);

                // Actualizarea matricei de vizualizare a camerei
                camera->Set(cameraPos, lookAtTarget, glm::vec3(0, 1, 0));
            }
        }
    }
    
    // Curatam buffer-ul de adancime pentru a ne asigura ca UI-ul este desenat peste scena 3D
    glClear(GL_DEPTH_BUFFER_BIT);

    glm::ivec2 resolution = window->GetResolution();

    // Formatarea timpului ramas sub forma MM:SS
    int minutes = static_cast<int>(gameTimer) / 60;
    int seconds = static_cast<int>(gameTimer) % 60;
    std::string timeText = "Time left: 0" + std::to_string(minutes) + ":" +
        (seconds < 10 ? "0" : "") + std::to_string(seconds);

    float textPosX = resolution.x * 0.07f;
    float textPosY = resolution.y - (resolution.y * 0.18f);
    textRenderer->RenderText(timeText, textPosX, textPosY, 1.0f, glm::vec3(1, 1, 1));

    // Configurarea proiectiei ortografice (0-100 unitati) pentru elementele de UI 2D
    uiProjection = glm::ortho(0.0f, 100.0f, 0.0f, 100.0f, -1.0f, 1.0f);

    // Randam fundalul pentru bara de resurse 
    glm::mat4 modelMatrix = glm::mat4(1);
    modelMatrix = glm::translate(modelMatrix, glm::vec3(15, 10, 0));
    modelMatrix = glm::scale(modelMatrix, glm::vec3(25, 5, 1));
    RenderMeshUI(meshes["box"], shaders["ColorShader"], modelMatrix, glm::vec3(100.0f, 90.0f, 90.0f));

    // Randarea listei de forme geometrice care reprezinta resursele ce trebuie colectate
    for (int i = 0; i < requiredResources.size(); i++) {
        glm::mat4 modelMatrix = glm::mat4(1);
        float posX = 5.0f + (i * 5.0f);
        float posY = 10.0f;
        float verticalOffset = 0.0f;
        std::string meshName = "";

        glm::vec3 resColor = requiredResources[i];

        // Maparea culorilor resurselor catre formele geometrice corespunzatoare gariilor
        if (glm::distance(resColor, glm::vec3(0.6f, 0.2f, 0.8f)) < 0.1f) {
            meshName = "sphere"; // Mov -> Cerc
        }
        else if (glm::distance(resColor, glm::vec3(1.0f, 0.9f, 0.1f)) < 0.1f) {
            meshName = "pyramid"; // Galben -> Triunghi
            verticalOffset = -1.0f; // Ajustare vizuala pentru centrul piramidei
        }
        else if (glm::distance(resColor, glm::vec3(1.0f, 0.5f, 0.2f)) < 0.1f) {
            meshName = "box"; // Portocaliu -> Pãtrat
        }

        if (meshName != "") {
            modelMatrix = glm::translate(modelMatrix, glm::vec3(posX, posY + verticalOffset, 0.1f));
            modelMatrix = glm::scale(modelMatrix, glm::vec3(2, 2, 0.01f));
            RenderMeshUI(meshes[meshName], shaders["ColorShader"], modelMatrix, resColor);
        }
    }

}

void Tema2::ResetRound() {
    gameTimer = currentMaxTimer;
    allResourcesCollected = false;

    requiredResources.clear();
    for (int i = 0; i < 5; i++) {
        int r = rand() % 3;
        if (r == 0) requiredResources.push_back(glm::vec3(0.6f, 0.2f, 0.8f)); // Mov
        else if (r == 1) requiredResources.push_back(glm::vec3(1.0f, 0.9f, 0.1f)); // Galben
        else requiredResources.push_back(glm::vec3(1.0f, 0.5f, 0.2f)); // Portocaliu
    }
}

void Tema2::RenderMeshUI(Mesh* mesh, Shader* shader, const glm::mat4& modelMatrix, const glm::vec3& color)
{
    if (!mesh || !shader || !shader->program)
        return;

    shader->Use();

    // Dezactivam Depth Test pentru a forta desenarea UI-ului peste orice obiect 3D existent
    glDisable(GL_DEPTH_TEST);

    // Trimitem proiec?ia ortograficã. View matrix este identitate (mat4(1)) deoarece elementele de UI sunt statice fata de camera
    glUniformMatrix4fv(shader->loc_view_matrix, 1, GL_FALSE, glm::value_ptr(glm::mat4(1)));
    glUniformMatrix4fv(shader->loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(uiProjection));
    glUniformMatrix4fv(shader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(modelMatrix));

    // Trimitem culoarea
    int loc_color = glGetUniformLocation(shader->program, "object_color");
    glUniform3fv(loc_color, 1, glm::value_ptr(color));

    mesh->Render();

    // Reactivam Depth Test pentru a nu afecta randarea scenelor 3D viitoare
    glEnable(GL_DEPTH_TEST);
}

void Tema2::FrameEnd()
{
}

void Tema2::RenderMesh(Mesh* mesh, Shader* shader, const glm::mat4& modelMatrix, const glm::vec3& color)
{
    if (!mesh || !shader || !shader->program)
        return;

    shader->Use();

    // Transmitem matricile standard de transformare:
    glUniformMatrix4fv(shader->loc_view_matrix, 1, GL_FALSE, glm::value_ptr(camera->GetViewMatrix()));
    glUniformMatrix4fv(shader->loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(projectionMatrix));
    glUniformMatrix4fv(shader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(modelMatrix));

    // Trimitem culoarea
    int loc_color = glGetUniformLocation(shader->program, "object_color");
    if (loc_color != -1) {
        glUniform3fv(loc_color, 1, glm::value_ptr(color));
    }

    // Resetam variabilele uniform specifice garii centrale pentru a evita colorarea eronata a altor obiecte (tren, sine, teren)
    int loc_is_central = glGetUniformLocation(shader->program, "is_central_station");
    if (loc_is_central != -1) {
        glUniform1i(loc_is_central, 0);
    }

    int loc_time_factor = glGetUniformLocation(shader->program, "time_factor");
    if (loc_time_factor != -1) {
        glUniform1f(loc_time_factor, 0.0f);
    }

    mesh->Render();
}

void Tema2::RenderWheel(const glm::vec3& position, const glm::vec3& axis, float radius) {
    glm::mat4 modelMatrix = glm::mat4(1);
    modelMatrix = glm::translate(modelMatrix, position);

    // Rotim roata pentru a fi perpendiculara pe directia de mers a trenului
    modelMatrix = glm::rotate(modelMatrix, glm::radians(90.0f), glm::vec3(0, 0, 1));
    modelMatrix = glm::scale(modelMatrix, glm::vec3(radius * 0.3f, radius, radius));

    RenderMesh(meshes["sphere"], shaders["ColorShader"], modelMatrix, colorWheel);
}

void Tema2::RenderLocomotive(const glm::vec3& position, const glm::vec3& direction) {
    // Calculam unghiul de rotatie pe baza vectorului de directie al trenului
    float angle = atan2(direction.x, direction.z);
    glm::vec3 right = glm::normalize(glm::cross(direction, glm::vec3(0, 1, 0)));

    // 1. BAZA LOCOMOTIVEI (verde)
    {
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, position + glm::vec3(0, 1.2f, 0));
        modelMatrix = glm::rotate(modelMatrix, angle, glm::vec3(0, 1, 0));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(2.0f, 0.8f, 4.0f));
        glm::vec3 baseColor = glm::vec3(0.4f, 0.8f, 0.2f); // Verde
        RenderMesh(meshes["box"], shaders["ColorShader"], modelMatrix, baseColor);
    }

    // 2. MOTORUL (albastru -cilindru orizontal) 
    {
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, position + glm::vec3(0, 2.0f, 0) + direction * 0.5f);
        modelMatrix = glm::rotate(modelMatrix, angle, glm::vec3(0, 1, 0));
        modelMatrix = glm::rotate(modelMatrix, glm::radians(90.0f), glm::vec3(1, 0, 0));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(1.0f, 1.5f, 1.0f));
        glm::vec3 motorColor = glm::vec3(0.2f, 0.4f, 0.9f); 
        RenderMesh(meshes["sphere"], shaders["ColorShader"], modelMatrix, motorColor);
    }

    // 3. CABINA (verde - plasata in spate fata de motor)
    {
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, position + glm::vec3(0, 2.5f, 0) - direction * 1.0f);
        modelMatrix = glm::rotate(modelMatrix, angle, glm::vec3(0, 1, 0));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(1.8f, 1.5f, 1.5f));
        glm::vec3 cabinColor = glm::vec3(0.4f, 0.8f, 0.2f);
        RenderMesh(meshes["box"], shaders["ColorShader"], modelMatrix, cabinColor);
    }

    // 4. BANDA GALBENA
    {
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, position + glm::vec3(0, 2.2f, 0) - direction * 1.0f);
        modelMatrix = glm::rotate(modelMatrix, angle, glm::vec3(0, 1, 0));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(1.85f, 0.3f, 1.55f));
        glm::vec3 bandColor = glm::vec3(1.0f, 0.9f, 0.2f);
        RenderMesh(meshes["box"], shaders["ColorShader"], modelMatrix, bandColor);
    }

    // 5. ROTILE SI AXELE (pozitionate simetric fata de axa centrala a locomotivei)
    float wheelRadius = 0.5f;
    float wheelY = 0.5f; // Inaltimea rotilor
    // Roti stanga
    RenderWheel(position + right * 1.3f + direction * 1.5f + glm::vec3(0, wheelY, 0), glm::vec3(1, 0, 0), wheelRadius);
    RenderWheel(position + right * 1.3f + glm::vec3(0, wheelY, 0), glm::vec3(1, 0, 0), wheelRadius);
    RenderWheel(position + right * 1.3f - direction * 1.5f + glm::vec3(0, wheelY, 0), glm::vec3(1, 0, 0), wheelRadius);
    // Roti dreapta
    RenderWheel(position - right * 1.3f + direction * 1.5f + glm::vec3(0, wheelY, 0), glm::vec3(1, 0, 0), wheelRadius);
    RenderWheel(position - right * 1.3f + glm::vec3(0, wheelY, 0), glm::vec3(1, 0, 0), wheelRadius);
    RenderWheel(position - right * 1.3f - direction * 1.5f + glm::vec3(0, wheelY, 0), glm::vec3(1, 0, 0), wheelRadius);

    // Axele locomotivei (bare galbene intre roti)
    {
        // Ax fata
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, position + direction * 1.5f + glm::vec3(0, wheelY, 0));
        modelMatrix = glm::rotate(modelMatrix, angle, glm::vec3(0, 1, 0));
        modelMatrix = glm::rotate(modelMatrix, glm::radians(90.0f), glm::vec3(0, 0, 1));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(0.15f, 2.6f, 0.15f));
        glm::vec3 axleColor = glm::vec3(1.0f, 0.9f, 0.2f);
        RenderMesh(meshes["box"], shaders["ColorShader"], modelMatrix, axleColor);
    }
    {
        // Ax mijloc
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, position + glm::vec3(0, wheelY, 0));
        modelMatrix = glm::rotate(modelMatrix, angle, glm::vec3(0, 1, 0));
        modelMatrix = glm::rotate(modelMatrix, glm::radians(90.0f), glm::vec3(0, 0, 1));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(0.15f, 2.6f, 0.15f));
        glm::vec3 axleColor = glm::vec3(1.0f, 0.9f, 0.2f);
        RenderMesh(meshes["box"], shaders["ColorShader"], modelMatrix, axleColor);
    }
    {
        // Ax spate
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, position - direction * 1.5f + glm::vec3(0, wheelY, 0));
        modelMatrix = glm::rotate(modelMatrix, angle, glm::vec3(0, 1, 0));
        modelMatrix = glm::rotate(modelMatrix, glm::radians(90.0f), glm::vec3(0, 0, 1));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(0.15f, 2.6f, 0.15f));
        glm::vec3 axleColor = glm::vec3(1.0f, 0.9f, 0.2f);
        RenderMesh(meshes["box"], shaders["ColorShader"], modelMatrix, axleColor);
    }
}

void Tema2::RenderWagon(const glm::vec3& position, const glm::vec3& direction) {
    float angle = atan2(direction.x, direction.z);
    glm::vec3 right = glm::normalize(glm::cross(direction, glm::vec3(0, 1, 0)));

    // CORP VAGON
    {
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, position + glm::vec3(0, 1.8f, 0));
        modelMatrix = glm::rotate(modelMatrix, angle, glm::vec3(0, 1, 0));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(2.2f, 1.8f, 5.0f));

        glm::vec3 wagonColor = glm::vec3(0.4f, 0.8f, 0.2f); // Verde
        RenderMesh(meshes["box"], shaders["ColorShader"], modelMatrix, wagonColor);
    }

    // BANDA GALBENA
    {
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, position + glm::vec3(0, 1.0f, 0));
        modelMatrix = glm::rotate(modelMatrix, angle, glm::vec3(0, 1, 0));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(2.25f, 0.3f, 5.05f));

        glm::vec3 bandColor = glm::vec3(1.0f, 0.9f, 0.2f); // Galben
        RenderMesh(meshes["box"], shaders["ColorShader"], modelMatrix, bandColor);
    }

    // ROTILE VAGONULUI
    float wheelRadius = 0.5f;
    float wheelY = 0.5f;
    // Roti stânga
    RenderWheel(position + right * 1.4f + direction * 1.8f + glm::vec3(0, wheelY, 0), glm::vec3(1, 0, 0), wheelRadius);
    RenderWheel(position + right * 1.4f - direction * 1.8f + glm::vec3(0, wheelY, 0), glm::vec3(1, 0, 0), wheelRadius);
    // Roti dreapta
    RenderWheel(position - right * 1.4f + direction * 1.8f + glm::vec3(0, wheelY, 0), glm::vec3(1, 0, 0), wheelRadius);
    RenderWheel(position - right * 1.4f - direction * 1.8f + glm::vec3(0, wheelY, 0), glm::vec3(1, 0, 0), wheelRadius);

    // AXELE ROTILOR
    {
        // Ax fata
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, position + direction * 1.8f + glm::vec3(0, wheelY, 0));
        modelMatrix = glm::rotate(modelMatrix, angle, glm::vec3(0, 1, 0));
        modelMatrix = glm::rotate(modelMatrix, glm::radians(90.0f), glm::vec3(0, 0, 1));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(0.2f, 2.8f, 0.2f));
        RenderMesh(meshes["box"], shaders["ColorShader"], modelMatrix, colorWheel);
    }
    {
        // Ax spate
        glm::mat4 modelMatrix = glm::mat4(1);
        modelMatrix = glm::translate(modelMatrix, position - direction * 1.8f + glm::vec3(0, wheelY, 0));
        modelMatrix = glm::rotate(modelMatrix, angle, glm::vec3(0, 1, 0));
        modelMatrix = glm::rotate(modelMatrix, glm::radians(90.0f), glm::vec3(0, 0, 1));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(0.2f, 2.8f, 0.2f));
        RenderMesh(meshes["box"], shaders["ColorShader"], modelMatrix, colorWheel);
    }
}

void Tema2::OnInputUpdate(float deltaTime, int mods)
{
}

void Tema2::OnKeyPress(int key, int mods)
{
    // Logica topDownView
    if (key == GLFW_KEY_C) {
        topDownView = !topDownView; // Schimba starea intre true si false

        // Daca trecem la Top-Down, setam o pozitie fixa inalta
        if (topDownView) {
            // Privim de la 100 unitati inaltime, exact deasupra centrului hartii (0,0)
            camera->Set(glm::vec3(0, 100, 0), glm::vec3(0, 0, 0), glm::vec3(0, 0, -1));
        }
    }
    // Logica de Restart cand jocul este terminat (GameOver)
    if (gameOver && key == GLFW_KEY_SPACE) {
        // Resetam timpul initial si starea de final de joc
        currentMaxTimer = 60.0f;
        gameOver = false;
        timerStarted = false;

        // Regeneram resursele si obiectivele rundei
        ResetRound();

        if (train && !map->railSegments.empty()) {
            // Resetam flag-urile de miscare si asteptare la intersectie
            train->isMoving = false;
            train->isWaitingAtIntersection = false;
            // Pozitionam trenul la startul traseului (Segmentul 1, Piesa 5)
            train->currentSegmentID = 1;
            train->currentTileIndex = 5;
            train->progress = 0;

            // Teleportam fizic obiectul tren pe coordonatele piesei de sina alese
            const auto& startTiles = map->railSegments[0].railTiles;
            if (startTiles.size() > 6) {
                train->position = startTiles[5].position;
                // Calculam directia de privire catre piesa urmatoare pentru aliniere corecta
                train->direction = glm::normalize(startTiles[6].position - startTiles[5].position);
            }

            // Sincronizam camera sa priveasca noua pozitie a trenului
            float distanceBehind = 15.0f;
            float heightAbove = 10.0f;
            glm::vec3 cameraPos = train->position - (train->direction * distanceBehind) + glm::vec3(0, heightAbove, 0);
            camera->Set(cameraPos, train->position + train->direction, glm::vec3(0, 1, 0));
        }
        return;
    }

    // Pornirea trenului si a cronometrului la apasarea tastei SPACE
    if (!gameOver && key == GLFW_KEY_SPACE) {
        if (train) {
            train->isMoving = true;
            timerStarted = true;
        }
    }

    // Logica de navigare in intersectii: alege noul segment pe baza tastei apasate (W, A, D)
    if (train && train->isWaitingAtIntersection) {
        if (train->availableChoices.count(key)) {
            train->SetNextSegment(train->availableChoices[key]);
            std::cout << "Directie aleasa!" << std::endl;
        }
    }
}

void Tema2::OnKeyRelease(int key, int mods)
{
}

void Tema2::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
}

void Tema2::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods)
{
}

void Tema2::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods)
{
}

void Tema2::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY)
{
}

void Tema2::OnWindowResize(int width, int height)
{
    // Actualizam aspect ratio pentru proictia 3D (previne deformarea imaginii)
    float aspectRatio = (float)width / (float)height;
    projectionMatrix = glm::perspective(RADIANS(60), aspectRatio, 1.0f, 500.0f);

    // Reconfiguram proictia ortografica pentru UI (0-100 ramane constant indiferent de rezolutie)
    uiProjection = glm::ortho(0.0f, 100.0f, 0.0f, 100.0f, -1.0f, 1.0f);

    // Reincarcam fontul pentru a mentine claritatea la noua rezolutie
    if (textRenderer) {
        std::string fontPath = PATH_JOIN(window->props.selfDir, "assets", "fonts", "Hack-Bold.ttf");

        delete textRenderer;
        textRenderer = new gfxc::TextRenderer(window->props.selfDir, width, height);

        // Calculam o marime dinamica a fontului in functie de inaltimea ferestrei (aprox 3.5%)
        int dynamicFontSize = (int)(height * 0.035f);
        if (dynamicFontSize < 18) dynamicFontSize = 18; // Limita minima

        currentFontSize = (float)dynamicFontSize; // Salvam marimea actuala
        textRenderer->Load(fontPath, dynamicFontSize);
    }
}