#include "navgrid.h"
#include "framework/extra/pathfinder/PathFinder.h"
#include <cmath>

float GridNode::distanceTo(AStarNode* node) const
{
	float dx = (float)node->getX() - (float)m_x;
	float dy = (float)node->getY() - (float)m_y;
	return sqrtf(dx * dx + dy * dy);
}

void NavGrid::build(int w, int h, const std::vector<bool>& walkable_cells)
{
	width = w;
	height = h;
	walkable = walkable_cells;
	nodes.clear();
	nodes.resize(w * h); //nodes must not move in memory after linking them

	for (int y = 0; y < h; ++y)
		for (int x = 0; x < w; ++x)
			nodes[y * w + x].setPosition(x, y);

	const int dx[4] = { 1, -1, 0, 0 };
	const int dy[4] = { 0, 0, 1, -1 };
	for (int y = 0; y < h; ++y)
		for (int x = 0; x < w; ++x)
		{
			if (!walkable[y * w + x])
				continue;
			for (int i = 0; i < 4; ++i)
			{
				int nx = x + dx[i], ny = y + dy[i];
				if (nx < 0 || ny < 0 || nx >= w || ny >= h || !walkable[ny * w + nx])
					continue;
				nodes[y * w + x].addChild(&nodes[ny * w + nx], 1.0f);
			}
		}
}

bool NavGrid::findPath(Cell from, Cell to, std::vector<Cell>& path)
{
	path.clear();
	if (from.x < 0 || from.y < 0 || from.x >= width || from.y >= height) return false;
	if (to.x < 0 || to.y < 0 || to.x >= width || to.y >= height) return false;
	if (!walkable[to.y * width + to.x]) return false;
	if (from.x == to.x && from.y == to.y) return true;

	PathFinder<GridNode> finder;
	finder.setStart(nodes[from.y * width + from.x]);
	finder.setGoal(nodes[to.y * width + to.x]);

	std::vector<GridNode*> solution;
	bool found = finder.findPath<AStar>(solution);
	AStar::getInstance().clear(); //reset node costs for the next search

	if (!found)
		return false;
	for (GridNode* node : solution)
	{
		Cell c = { (int)node->getX(), (int)node->getY() };
		if (c.x == from.x && c.y == from.y)
			continue;
		path.push_back(c);
	}
	return true;
}
