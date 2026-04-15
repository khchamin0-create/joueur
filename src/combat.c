#include "../include/combat.h"

bool combat_rects_intersect(const SDL_FRect *a, const SDL_FRect *b) {
    return (a->x < b->x + b->w &&
            a->x + a->w > b->x &&
            a->y < b->y + b->h &&
            a->y + a->h > b->y);
}

void combat_handle_player_vs_npc(Player *player, NPC *npc) {
    if (!player->alive || !npc->alive || player->attack_has_hit) {
        return;
    }

    Hitbox atk = player_get_attack_hitbox(player);
    if (atk.active && combat_rects_intersect(&atk.rect, &npc->body)) {
        int dmg = player->attack_damage;
        if (player->power_boost_timer > 0.0f) dmg += 8;
        npc_take_damage(npc, dmg, player->body.x);
        player->attack_has_hit = true;
    }
}

void combat_handle_npc_vs_player(NPC *npc, Player *player) {
    if (!npc->alive || !player->alive || npc->attack_has_hit) {
        return;
    }

    Hitbox atk = npc_get_attack_hitbox(npc);
    if (atk.active && combat_rects_intersect(&atk.rect, &player->body)) {
        player_take_damage(player, 8, npc->body.x);
        npc->attack_has_hit = true;
    }
}
