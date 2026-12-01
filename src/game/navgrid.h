/*  Navigation grid for the guards: one A* node per walkable map cell, linked to its 4 neighbours.
	Uses the PathFinder/AStar library included in the framework.
*/
#pragma once

#include <vector>
#include "framework/extra/pathfinder/AStar.h"

class GridNode : public AStarNode
{
public:
	float distanceTo(AStarNode* node) const override;
};

struct Cell { int x, y; };

class NavGrid
{
public:
	int width = 0;
	int height = 0;
	std::vector<GridNode> nodes;
	std::vector<bool> walkable;

	void build(int w, int h, const std::vector<bool>& walkable_cells);
	bool findPath(Cell from, Cell to, std::vector<Cell>& path); //path excludes the start cell
};
