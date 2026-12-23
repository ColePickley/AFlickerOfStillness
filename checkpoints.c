#include "checkpoints.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "constants.h"
#include "painting_logic/painter.h"

bool initPageLabel(Label** label, const SDL_FRect rect, const char* text, const int alignment,
        const SDL_Color color) {
    const LabelStyleData style_data = {.border_thickness = 2, .bevel_radius = 5, .border_color = color};
    LabelTextData text_data;
    if (!setLabelTextData(&text_data, text, FONT_PIXELOID, DIALOGUE_FONT_SIZE,
            DIALOGUE_LINE_SPACING, 2, 5,ALIGN_CENTER,
            alignment, color)) {
        return false;
    }
    const SDL_Color fill_color = {.r = 0, .g = 0, .b = 0, .a = 100};
    if (!initLabel(label, rect, fill_color, style_data, text_data)) {
        return false;
    }
    return true;
}

bool initCheckpointPage(CheckpointPage** checkpoint_page, Label* page_labels[MAX_NUM_PAGE_LABELS],
        CheckpointPage* prev_page, CheckpointPage* next_page) {
    if (checkpoint_page == NULL) return false;
    *checkpoint_page = malloc(sizeof(CheckpointPage));
    if (*checkpoint_page == NULL) {
        printf("Failed to allocate CheckpointPage.\n");
        return false;
    }

    for (int i = 0; i < MAX_NUM_PAGE_LABELS; i++) {
        (*checkpoint_page)->page_labels[i] = page_labels != NULL ? page_labels[i] : NULL;
    }
    (*checkpoint_page)->prev_page = prev_page;
    (*checkpoint_page)->next_page = next_page;
    return true;
}

void destroyCheckpointPage(CheckpointPage** checkpoint_page) {
    if (checkpoint_page == NULL || *checkpoint_page == NULL) {
        printf("Failed to destroy CheckpointPage. CheckpointPage is NULL\n");
        return;
    }
    for (int i = 0; i < MAX_NUM_PAGE_LABELS; i++) {
        if ((*checkpoint_page)->page_labels[i] != NULL) {
            destroyLabel(&(*checkpoint_page)->page_labels[i]);
        }
    }
    free(*checkpoint_page);
    *checkpoint_page = NULL;
}

bool initCheckpoint(Checkpoint** checkpoint, const int x, const int y, CheckpointPage* start_page) {
    if (checkpoint == NULL || start_page == NULL) {
        return false;
    }
    *checkpoint = malloc(sizeof(Checkpoint));
    if (*checkpoint == NULL) {
        printf("Failed to allocate Checkpoint.\n");
        return false;
    }
    (*checkpoint)->x = x;
    (*checkpoint)->y = y;
    (*checkpoint)->activation_time = 0;
    (*checkpoint)->current_page = start_page;
    (*checkpoint)->start_page = start_page;
    return true;
}

void destroyCheckpoint(Checkpoint** checkpoint) {
    if (checkpoint == NULL || *checkpoint == NULL) {
        printf("Failed to destroy Checkpoint: Checkpoint is NULL\n");
        return;
    }
    CheckpointPage* current_page = (*checkpoint)->start_page;
    while (current_page != NULL) {
        CheckpointPage* next_page = current_page->next_page;
        destroyCheckpointPage(&current_page);
        current_page = next_page;
    }
    free(*checkpoint);
    *checkpoint = NULL;
}

bool initCheckpointQueue(CheckpointQueue** checkpoint_queue) {
    if (checkpoint_queue == NULL) {
        printf("Failed to initialize CheckpointQueue: Invalid Pointer\n");
        return false;
    }
    *checkpoint_queue = malloc(sizeof(CheckpointQueue));
    if (*checkpoint_queue == NULL) {
        printf("Failed to allocate CheckpointQueue.\n");
        return false;
    }
    (*checkpoint_queue)->front = NULL;
    (*checkpoint_queue)->back = NULL;
    (*checkpoint_queue)->num_checkpoints = 0;
    return true;
}

void destroyCheckpointQueue(CheckpointQueue** checkpoint_queue) {
    if (checkpoint_queue == NULL || *checkpoint_queue == NULL) {
        printf("Failed to destroy CheckpointQueue: CheckpointQueue is NULL\n");
        return;
    }
    while (!isEmptyCheckpointQueue(*checkpoint_queue)) {
        Checkpoint* checkpoint = dequeueCheckpoint(*checkpoint_queue);
        destroyCheckpoint(&checkpoint);
    }
    free(*checkpoint_queue);
    *checkpoint_queue = NULL;
}

bool enqueueCheckpoint(CheckpointQueue* queue, Checkpoint* checkpoint) {
    if (queue == NULL) {
        printf("Failed to enqueue Checkpoint: CheckpointQueue is NULL \n");
        return false;
    }
    if (checkpoint == NULL) {
        printf("Failed to enqueue Checkpoint: Checkpoint is NULL \n");
        return false;
    }
    if (queue->num_checkpoints >= MAX_NUM_CHECKPOINTS) {
        printf("Failed to enqueue Checkpoint. CheckpointQueue is full.\n");
        return false;
    }
    CheckpointQueueNode* new_node = malloc(sizeof(CheckpointQueueNode));
    if (new_node == NULL) {
        printf("Failed to allocate CheckpointQueueNode.\n");
        return false;
    }
    new_node->checkpoint = checkpoint;
    new_node->next = NULL;
    if (queue->back == NULL) {
        queue->front = new_node;
        queue->back = new_node;
    } else {
        queue->back->next = new_node;
        queue->back = new_node;
    }
    queue->num_checkpoints++;
    return true;
}

Checkpoint* dequeueCheckpoint(CheckpointQueue* queue) {
    if (queue == NULL) {
        printf("Failed to dequeue Checkpoint: CheckpointQueue is NULL \n");
        return NULL;
    }
    if (isEmptyCheckpointQueue(queue)) {
        printf("Failed to dequeue Checkpoint. CheckpointQueue is empty.\n");
        return NULL;
    }
    CheckpointQueueNode* temp_node = queue->front;
    Checkpoint* front_checkpoint = temp_node->checkpoint;
    queue->front = queue->front->next;
    if (queue->front == NULL) {
        queue->back = NULL;
    }
    free(temp_node);
    queue->num_checkpoints--;
    return front_checkpoint;
}

Checkpoint* peekCheckpoint(const CheckpointQueue* queue) {
    if (queue == NULL) {
        printf("Failed to peek Checkpoint: CheckpointQueue is NULL \n");
        return NULL;
    }
    if (isEmptyCheckpointQueue(queue)) {
        return NULL;
    }
    return queue->front->checkpoint;
}

bool isEmptyCheckpointQueue(const CheckpointQueue* queue) {
    if (queue == NULL) return true;
    return queue->front == NULL;
}