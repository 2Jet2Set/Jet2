/* JSRF Decompilation: JSRF/Stage/GraphSearch.hpp
Declarations for the object at 0x000BFF60 (see GraphSearch.cpp): a search
over a graph of boxes (nodes) that touch each other. The class has no virtual
functions; its constructor is called by the initializer at 0x000C04D0, and
its users (0x000C1050, 0x000C59E0, 0x000C5A10, 0x000CBE60 ...) are in other
objects.
*/

#ifndef GRAPHSEARCH_HPP
#define GRAPHSEARCH_HPP

#include "../Files/SaveData.hpp" // g_scratchPad
#include <stddef.h>
#include "../../MUSASHI/MMatrix.hpp"

float __fastcall vDistSquared(D3DVECTOR * u, D3DVECTOR * v);

// A way from one node into a neighbour (0x10 bytes)
struct GraphLink {
	int       node;   // 0x00
	D3DVECTOR point;  // 0x04
};

// A box of the graph (0x2C bytes)
struct GraphNode {
	float           min[3];     // 0x00
	float           max[3];     // 0x0C
	D3DVECTOR       center;     // 0x18
	UINT            linkCount;  // 0x24
	GraphLink * links;      // 0x28
};

struct BoxGraph {
	UINT            nodeCount;  // 0x00
	GraphNode * nodes;      // 0x04
	float *         matrix;     // 0x08, from the graph's space to the world's, NULL for none
};

// What the search knows of a node: where it was reached from and at what cost
struct GraphCost {
	int   from;   // 0x00, -1 when not reached, -2 for the start
	float cost;   // 0x04
};

// One step of a route (0x10 bytes); the steps form a ring
struct RouteStep {
	int             node;   // 0x00, -1 ends the route
	D3DVECTOR *     point;  // 0x04
	int             kind;   // 0x08, 0 inside a node, 1 across a link, 4 for the end
	RouteStep * next;   // 0x0C
};

// The search (0x1C bytes); the work lists and the costs live in g_scratchPad
struct GraphSearch {
	BoxGraph *     graph;     // 0x00
	int *           lists[2];  // 0x04, nodes to expand and nodes reached, -1 ends a list
	GraphCost * costs;     // 0x0C
	int             current;   // 0x10, the list being expanded
	int             reached;   // 0x14, the list being filled
	int             goal;      // 0x18

	GraphSearch();
	UINT FindContainingBox(float * point);                                     // the node that contains point, or -1
	BOOL RunSearch();                                                  // expands lists until the goal is reached (1) or nothing is left (0)
	void FindRoute(RouteStep * route, int start, int goal);         // the route from start to goal
};

#endif
