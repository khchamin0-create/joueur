#include "../include/player.h"
#include <math.h>

static void anim_reset(Animation *anim) {
    anim->timer = 0.0f;
    anim->current_frame = 0;
}

static void anim_update(Animation *anim, float dt) {
    anim->timer += dt;
    while (anim->timer >= anim->frame_time) {
        anim->timer -= anim->frame_time;
        anim->current_frame = (anim->current_frame + 1) % anim->frame_count;
    }
}

void player_init(Player *player) {
    player->body = (SDL_FRect){140.0f, 430.0f, 70.0f, 110.0f};
    player->vel_x = 0.0f;
    player->vel_y = 0.0f;
    player->target_vel_x = 0.0f;
    player->facing = 1;
    player->hp = PLAYER_MAX_HP;
    player->alive = true;
    player->on_ground = true;
    player->is_climbing = false;
    player->climb_speed = 220.0f;
    player->jump_strength = 610.0f;

    player->is_attacking = false;
    player->attack_timer = 0.0f;
    player->attack_duration = 0.45f;
    player->attack_cooldown = 0.60f;
    player->cooldown_timer = 0.0f;
    player->attack_has_hit = false;

    player->invuln_timer = 0.0f;
    player->knockback_x = 0.0f;
    player->knockback_y = 0.0f;
    player->attack_damage = 18;
    player->ranged_damage = 12;
    player->ranged_cooldown = 0.45f;
    player->ranged_timer = 0.0f;
    player->speed_boost_timer = 0.0f;
    player->power_boost_timer = 0.0f;
    player->jump_boost_timer = 0.0f;
    player->shield_timer = 0.0f;

    player->state = ANIM_IDLE;
    player->idle_anim = (Animation){4, 0.20f, 0.0f, 0};
    player->walk_anim = (Animation){6, 0.10f, 0.0f, 0};
    player->attack_anim = (Animation){5, 0.09f, 0.0f, 0};
}

void player_handle_input(Player *player, const Uint8 *keys) {
    float move_speed = PLAYER_SPEED;
    if (!player->alive) {
        return;
    }
    if (player->speed_boost_timer > 0.0f) {
        move_speed *= 1.45f;
    }

    player->target_vel_x = 0.0f;
    if (!player->is_attacking) {
        if (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]) {
            player->target_vel_x = -move_speed;
            player->facing = -1;
        }
        if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) {
            player->target_vel_x = move_speed;
            player->facing = 1;
        }
        if ((keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) && player->on_ground && !player->is_climbing) {
            player->vel_y = -player->jump_strength;
            player->on_ground = false;
        }
    }

    /* Ladder area in center of arena for the demo. */
    {
        bool in_ladder_zone = (player->body.x + player->body.w * 0.5f > 585.0f &&
                               player->body.x + player->body.w * 0.5f < 695.0f);
        bool climb_input = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN];
        if (!player->is_attacking && in_ladder_zone && climb_input) {
            player->is_climbing = true;
        } else if (!in_ladder_zone || (!keys[SDL_SCANCODE_W] && !keys[SDL_SCANCODE_UP] &&
                                       !keys[SDL_SCANCODE_S] && !keys[SDL_SCANCODE_DOWN])) {
            player->is_climbing = false;
        }
    }
}

void player_update(Player *player, float dt) {
    const float floor_y = 540.0f - player->body.h;
    const float accel = 2200.0f;
    const float decel = 2400.0f;
    if (!player->alive) {
        return;
    }

    if (player->cooldown_timer > 0.0f) {
        player->cooldown_timer -= dt;
        if (player->cooldown_timer < 0.0f) {
            player->cooldown_timer = 0.0f;
        }
    }
    if (player->ranged_timer > 0.0f) {
        player->ranged_timer -= dt;
        if (player->ranged_timer < 0.0f) player->ranged_timer = 0.0f;
    }
    if (player->speed_boost_timer > 0.0f) player->speed_boost_timer -= dt;
    if (player->power_boost_timer > 0.0f) player->power_boost_timer -= dt;
    if (player->jump_boost_timer > 0.0f) player->jump_boost_timer -= dt;
    if (player->shield_timer > 0.0f) player->shield_timer -= dt;
    player->jump_strength = (player->jump_boost_timer > 0.0f) ? 760.0f : 610.0f;

    if (player->invuln_timer > 0.0f) {
        player->invuln_timer -= dt;
        if (player->invuln_timer < 0.0f) {
            player->invuln_timer = 0.0f;
        }
    }

    if (player->target_vel_x != 0.0f) {
        if (player->vel_x < player->target_vel_x) {
            player->vel_x += accel * dt;
            if (player->vel_x > player->target_vel_x) player->vel_x = player->target_vel_x;
        } else if (player->vel_x > player->target_vel_x) {
            player->vel_x -= accel * dt;
            if (player->vel_x < player->target_vel_x) player->vel_x = player->target_vel_x;
        }
    } else {
        if (player->vel_x > 0.0f) {
            player->vel_x -= decel * dt;
            if (player->vel_x < 0.0f) player->vel_x = 0.0f;
        } else if (player->vel_x < 0.0f) {
            player->vel_x += decel * dt;
            if (player->vel_x > 0.0f) player->vel_x = 0.0f;
        }
    }

    if (player->is_climbing) {
        const Uint8 *keys = SDL_GetKeyboardState(NULL);
        player->vel_y = 0.0f;
        if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) {
            player->vel_y = -player->climb_speed;
        }
        if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) {
            player->vel_y = player->climb_speed;
        }
    } else {
        player->vel_y += 1650.0f * dt;
        if (player->vel_y > 920.0f) {
            player->vel_y = 920.0f;
        }
    }

    player->body.x += (player->vel_x + player->knockback_x) * dt;
    player->body.y += (player->vel_y + player->knockback_y) * dt;

    player->knockback_x *= 0.84f;
    player->knockback_y *= 0.84f;
    if (fabsf(player->knockback_x) < 2.0f) {
        player->knockback_x = 0.0f;
    }

    if (player->body.x < 0.0f) {
        player->body.x = 0.0f;
    }
    if (player->body.y < 190.0f) {
        player->body.y = 190.0f;
        if (player->vel_y < 0.0f) player->vel_y = 0.0f;
    }
    if (player->body.y >= floor_y) {
        player->body.y = floor_y;
        player->vel_y = 0.0f;
        player->on_ground = true;
    } else {
        player->on_ground = false;
    }

    if (player->is_attacking) {
        player->attack_timer += dt;
        anim_update(&player->attack_anim, dt);
        if (player->attack_timer >= player->attack_duration) {
            player->is_attacking = false;
            player->attack_timer = 0.0f;
            player->attack_has_hit = false;
            anim_reset(&player->attack_anim);
        }
        player->state = ANIM_ATTACK;
    } else if (fabsf(player->vel_x) > 8.0f || player->is_climbing) {
        player->state = ANIM_WALK;
        anim_update(&player->walk_anim, dt);
        anim_reset(&player->idle_anim);
    } else {
        player->state = ANIM_IDLE;
        anim_update(&player->idle_anim, dt);
        anim_reset(&player->walk_anim);
    }
}

void player_take_damage(Player *player, int damage, float source_x) {
    if (!player->alive || player->invuln_timer > 0.0f) {
        return;
    }
    if (player->shield_timer > 0.0f) {
        damage /= 2;
        if (damage < 1) damage = 1;
    }

    player->hp -= damage;
    if (player->hp <= 0) {
        player->hp = 0;
        player->alive = false;
    }
    player->invuln_timer = 0.35f;
    player->knockback_x = (player->body.x > source_x) ? 290.0f : -290.0f;
}

Hitbox player_get_attack_hitbox(const Player *player) {
    Hitbox hb = {0};
    if (!player->is_attacking || !player->alive) {
        return hb;
    }

    int frame = player->attack_anim.current_frame;
    if (frame >= 2 && frame <= 3) {
        hb.active = true;
        hb.rect.h = player->body.h * 0.65f;
        hb.rect.w = 62.0f;
        hb.rect.y = player->body.y + 20.0f;
        if (player->facing > 0) {
            hb.rect.x = player->body.x + player->body.w - 4.0f;
        } else {
            hb.rect.x = player->body.x - hb.rect.w + 4.0f;
        }
    }
    return hb;
}

SDL_Rect player_get_render_rect(const Player *player) {
    SDL_Rect rect = {(int)player->body.x, (int)player->body.y, (int)player->body.w, (int)player->body.h};
    return rect;
}

int player_get_attack_frame(const Player *player) {
    return player->attack_anim.current_frame;
}

void player_apply_random_gift(Player *player, int gift_type) {
    switch (gift_type) {
        case 0:
            player->speed_boost_timer = 7.0f;
            break;
        case 1:
            player->power_boost_timer = 8.0f;
            break;
        case 2:
            player->jump_boost_timer = 8.0f;
            break;
        case 3:
            player->shield_timer = 7.0f;
            break;
        case 4:
            player->hp += 25;
            if (player->hp > PLAYER_MAX_HP) player->hp = PLAYER_MAX_HP;
            break;
        default:
            break;
    }
}
