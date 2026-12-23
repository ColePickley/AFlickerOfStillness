#ifndef AFLICKEROFSTILLNESS_CHECKPOINTS_H
#define AFLICKEROFSTILLNESS_CHECKPOINTS_H
#include "painting_logic/button.h"
#include "painting_logic/label.h"

#define CHECKPOINT_PAGE_WIDTH 1000
#define CHECKPOINT_PAGE_HEIGHT 600
#define CHECKPOINT_PAGE_X ((WINDOW_WIDTH - CHECKPOINT_PAGE_WIDTH) / 2.0f)
#define CHECKPOINT_PAGE_Y ((WINDOW_HEIGHT - CHECKPOINT_PAGE_HEIGHT) / 2.0f)
#define DIALOGUE_BOX_WIDTH 500
#define DIALOGUE_BOX_SPACING 10
#define DIALOGUE_FONT_SIZE 20
#define DIALOGUE_LINE_SPACING 5
#define MAX_NUM_PAGE_LABELS 10

typedef struct CheckpointPage CheckpointPage;

struct CheckpointPage {
    Label* page_labels[10];
    CheckpointPage* prev_page;
    CheckpointPage* next_page;
};

typedef struct {
    int x;
    int y;
    uint64_t activation_time;
    CheckpointPage* current_page;
    CheckpointPage* start_page;
}Checkpoint;

typedef struct CheckpointQueueNode CheckpointQueueNode;

struct CheckpointQueueNode {
    Checkpoint* checkpoint;
    CheckpointQueueNode* next;
};

typedef struct {
    int num_checkpoints;
    CheckpointQueueNode* front;
    CheckpointQueueNode* back;
}CheckpointQueue;

bool initPageLabel(Label** label, SDL_FRect rect, const char* text, int alignment, SDL_Color color);

bool initCheckpointPage(CheckpointPage** checkpoint_page, Label* page_labels[MAX_NUM_PAGE_LABELS],
    CheckpointPage* prev_page, CheckpointPage* next_page);

void destroyCheckpointPage(CheckpointPage** checkpoint_page);

bool initCheckpoint(Checkpoint** checkpoint, int x, int y, CheckpointPage* start_page);

void destroyCheckpoint(Checkpoint** checkpoint);

bool initCheckpointQueue(CheckpointQueue** checkpoint_queue);

void destroyCheckpointQueue(CheckpointQueue** checkpoint_queue);

bool enqueueCheckpoint(CheckpointQueue* queue, Checkpoint* checkpoint);

Checkpoint* dequeueCheckpoint(CheckpointQueue* queue);

Checkpoint* peekCheckpoint(const CheckpointQueue* queue);

bool isEmptyCheckpointQueue(const CheckpointQueue* queue);

#endif //AFLICKEROFSTILLNESS_CHECKPOINTS_H
