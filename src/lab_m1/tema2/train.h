#pragma once
#include "utils/glm_utils.h"
#include "track.h"
#include <vector>
#include <map>
#include <string>

class Train {
public:
    Train(int startSegmentID, Track* map);
    ~Train();

    void Update(float deltaTimeSeconds);
    void SetNextSegment(int nextSegmentID); // Seteaza urmatorul segment de drum in urma alegerii jucatorului

    glm::vec3 position;
    glm::vec3 direction;

    bool isMoving;

    // Logica de navigare
    int currentSegmentID;
    int currentTileIndex;
    float progress;         // Progresul (0.0 - 1.0) intre doua tile-uri consecutive
    float speed;

    bool isWaitingAtIntersection;
    Track* trackMap;

    std::map<int, int> availableChoices; //mapam tastele

private:
    void MoveToNextTile();
};