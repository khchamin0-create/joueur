#ifndef PLAYER_H
#define PLAYER_H

#include "game.h"

typedef struct Player {
    SDL_FRect body;
    float vel_x;
    float vel_y;
    float target_vel_x;
    int facing;
    int hp;
    bool alive;
    bool on_ground;
    bool is_climbing;
    float climb_speed;
    float jump_strength;

    bool is_attacking;
    float attack_timer;
    float attack_duration;
    float attack_cooldown;
    float cooldown_timer;
    bool attack_has_hit;

    float invuln_timer;
    float knockback_x;
    float knockback_y;
    int attack_damage;
    int ranged_damage;
    float ranged_cooldown;
    float ranged_timer;
    float speed_boost_timer;
    float power_boost_timer;
    float jump_boost_timer;
    float shield_timer;

    AnimState state;
    Animation idle_anim;
    Animation walk_anim;
    Animation attack_anim;
} Player;

void player_init(Player *player);
void player_handle_input(Player *player, const Uint8 *keys);
void player_update(Player *player, float dt);
void player_take_damage(Player *player, int damage, float source_x);
Hitbox player_get_attack_hitbox(const Player *player);
SDL_Rect player_get_render_rect(const Player *player);
int player_get_attack_frame(const Player *player);
void player_apply_random_gift(Player *player, int gift_type);

#endif
