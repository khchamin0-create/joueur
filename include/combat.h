#ifndef COMBAT_H
#define COMBAT_H

#include "npc.h"
#include "player.h"

bool combat_rects_intersect(const SDL_FRect *a, const SDL_FRect *b);
void combat_handle_player_vs_npc(Player *player, NPC *npc);
void combat_handle_npc_vs_player(NPC *npc, Player *player);

#endif
