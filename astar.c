#include "astar.h"

#include <math.h>
#include <stdio.h>

#include "functions.h"
#include "stdlib.h"

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Static Node Function Declarations
 *----------------------------------------------------------------------------------------------------------------------
 */

static bool initDefaultNode(Node** node);

static void destroyNode(Node** node);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Static Helper Function Declarations
 *----------------------------------------------------------------------------------------------------------------------
 */

static void findEntityPath(Entity* entity, const GameData* game_data, const Player* player);

static void setStartAndEndNodes(Node* start_node, Node* end_node, const Entity* entity, const Player* player);

// returns true if the max number of nodes has been reached
static bool closeNode(Node* node, const Node* end_node, MinHeap* heap, Node* (*closed_nodes)[MAX_NUM_NODES],
    uint16_t* num_closed_nodes, const GameData* game_data);

// returns true if the max number of nodes has been reached
static bool addNode(Node* parent, const Node* end_node, MinHeap* heap, Node* const (*closed_nodes)[MAX_NUM_NODES],
    const uint16_t* num_closed_nodes, const GameData* game_data, SDL_Point direction);

static int getHCost(const Node* new_node, const Node* end_node);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Static Min Heap Function Declarations
 *----------------------------------------------------------------------------------------------------------------------
 */

static bool initMinHeap(MinHeap** min_heap);

static void destroyMinHeap(MinHeap** min_heap);

static bool pushNode(MinHeap* min_heap, Node* new_node);

static Node* popNode(MinHeap* min_heap);

static Node* removeNode(MinHeap* min_heap, int node_index);

static void swapNodes(Node** node1, Node** node2);

static void heapSiftUp(MinHeap* min_heap, int index);

static void heapSiftDown(MinHeap* min_heap, int index);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Function Implementations
 *----------------------------------------------------------------------------------------------------------------------
 */

static bool initDefaultNode(Node** node) {
    if (node == NULL) {
        printf("Failed to initialize default Node: Invalid Node pointer\n");
        return false;
    }
    *node = malloc(sizeof(Node));
    if (*node == NULL) {
        printf("Failed to allocate default Node.\n");
        return false;
    }
    (*node)->parent_node = NULL;
    (*node)->pos = (SDL_Point) {.x = -1, .y = -1};
    (*node)->g_cost = 0;
    (*node)->h_cost = 0;
    (*node)->f_cost = 0;
    return true;
}

static void destroyNode(Node** node) {
    if (node == NULL || *node == NULL) {
        printf("Failed to destroy Node.\n");
        return;
    }
    free(*node);
    *node = NULL;
}

void setEntityDirection(Entity* entity, const GameData* game_data) {
    if (entity == NULL || game_data == NULL || game_data->player == NULL) return;
    if (entity->last_path_time == 0) {
        entity->last_path_time = SDL_GetTicks();
    }
    const uint64_t time_elapsed = SDL_GetTicks() - entity->last_path_time;
    if (time_elapsed < 1000) return;

    const SDL_Point entity_grid_pos = {
        .x = (int) entity->x / GRID_SIZE,
        .y = (int) entity->y / GRID_SIZE
    };
    const SDL_Point player_grid_pos = {
        .x = (int) game_data->player->x / GRID_SIZE,
        .y = (int) game_data->player->y / GRID_SIZE
    };
    if (entity_grid_pos.x == player_grid_pos.x && entity_grid_pos.y == player_grid_pos.y) {
        const double vectX = entity->x - game_data->player->x;
        const double vectY = (entity->y - game_data->player->y) * -1.0;
        const double rotation = atan2(vectY, vectX) - PI / 2.0;
        entity->x_direction = sin(rotation);
        entity->y_direction = cos(rotation);
        entity->last_path_time = SDL_GetTicks();
        return;
    }

    const SDL_FPoint cell_pos = {
        .x = (float) fmod(entity->x, GRID_SIZE),
        .y = (float) fmod(entity->y, GRID_SIZE)
    };
    const float cell_center = GRID_SIZE / 2.0f;
    const float offset = 8.0f;
    if (cell_pos.x <= cell_center + offset && cell_pos.x >= cell_center - offset &&
            cell_pos.y <= cell_center + offset && cell_pos.y >= cell_center - offset) {
        findEntityPath(entity, game_data, game_data->player);
        if (entity->path == NULL || entity->path->start_node == NULL || entity->path->start_node->next_node == NULL) {
            entity->last_path_time = SDL_GetTicks();
            return;
        }
        entity->x_direction = entity->path->start_node->next_node->pos.x - entity->path->start_node->pos.x;
        entity->y_direction = entity->path->start_node->next_node->pos.y - entity->path->start_node->pos.y;
    }
    entity->last_path_time = SDL_GetTicks();
}

static void findEntityPath(Entity* entity, const GameData* game_data, const Player* player) {
    Node* start_node;
    if (!initDefaultNode(&start_node)) {
        return;
    }
    Node* end_node;
    if (!initDefaultNode(&end_node)) {
        destroyNode(&start_node);
        return;
    }
    setStartAndEndNodes(start_node, end_node, entity, player);
    if (start_node->pos.x == end_node->pos.x && start_node->pos.y == end_node->pos.y) {
        destroyNode(&start_node);
        destroyNode(&end_node);
        return;
    }
    Node* closed_nodes[MAX_NUM_NODES];
    uint16_t num_closed_nodes = 0;
    MinHeap* open_nodes;
    if (!initMinHeap(&open_nodes)) {
        destroyNode(&start_node);
        destroyNode(&end_node);
        return;
    }
    if (closeNode(start_node, end_node, open_nodes, &closed_nodes, &num_closed_nodes, game_data)) {
        for (int i = 0; i < num_closed_nodes; i++) destroyNode(&closed_nodes[i]);
        destroyMinHeap(&open_nodes);
        destroyNode(&end_node);
        return;
    }
    bool path_found = false;
    while (!path_found) {
        Node* current_node = popNode(open_nodes);
        if (current_node == NULL) {
            for (int i = 0; i < num_closed_nodes; i++) destroyNode(&closed_nodes[i]);
            destroyMinHeap(&open_nodes);
            destroyNode(&end_node);
            return;
        }
        if (current_node->pos.x == end_node->pos.x && current_node->pos.y == end_node->pos.y) {
            path_found = true;
            destroyNode(&end_node);
            end_node = current_node;
        } else if (closeNode(current_node, end_node, open_nodes, &closed_nodes, &num_closed_nodes, game_data)) {
            for (int i = 0; i < num_closed_nodes; i++) destroyNode(&closed_nodes[i]);
            destroyMinHeap(&open_nodes);
            destroyNode(&end_node);
            return;
        }
    }

    EntityPath* new_path = NULL;
    if (initEntityPath(&new_path, end_node)) {
        destroyEntityPath(&entity->path);
        entity->path = new_path;
    }
    destroyNode(&end_node);
    for (int i = 0; i < num_closed_nodes; i++) destroyNode(&closed_nodes[i]);
    destroyMinHeap(&open_nodes);
}

static void setStartAndEndNodes(Node* start_node, Node* end_node, const Entity* entity, const Player* player) {
    start_node->pos.x = (int) (entity->x / GRID_SIZE);
    start_node->pos.y = (int) (entity->y / GRID_SIZE);
    end_node->pos.x = (int) (player->x / GRID_SIZE);
    end_node->pos.y = (int) (player->y / GRID_SIZE);
    start_node->g_cost = 0;
    end_node->h_cost = 0;
    start_node->parent_node = NULL;
    end_node->parent_node = NULL;

    start_node->h_cost = getHCost(start_node, end_node);
    end_node->g_cost = start_node->h_cost;
    start_node->f_cost = start_node->h_cost;
    end_node->f_cost = end_node->g_cost;
}

static bool closeNode(Node* node, const Node* end_node, MinHeap* heap, Node* (*closed_nodes)[MAX_NUM_NODES],
        uint16_t* num_closed_nodes, const GameData* game_data) {
    if (*num_closed_nodes >= MAX_NUM_NODES) {
        destroyNode(&node);
        return true;
    }
    (*closed_nodes)[*num_closed_nodes] = node;
    *num_closed_nodes += 1;
    bool heap_full = false;
    if (addNode(node, end_node, heap, closed_nodes, num_closed_nodes, game_data, (SDL_Point) {.x = 1, .y = -1}))
        heap_full = true;
    if (addNode(node, end_node, heap, closed_nodes, num_closed_nodes, game_data, (SDL_Point) {.x = 1, .y = 0}))
        heap_full = true;
    if (addNode(node, end_node, heap, closed_nodes, num_closed_nodes, game_data, (SDL_Point) {.x = 1, .y = 1}))
        heap_full = true;
    if (addNode(node, end_node, heap, closed_nodes, num_closed_nodes, game_data, (SDL_Point) {.x = 0, .y = -1}))
        heap_full = true;
    if (addNode(node, end_node, heap, closed_nodes, num_closed_nodes, game_data, (SDL_Point) {.x = 0, .y = 1}))
        heap_full = true;
    if (addNode(node, end_node, heap, closed_nodes, num_closed_nodes, game_data, (SDL_Point) {.x = -1, .y = -1}))
        heap_full = true;
    if (addNode(node, end_node, heap, closed_nodes, num_closed_nodes, game_data, (SDL_Point) {.x = -1, .y = 0}))
        heap_full = true;
    if (addNode(node, end_node, heap, closed_nodes, num_closed_nodes, game_data, (SDL_Point) {.x = -1, .y = 1}))
        heap_full = true;
    return heap_full;
}

static bool addNode(Node* parent, const Node* end_node, MinHeap* heap, Node* const (*closed_nodes)[MAX_NUM_NODES],
        const uint16_t* num_closed_nodes, const GameData* game_data, const SDL_Point direction) {
    const SDL_Point new_node_pos = {.x = parent->pos.x + direction.x, .y = parent->pos.y + direction.y};
    if (new_node_pos.x < 1 || new_node_pos.y < 1 || new_node_pos.x >= game_data->num_map_cols - 1 ||
            new_node_pos.y >= game_data->num_map_rows - 1) {
        return false;
    }
    if (game_data->map_grid[new_node_pos.y][new_node_pos.x] > 0) {
        return false;
    }
    for (int i = 0; i < *num_closed_nodes; i++) {
        if (new_node_pos.x == (*closed_nodes)[i]->pos.x && new_node_pos.y == (*closed_nodes)[i]->pos.y) {
            return false;
        }
    }
    if (direction.x != 0 && direction.y != 0 && (game_data->map_grid[parent->pos.y][parent->pos.x + direction.x] > 0 ||
            game_data->map_grid[parent->pos.y + direction.y][parent->pos.x] > 0)) {
        return false;
    }
    // set new node
    Node* new_node;
    if (!initDefaultNode(&new_node)) {
        return false;
    }
    new_node->pos = new_node_pos;
    int new_g_cost = parent->g_cost;
    if (direction.x == 0 || direction.y == 0) {
        new_g_cost += CARDINAL_DIST;
    } else {
        new_g_cost += DIAGONAL_DIST;
    }
    new_node->g_cost = new_g_cost;
    new_node->h_cost = getHCost(new_node, end_node);
    new_node->f_cost = new_node->g_cost + new_node->h_cost;
    new_node->parent_node = parent;
    // check currently open nodes
    for (int i = 0; i < heap->size; i++) {
        const Node* node = heap->nodes[i];
        if (node->pos.x == new_node->pos.x && node->pos.y == new_node->pos.y) {
            if (new_node->g_cost < node->g_cost) {
                Node* removed_node = removeNode(heap, i);
                removed_node->f_cost = new_node->f_cost;
                removed_node->g_cost = new_node->g_cost;
                removed_node->h_cost = new_node->h_cost;
                removed_node->parent_node = new_node->parent_node;
                pushNode(heap, removed_node);
            }
            destroyNode(&new_node);
            return false;
        }
    }
    // push new node
    const bool heap_full = !pushNode(heap, new_node);
    if (heap_full) destroyNode(&new_node);
    return heap_full;
}

static int getHCost(const Node* new_node, const Node* end_node) {
    const int x_dist = abs(new_node->pos.x - end_node->pos.x);
    const int y_dist = abs(new_node->pos.y - end_node->pos.y);
    return min(x_dist, y_dist) * DIAGONAL_DIST + (max(x_dist, y_dist) - min(x_dist, y_dist)) * CARDINAL_DIST;
}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Entity Path Functions
 *----------------------------------------------------------------------------------------------------------------------
 */


bool initEntityPath(EntityPath** path, Node* end_node) {
    if (path == NULL || end_node == NULL) return false;

    *path = NULL;
    *path = malloc(sizeof(EntityPath));
    if (*path == NULL) {
        printf("Error allocating memory for EntityPath.\n");
        return false;
    }
    (*path)->start_node = NULL;
    (*path)->size = 0;

    uint16_t size = 1;
    Node* current_node = end_node;
    while (current_node->parent_node != NULL) {
        size++;
        current_node = current_node->parent_node;
        if (size > MAX_PATH_SIZE) {
            destroyEntityPath(path);
            return false;
        }
    }

    Node* path_array[size];
    current_node = end_node;
    for (int i = size - 1; i >= 0; i--) {
        path_array[i] = current_node;
        if (current_node->parent_node != NULL) {
            current_node = current_node->parent_node;
        }
    }

    PathNode* start_path_node = malloc(sizeof(PathNode));
    if (start_path_node == NULL) {
        printf("Error allocating memory for start_path_node.\n");
        destroyEntityPath(path);
        return false;
    }
    start_path_node->next_node = NULL;

    (*path)->start_node = start_path_node;
    (*path)->size = 1;
    PathNode* current_path_node = start_path_node;
    for (int i = 0; i < size; i++) {
        current_path_node->pos = path_array[i]->pos;
        if (i < size - 1) {
            PathNode* new_node = malloc(sizeof(PathNode));
            if (new_node == NULL) {
                printf("Error allocating memory for new_node.\n");
                destroyEntityPath(path);
                return false;
            }
            new_node->next_node = NULL;
            current_path_node->next_node = new_node;
            current_path_node = new_node;
            (*path)->size++;
        }
    }
    return true;
}

void destroyEntityPath(EntityPath** path) {
    if (path == NULL || *path == NULL) return;

    PathNode* current = (*path)->start_node;
    while (current != NULL) {
        PathNode* next = current->next_node;
        free(current);
        current = next;
    }
    free(*path);
    *path = NULL;
}

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Min Heap Functions
 *----------------------------------------------------------------------------------------------------------------------
 */

static bool initMinHeap(MinHeap** min_heap) {
    if (min_heap == NULL) return false;
    *min_heap = malloc(sizeof(MinHeap));
    if (*min_heap == NULL) {
        printf("Error allocating memory for MinHeap.\n");
        return false;
    }
    for (int i = 0; i < MAX_NUM_NODES; i++) {
        (*min_heap)->nodes[i] = NULL;
    }
    (*min_heap)->size = 0;
    return true;
}

static void destroyMinHeap(MinHeap** min_heap) {
    if (min_heap == NULL || *min_heap == NULL) return;
    for (int i = 0; i < (*min_heap)->size; i++) {
        destroyNode(&(*min_heap)->nodes[i]);
    }
    free(*min_heap);
    *min_heap = NULL;
}

bool pushNode(MinHeap* min_heap, Node* new_node) {
    if (min_heap == NULL || new_node == NULL) return false;
    if (min_heap->size >= MAX_NUM_NODES) return false;

    min_heap->nodes[min_heap->size] = new_node;
    heapSiftUp(min_heap, min_heap->size);
    min_heap->size++;
    return true;
}

Node* popNode(MinHeap* min_heap) {
    if (min_heap == NULL) return NULL;
    if (min_heap->size <= 0) return NULL;

    Node* out_node = min_heap->nodes[0];
    min_heap->size--;
    if (min_heap->size > 0) {
        min_heap->nodes[0] = min_heap->nodes[min_heap->size];
        heapSiftDown(min_heap, 0);
    }
    return out_node;
}

Node* removeNode(MinHeap* min_heap, const int node_index) {
    if (min_heap == NULL) return NULL;
    if (node_index < 0 || node_index >= min_heap->size) return NULL;

    Node* out_node = min_heap->nodes[node_index];
    min_heap->size--;
    if (node_index < min_heap->size) {
        min_heap->nodes[node_index] = min_heap->nodes[min_heap->size];
        const int parent = (node_index - 1) / 2;
        if (node_index > 0 && min_heap->nodes[node_index]->f_cost < min_heap->nodes[parent]->f_cost) {
            heapSiftUp(min_heap, node_index);
        } else {
            heapSiftDown(min_heap, node_index);
        }
    }
    return out_node;
}

static void swapNodes(Node** node1, Node** node2) {
    Node *temp = *node1;
    *node1 = *node2;
    *node2 = temp;
}

static void heapSiftUp(MinHeap* min_heap, int index) {
    while (index > 0) {
        const int parent = (index - 1) / 2;
        if (min_heap->nodes[index]->f_cost < min_heap->nodes[parent]->f_cost) {
            swapNodes(&min_heap->nodes[index], &min_heap->nodes[parent]);
            index = parent;
        } else {
            break;
        }
    }
}

static void heapSiftDown(MinHeap* min_heap, int index) {
    while (true) {
        int smallest = index;
        const int left = 2 * index + 1;
        const int right = 2 * index + 2;
        if (left < min_heap->size && min_heap->nodes[left]->f_cost < min_heap->nodes[smallest]->f_cost) {
            smallest = left;
        }
        if (right < min_heap->size && min_heap->nodes[right]->f_cost < min_heap->nodes[smallest]->f_cost) {
            smallest = right;
        }
        if (smallest != index) {
            swapNodes(&min_heap->nodes[index], &min_heap->nodes[smallest]);
            index = smallest;
        } else {
            break;
        }
    }
}