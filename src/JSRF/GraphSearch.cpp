/* JSRF Decompilation: JSRF/GraphSearch.cpp
Object 0x000BFF60-0x000C0468: the plain class GraphSearch, a search over a
graph of boxes. Evidence for the edges: the previous function, 0x000BFF40, is
the scalar deleting destructor of CKnockableObject (CKnockableObject). The four
functions here take this in ecx, are not referenced by any vtable, and
0x000BFF60 (which sets up the fields) is called by the initializer at
0x000C04D0 and not by any function of the preceding object; 0x000C02D0 calls
0x000C0050 and 0x000C0050 does not call 0x000BFF80, which only the class's
users call. The next function, 0x000C0470, is
CMissionObjectManager::Exec0Default, a method of a class with a vtable
(its constructor stores that vtable in another object).
*/

#include "GraphSearch.hpp"

// Address: 0x000BFF60
// Status: matching
// The work lists and the costs are ranges of the scratch memory.
GraphSearch::GraphSearch() {
	this->graph = NULL;
	this->lists[0] = (int *)&g_scratchPad;
	this->lists[1] = (int *)((BYTE *)&g_scratchPad + 0x100);
	this->costs = (GraphCost *)((BYTE *)&g_scratchPad + 0x200);
}

// Address: 0x000BFF80
// Status: matching
// The index of the box that contains point (given in the world's space; the
// graph's matrix, when there is one, takes it into the graph's), or -1.
UINT GraphSearch::FindContainingBox(float * point) {
	if (this->graph == NULL) {
		return -1;
	}
	UINT count = this->graph->nodeCount;
	if (count > 0) {
		GraphNode * node = this->graph->nodes;
		float local[3];
		if (this->graph->matrix != NULL) {
			PushMatrix();
			LoadMatrix(this->graph->matrix);
			TransformVertex(local, point);
			point = local;
			PopMatrix();
		}
		for (UINT i = 0; i < count; i++, node++) {
			if (node->min[0] <= point[0] && point[0] < node->max[0]
				&& node->min[1] <= point[1] && point[1] < node->max[1]
				&& node->min[2] <= point[2] && point[2] < node->max[2]) {
				return i;
			}
		}
	}
	return -1;
}

// Address: 0x000C0050
// Status: matching
// One round per pass of the loop: every node of the list being expanded
// reaches its neighbours at the distance between their centers added to its
// own cost, and the neighbours that are reached for the first time or on a
// shorter way go into the other list. Once the goal has a cost, only the
// nodes that are cheaper than it are kept for the next round.
BOOL GraphSearch::RunSearch() {
	for (;;) {
		UINT count = 0;
		float best = -1.0f;
		int i = 0;
		while (this->lists[this->current][i] >= 0) {
			if (this->lists[this->current][i] != this->goal) {
				GraphNode * from = &this->graph->nodes[this->lists[this->current][i]];
				for (UINT k = 0; k < from->linkCount; k++) {
					float cost = this->costs[this->lists[this->current][i]].cost;
					int to = from->links[k].node;
					if (to != this->costs[this->lists[this->current][i]].from) {
						float total = vDistSquared(&from->center, &this->graph->nodes[to].center) + cost;
						if (to == this->goal) {
							if (this->costs[this->goal].from == -1) {
								this->costs[this->goal].from = this->lists[this->current][i];
								this->costs[this->goal].cost = total;
								this->lists[this->reached][count] = this->goal;
								count++;
								best = total;
							} else if (total < this->costs[this->goal].cost) {
								this->costs[this->goal].from = this->lists[this->current][i];
								this->costs[this->goal].cost = total;
								best = total;
							}
						} else {
							if (this->costs[to].from == -1 || total < this->costs[to].cost) {
								this->costs[to].from = this->lists[this->current][i];
								this->costs[to].cost = total;
								this->lists[this->reached][count] = to;
								count++;
							}
						}
					}
				}
			} else {
				this->lists[this->reached][count] = this->goal;
				best = this->costs[this->goal].cost;
				count++;
			}
			i++;
			if (count >= 0x3E) break;
		}
		this->lists[this->reached][count] = -1;
		if (best >= 0.0f) {
			int kept = 0;
			int j = 0;
			while (this->lists[this->reached][j] >= 0) {
				if (this->lists[this->reached][j] == this->goal) {
					this->lists[this->current][kept] = this->lists[this->reached][j];
					kept++;
				} else if (this->costs[this->lists[this->reached][j]].cost < best) {
					this->lists[this->current][kept] = this->lists[this->reached][j];
					kept++;
				}
				j++;
			}
			this->lists[this->current][kept] = -1;
		} else {
			this->current = this->reached;
			this->reached = 1 - this->reached;
		}
		if (this->lists[this->reached][0] == this->goal) {
			break;
		}
		if (this->lists[this->reached][0] < 0) {
			return 0;
		}
	}
	return 1;
}

// Address: 0x000C02D0
// Status: matching
// Searches from start to goal and writes the route into the ring of steps
// (as many as the route is long, plus the end): the center of every node on
// the way and the link into the next. Without a route the first step is the
// start and the next one ends the route.
void GraphSearch::FindRoute(RouteStep * route, int start, int goal) {
	for (int i = 0; i < (int)this->graph->nodeCount; i++) {
		this->costs[i].from = -1;
		this->costs[i].cost = 0.0f;
	}
	this->costs[start].from = -2;
	this->current = 0;
	this->reached = 1 - this->current;
	this->goal = goal;
	UINT count = 0;
	this->lists[this->current][count] = start;
	count++;
	this->lists[this->current][count] = -1;
	this->lists[this->reached][0] = -1;
	if (this->RunSearch()) {
		int * path = (int *)(this->costs + this->graph->nodeCount);
		int n = 0;
		for (int node = goal; node != start; node = this->costs[node].from) {
			path[n] = node;
			n++;
		}
		path[n] = start;
		RouteStep * step = route;
		while (n > 0) {
			step->node = path[n];
			step->point = &this->graph->nodes[path[n]].center;
			step->kind = 0;
			step->node = path[n - 1];
			GraphLink * link = this->graph->nodes[path[n - 1]].links;
			while (path[n] != link->node) {
				link++;
			}
			step->point = &link->point;
			RouteStep * next = step->next;
			step->kind = 1;
			if (next == route) {
				step->node = -1;
				step->point = NULL;
				step->kind = 4;
				step = step->next;
				break;
			}
			n--;
			step = next;
		}
		if (step != route) {
			if (step->next != route) {
				step->node = goal;
				step->point = &this->graph->nodes[goal].center;
				step->kind = 0;
				step = step->next;
				step->node = -1;
				step->point = NULL;
				step->kind = 4;
			} else {
				step = step->next;
				step->node = -1;
				step->point = NULL;
				step->kind = 4;
			}
		}
	} else {
		route->node = start;
		route->point = &this->graph->nodes[start].center;
		route->kind = 0;
		RouteStep * end = route->next;
		end->node = -1;
		end->point = NULL;
		end->kind = 4;
	}
}
