#ifndef AFLICKEROFSTILLNESS_CHECKPOINT_PAINTER_H
#define AFLICKEROFSTILLNESS_CHECKPOINT_PAINTER_H
#include "../program_data.h"

typedef struct {
    Label* page_label;
    Button* back_button;
    Button* next_button;
    Button* done_button;
}CheckpointPainter;

bool initCheckpointPainter(CheckpointPainter** checkpoint_painter);

void destroyCheckpointPainter(CheckpointPainter** checkpoint_painter);

void paintCheckpoint(const CheckpointPainter* checkpoint_painter, SDL_Renderer* renderer, const Checkpoint* checkpoint);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Event handling
 *----------------------------------------------------------------------------------------------------------------------
 */

void checkpointMousePressed(const CheckpointPainter* checkpoint_painter, SDL_FPoint mouse_pos, const Checkpoint* checkpoint);

void checkpointMouseReleased(const CheckpointPainter* checkpoint_painter, SDL_FPoint mouse_pos, Checkpoint* checkpoint,
    const GameData* game_data, SDL_Window* window);

void checkpointMouseDragged(const CheckpointPainter* checkpoint_painter, SDL_FPoint mouse_pos);

#endif //AFLICKEROFSTILLNESS_CHECKPOINT_PAINTER_H
