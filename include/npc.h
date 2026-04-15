#ifndef NPC_H
#define NPC_H

#include "game.h"
#include "player.h"

typedef enum NPCState {
    NPC_IDLE = 0,
    NPC_PATROL = 1,
    NPC_CHASE = 2,
    NPC_ATTACK = 3,
    NPC_INVESTIGATE = 4
} NPCState;

typedef struct NPC {
    SDL_FRect body;
    float vel_x;
    float target_vel_x;
    int facing;
    int hp;
    bool alive;

    bool is_attacking;
    float attack_timer;
    float attack_duration;
    float attack_cooldown;
    float cooldown_timer;
    bool attack_has_hit;

    float aggro_range;
    float attack_range;

    float invuln_timer;
    float knockback_x;
    float patrol_left;
    float patrol_right;
    int patrol_dir;
    float state_timer;
    float investigate_timer;
    float investigate_target_x;
    float last_seen_player_x;
    NPCState ai_state;
    float world_min_x;
    float world_max_x;

    AnimState state;
    Animation idle_anim;
    Animation walk_anim;
    Animation attack_anim;
} NPC;

void npc_init(NPC *npc);
void npc_update(NPC *npc, const Player *player, float dt);
void npc_take_damage(NPC *npc, int damage, float source_x);
void npc_force_investigate(NPC *npc, float world_x);
Hitbox npc_get_attack_hitbox(const NPC *npc);
SDL_Rect npc_get_render_rect(const NPC *npc);
int npc_get_attack_frame(const NPC *npc);

#endif
