#ifndef AFLICKEROFSTILLNESS_CHECKPOINT_PAINTER_H
#define AFLICKEROFSTILLNESS_CHECKPOINT_PAINTER_H
#include "../program_data.h"

bool initCheckpointPainter(void);

void destroyCheckpointPainter(void);

void paintCheckpoint(SDL_Renderer* renderer, const Checkpoint* checkpoint);

/*
 *----------------------------------------------------------------------------------------------------------------------
 * Event handling
 *----------------------------------------------------------------------------------------------------------------------
 */

void checkpointMousePressed(SDL_FPoint mouse_pos, const Checkpoint* checkpoint);

void checkpointMouseReleased(SDL_FPoint mouse_pos, Checkpoint* checkpoint, const GameData* game_data, SDL_Window* window);

void checkpointMouseDragged(SDL_FPoint mouse_pos);

#endif //AFLICKEROFSTILLNESS_CHECKPOINT_PAINTER_H
