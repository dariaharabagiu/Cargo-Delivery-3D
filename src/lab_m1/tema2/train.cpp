#include "train.h"
#include <iostream>
#include "GLFW/glfw3.h"

Train::Train(int startSegmentID, Track* map) {
    this->trackMap = map;
    this->currentSegmentID = startSegmentID;
    this->currentTileIndex = 0;
    this->progress = 0.0f;
    this->speed = 15.0f;
    this->isWaitingAtIntersection = false;
    this->isMoving = false;

  
    RailSegment* startSeg = nullptr;
    for (auto& s : trackMap->railSegments) {
        if (s.id == startSegmentID) {
            startSeg = &s;
            break;
        }
    }

    if (startSeg && startSeg->railTiles.size() > 6) {
        this->currentTileIndex = 5;
        this->position = startSeg->railTiles[currentTileIndex].position;

        if (startSeg->railTiles.size() > currentTileIndex + 1) {
            this->direction = glm::normalize(
                startSeg->railTiles[currentTileIndex + 1].position - 
                startSeg->railTiles[currentTileIndex].position);
        }
        else {
            this->direction = glm::vec3(1, 0, 0);
        }
    }
    else {
        this->currentTileIndex = 0;
        this->position = (startSeg && !startSeg->railTiles.empty()) ? startSeg->railTiles[0].position : glm::vec3(0);
        this->direction = glm::vec3(1, 0, 0);
    }
}

Train::~Train() {}


void Train::Update(float deltaTimeSeconds) {
    if (!isMoving || isWaitingAtIntersection) return;

    RailSegment* seg = nullptr;
    for (auto& s : trackMap->railSegments) {
        if (s.id == currentSegmentID) { 
            seg = &s;
            break; 
        }
    }

    if (!seg || seg->railTiles.size() < 2) return;

    float distanceToMove = speed * deltaTimeSeconds;

    while (distanceToMove > 0) {
        // Verificam daca mai avem unde sa mergem în segmentul curent
        if (currentTileIndex >= (int)seg->railTiles.size() - 1) {
            // Incercam trecerea la urmatorul segment
            if (seg->nextPossibleSegments.size() == 1) {
                currentSegmentID = seg->nextPossibleSegments[0];
                currentTileIndex = 0;
                progress = 0;

                seg = nullptr;
                for (auto& s : trackMap->railSegments) {
                    if (s.id == currentSegmentID) { seg = &s; break; }
                }
                if (!seg || seg->railTiles.size() < 2) break;
                continue;
            }
            else {
                // Logica de intersectie - trenul asteapta input
                isWaitingAtIntersection = true;
                availableChoices.clear();

                std::cout << "\n--- INTERSECTIE: Alege directia ---" << std::endl;

                glm::vec3 currentDir = glm::normalize(glm::vec3(direction.x, 0, direction.z));

                for (int nextID : seg->nextPossibleSegments) {
                    RailSegment* nSeg = nullptr;
                    for (auto& s : trackMap->railSegments) {
                        if (s.id == nextID) { nSeg = &s; break; }
                    }

                    if (nSeg && nSeg->railTiles.size() > 1) {
                        // Luam a treia piesa pentru a vedea directia reala a sinei
                        int lookAheadIndex = std::min((int)nSeg->railTiles.size() - 1, 3);

                        // Calculam directia de la pozitia actuala a trenului catre o piesa mai îndepartata din noul segment
                        glm::vec3 toNext = glm::normalize(nSeg->railTiles[lookAheadIndex].position - this->position);

                        glm::vec3 currentDirH = glm::normalize(glm::vec3(direction.x, 0, direction.z));
                        glm::vec3 targetDirH = glm::normalize(glm::vec3(toNext.x, 0, toNext.z));

                        float dot = glm::dot(currentDirH, targetDirH);
                        float side = currentDirH.x * targetDirH.z - currentDirH.z * targetDirH.x;

                        // Praguri ajustate pentru precizie
                        if (dot > 0.95f) {
                            availableChoices[GLFW_KEY_W] = nextID;
                            std::cout << "[W] Inainte (ID: " << nextID << ")" << std::endl;
                        }
                        else if (side < -0.05f) {
                            availableChoices[GLFW_KEY_A] = nextID;
                            std::cout << "[A] Stanga (ID: " << nextID << ")" << std::endl;
                        }
                        else if (side > 0.05f) {
                            availableChoices[GLFW_KEY_D] = nextID;
                            std::cout << "[D] Dreapta (ID: " << nextID << ")" << std::endl;
                        }
                    }
                }
                break;
            }
        }

        // Definirea intervalului de miscare
        glm::vec3 startPos = seg->railTiles[currentTileIndex].position;
        glm::vec3 endPos = seg->railTiles[currentTileIndex + 1].position;
        float segmentDist = glm::distance(startPos, endPos);
        float remainingDistInTile = segmentDist * (1.0f - progress);

        if (distanceToMove >= remainingDistInTile) {
            distanceToMove -= remainingDistInTile;
            progress = 0;
            currentTileIndex++;
        }
        else {
            progress += distanceToMove / segmentDist;
            distanceToMove = 0;
        }
    }

    if (currentTileIndex < (int)seg->railTiles.size() - 1) {
        position = glm::mix(seg->railTiles[currentTileIndex].position,
            seg->railTiles[currentTileIndex + 1].position, progress);
        direction = glm::normalize(seg->railTiles[currentTileIndex + 1].position - seg->railTiles[currentTileIndex].position);
    }
}

void Train::SetNextSegment(int nextSegmentID) {
    if (!isWaitingAtIntersection) {
        std::cout << "Trenul nu este la intersec?ie!" << std::endl;
        return;
    }

    RailSegment* currentSeg = nullptr;
    for (auto& s : trackMap->railSegments) {
        if (s.id == currentSegmentID) {
            currentSeg = &s;
            break;
        }
    }

    if (!currentSeg) {
        std::cout << "ERROR: Segment curent invalid" << std::endl;
        return;
    }

    bool validChoice = false;
    for (int option : currentSeg->nextPossibleSegments) {
        if (option == nextSegmentID) {
            validChoice = true;
            break;
        }
    }

    if (!validChoice) {
        std::cout << "Segment invalid! Alege dintre: ";
        for (int option : currentSeg->nextPossibleSegments) {
            std::cout << option << " ";
        }
        std::cout << std::endl;
        return;
    }

    // Setam noul segment
    std::cout << "Schimbãm pe segmentul " << nextSegmentID << std::endl;
    currentSegmentID = nextSegmentID;
    currentTileIndex = 0;
    progress = 0.0f;
    isWaitingAtIntersection = false;
}