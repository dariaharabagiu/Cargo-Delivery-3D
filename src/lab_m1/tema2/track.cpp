#include "lab_m1/tema2/track.h"
#include <cmath>

Track::Track() {}
Track::~Track() {}

void Track::BuildRailSegment(int id, glm::vec3 start, glm::vec3 end, std::vector<int> nextSegments) {
	RailSegment seg;
	seg.id = id;
	seg.startNode = start;
	seg.endNode = end;
	seg.nextPossibleSegments = nextSegments;

	glm::vec3 direction = end - start;
	float distance = glm::length(direction);
	glm::vec3 unitDir = (distance > 0) ? glm::normalize(direction) : glm::vec3(0);

	for (float d = 0; d <= distance; d += 1.0f) {
		glm::vec3 currentPos = start + unitDir * d;

		// Rotunjim pentru a centra sina pe grid
		glm::vec3 gridPos = glm::vec3(std::round(currentPos.x), 0.1f, std::round(currentPos.z));

		RailTile rail;
		rail.position = gridPos;
		rail.type = "normal";

		float i = gridPos.x;
		float j = gridPos.z;
		float eps = 0.6f; // Marja pentru detectia apei

		// Detectie pentru zonele de apa (poduri)
		bool isWater = (i > -100 - eps && i < -40 + eps && j > -10 - eps && j < -5 + eps) ||
			(i > -45 - eps && i < -40 + eps && j > -10 - eps && j < 40 + eps) ||
			(i > -45 - eps && i < 35 + eps && j > 35 - eps && j < 40 + eps) ||
			(i > 30 - eps && i < 35 + eps && j > -25 - eps && j < 40 + eps) ||
			(i > 10 - eps && i < 35 + eps && j > -25 - eps && j < -20 + eps) ||
			(i > 10 - eps && i < 15 + eps && j > -50 - eps && j < -20 + eps);

		// Detectie pentru zonele de munte (tuneluri)
		bool isMountain = (i < -40 && i > -80 && j < -30 && j > -45) ||
			(i < -70 && i > -95 && j < -20 && j > -43) ||
			(i < -20 && i > -65 && j < -35 && j > -50);

		if (isWater) {
			rail.type = "bridge";
		}
		else if (isMountain) {
			rail.type = "tunnel";
		}
		else {
			rail.type = "normal";
		}

		seg.railTiles.push_back(rail);
	}
	railSegments.push_back(seg);
}

void Track::CreatePath() {
	railSegments.clear();

	float railHeight = 0.5f;

	// Definitia retelei feroviare (segmente si conexiuni)
	BuildRailSegment(1, glm::vec3(50.0f, railHeight, 20.0f), glm::vec3(50.0f, railHeight, -40.0f), {2});
	BuildRailSegment(2, glm::vec3(50.0f, railHeight, -40.0f), glm::vec3(25.0f, railHeight, -40.0f), {3, 5});
	BuildRailSegment(3, glm::vec3(25.0f, railHeight, -40.0f), glm::vec3(25.0f, railHeight, -15.0f), {4});
	BuildRailSegment(4, glm::vec3(25.0f, railHeight, -15.0f), glm::vec3(-10.0f, railHeight, -15.0f), { 10, 9 });
	BuildRailSegment(10, glm::vec3(-10.0f, railHeight, -15.0f), glm::vec3(-85.0f, railHeight, -15.0f), { 26, 7 });
	BuildRailSegment(5, glm::vec3(25.0f, railHeight, -40.0f), glm::vec3(-85.0f, railHeight, -40.0f), {6});
	BuildRailSegment(6, glm::vec3(-85.0f, railHeight, -40.0f), glm::vec3(-85.0f, railHeight, -15.0f), {30, 7});
	BuildRailSegment(7, glm::vec3(-85.0f, railHeight, -15.0f), glm::vec3(-85.0f, railHeight, 20.0f), {11});
	BuildRailSegment(11, glm::vec3(-85.0f, railHeight, 20.0f), glm::vec3(-10.0f, railHeight, 20.0f), {29, 8});
	BuildRailSegment(8, glm::vec3(-10.0f, railHeight, 20.0f), glm::vec3(50.0f, railHeight, 20.0f), { 1 });
	BuildRailSegment(9, glm::vec3(-10.0f, railHeight, -15.0f), glm::vec3(-10.0f, railHeight, 20.0f), {31, 8});

	BuildRailSegment(21, glm::vec3(50.0f, railHeight, -40.0f), glm::vec3(50.0f, railHeight, 20.0f), {28});
	BuildRailSegment(22, glm::vec3(25.0f, railHeight, -40.0f), glm::vec3(50.0f, railHeight, -40.0f), {21});
	BuildRailSegment(23, glm::vec3(25.0f, railHeight, -15.0f), glm::vec3(25.0f, railHeight, -40.0f), {5, 22});
	BuildRailSegment(24, glm::vec3(-10.0f, railHeight, -15.0f), glm::vec3(25.0f, railHeight, -15.0f), {23});
	BuildRailSegment(30, glm::vec3(-85.0f, railHeight, -15.0f), glm::vec3(-10.0f, railHeight, -15.0f), {24, 9});
	BuildRailSegment(25, glm::vec3(-85.0f, railHeight, -40.0f), glm::vec3(25.0f, railHeight, -40.0f), {3, 22});
	BuildRailSegment(26, glm::vec3(-85.0f, railHeight, -15.0f), glm::vec3(-85.0f, railHeight, -40.0f), {25});
	BuildRailSegment(27, glm::vec3(-85.0f, railHeight, 20.0f), glm::vec3(-85.0f, railHeight, -15.0f), {26, 30});
	BuildRailSegment(31, glm::vec3(-10.0f, railHeight, 20.0f), glm::vec3(-85.0f, railHeight, 20.0f), {27});
	BuildRailSegment(28, glm::vec3(50.0f, railHeight, 20.0f), glm::vec3(-10.0f, railHeight, 20.0f), {29, 31});
	BuildRailSegment(29, glm::vec3(-10.0f, railHeight, 20.0f), glm::vec3(-10.0f, railHeight, -15.0f), {10, 24});
};

void Track::CreateTerrain(int width, int height) {
	tiles.clear();
	stations.clear();

	glm::vec3 colorGrass = glm::vec3(0.75f, 0.93f, 0.6f);
	glm::vec3 colorWater = glm::vec3(0.1f, 0.45f, 0.85f);
	glm::vec3 colorMountain = glm::vec3(0.8f, 0.7f, 0.6f);

	float res = 0.5f;

	for (float i = -width / 2.0f; i < width / 2.0f; i += res) {
		for (float j = -height / 2.0f; j < height / 2.0f; j += res) {
			bool isWater = (i > -100 && i < -40 && j > -10 && j < -5) ||
				(i > -45 && i < -40 && j > -10 && j < 40) ||
				(i > -45 && i < 35 && j > 35 && j < 40) ||
				(i > 30 && i < 35 && j > -25 && j < 40) ||
				(i > 10 && i < 35 && j > -25 && j < -20) ||
				(i > 10 && i < 15 && j > -50 && j < -20);

			if (isWater) {
				TerrainTile tile;
				tile.position = glm::vec3(i, 0.01f, j); // Putin deasupra ierbii
				tile.color = colorWater;
				tile.type = "water";
				tiles.push_back(tile);
			}
		}
	}

	float resolution = 5.0f;

	// Construc?ia reliefului cu rezolu?ie mai mare
	for (float i = -width / 2.0f; i < width / 2.0f; i += resolution) {
		for (float j = -height / 2.0f; j < height / 2.0f; j += resolution) {
			TerrainTile tile;
			tile.position = glm::vec3(i, 0.00f, j);

			bool isMountain = (i < -40 && i > -80 && j < -30 && j > -45) ||
				(i < -70 && i > -95 && j < -20 && j > -43) ||
				(i < -20 && i > -65 && j < -35 && j > -50);

			if (isMountain) {
				tile.type = "mountain";
				tile.color = colorMountain;
			} else {
				tile.type = "grass";
				tile.color = colorGrass;
			}

			tiles.push_back(tile);
		}
	}
	
	//Gara 1 - Gara centrala
	Station gara1;
	gara1.position = glm::vec3(70.0f, 4.0f, 20.0f);
	gara1.meshName = "box";
	gara1.color = glm::vec3(1.0f, 0.8f, 0.8f);
	gara1.scale = glm::vec3(25.0f, 8.0f, 15.0f);
	gara1.resourceType = "central";
	stations.push_back(gara1);

	//Gara 2
	Station gara2;
	gara2.position = glm::vec3(-10.0f, 5.0f, 30.0f);
	gara2.meshName = "sphere";
	gara2.color = glm::vec3(0.6f, 0.2f, 0.8f);
	gara2.scale = glm::vec3(10.0f);
	gara2.resourceType = "purple";
	stations.push_back(gara2);

	//Gara 3
	Station gara3;
	gara3.position = glm::vec3(65.0f, 0.05f, -35.0f);
	gara3.meshName = "pyramid";
	gara3.color = glm::vec3(1.0f, 0.9f, 0.1f);
	gara3.scale = glm::vec3(12.0f, 15.0f, 12.0f);
	gara3.resourceType = "yellow";
	stations.push_back(gara3);

	//Gara 4
	Station gara4;
	gara4.position = glm::vec3(-65.0f, 4.0f, 5.0f);
	gara4.meshName = "box";
	gara4.color = glm::vec3(1.0f, 0.5f, 0.2f);
	gara4.scale = glm::vec3(12.0f, 8.0f, 12.0f);
	gara4.resourceType = "orange";
	stations.push_back(gara4);

	CreatePath();
}