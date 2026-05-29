#pragma once

#include "utils/glm_utils.h"
#include <vector>
#include <string>

struct TerrainTile {
	glm::vec3 position;
	glm::vec3 color;
	std::string type; // "grass", "water", "mountain"
};

struct Station {
	glm::vec3 position;
	glm::vec3 color;
	std::string meshName; // "box", "sphere", "pyramid"
	glm::vec3 scale;
	std::string resourceType;
};

struct RailTile {
	glm::vec3 position;
	std::string type; // "normal", "bridge", "tunnel"
};

struct RailSegment {
	int id;
	glm::vec3 startNode;
	glm::vec3 endNode;
	std::vector<int> nextPossibleSegments;
	std::vector<RailTile> railTiles;
};

class Track {
public:
	Track();
	~Track();

	void CreatePath(); //Genereaza sinele si intersectiile
	void CreateTerrain(int width, int height); //Genereaza harta
	void BuildRailSegment(int id, glm::vec3 start, glm::vec3 end, std::vector<int> nextSegments);

	std::vector<RailSegment> railSegments;
	std::vector<TerrainTile> tiles;
	std::vector<Station> stations;
};