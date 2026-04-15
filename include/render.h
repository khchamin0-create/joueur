#ifndef RENDER_H
#define RENDER_H

#include "npc.h"
#include "player.h"

bool render_init_assets(SDL_Renderer *renderer);
void render_destroy_assets(void);
void render_set_camera_x(float camera_x);
void draw_health_bar(SDL_Renderer *renderer, int x, int y, int current_hp, int max_hp, int width, int height);
void render_player(SDL_Renderer *renderer, const Player *player);
void render_npc(SDL_Renderer *renderer, const NPC *npc);

#endif
