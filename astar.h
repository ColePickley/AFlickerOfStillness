#ifndef AFLICKEROFSTILLNESS_ASTAR_H
#define AFLICKEROFSTILLNESS_ASTAR_H
#include <stdint.h>

#include "program_data.h"

#define CARDINAL_DIST 10
#define DIAGONAL_DIST 14

#define MAX_NUM_NODES 128
#define MAX_PATH_SIZE 128

typedef struct Node Node;

struct Node {
    Node* parent_node;
    SDL_Point pos;
    uint16_t g_cost; // how far away this node is from the start node
    uint16_t h_cost; // how far away this node is from the end node
    uint16_t f_cost; // g_cost + h_cost
};

typedef struct {
    Node* nodes[MAX_NUM_NODES];
    uint16_t size;
}MinHeap;

void setEntityDirection(Entity* entity, const GameData* game_data);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Entity Path Functions
 *----------------------------------------------------------------------------------------------------------------------
 */

bool initEntityPath(EntityPath** path, Node* end_node);

void destroyEntityPath(EntityPath** path);

#endif //AFLICKEROFSTILLNESS_ASTAR_H
