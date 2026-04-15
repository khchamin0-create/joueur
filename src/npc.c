#include "../include/npc.h"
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

void npc_init(NPC *npc) {
    npc->body = (SDL_FRect){940.0f, 430.0f, 70.0f, 110.0f};
    npc->vel_x = 0.0f;
    npc->target_vel_x = 0.0f;
    npc->facing = -1;
    npc->hp = 60;
    npc->alive = true;

    npc->is_attacking = false;
    npc->attack_timer = 0.0f;
    npc->attack_duration = 0.50f;
    npc->attack_cooldown = 0.95f;
    npc->cooldown_timer = 0.0f;
    npc->attack_has_hit = false;
    npc->aggro_range = 460.0f;
    npc->attack_range = 80.0f;

    npc->invuln_timer = 0.0f;
    npc->knockback_x = 0.0f;
    npc->patrol_left = 760.0f;
    npc->patrol_right = 1130.0f;
    npc->patrol_dir = -1;
    npc->state_timer = 0.8f;
    npc->investigate_timer = 0.0f;
    npc->investigate_target_x = npc->body.x;
    npc->last_seen_player_x = npc->body.x;
    npc->ai_state = NPC_IDLE;
    npc->world_min_x = 0.0f;
    npc->world_max_x = 4200.0f;

    npc->state = ANIM_IDLE;
    npc->idle_anim = (Animation){4, 0.22f, 0.0f, 0};
    npc->walk_anim = (Animation){6, 0.12f, 0.0f, 0};
    npc->attack_anim = (Animation){5, 0.10f, 0.0f, 0};
}

static void npc_set_ai_state(NPC *npc, NPCState state) {
    if (npc->ai_state == state) {
        return;
    }
    npc->ai_state = state;
    if (state == NPC_IDLE) {
        npc->state_timer = 0.65f;
    } else if (state == NPC_INVESTIGATE) {
        npc->investigate_timer = 1.4f;
    }
}

static void npc_apply_velocity_smoothing(NPC *npc, float dt) {
    const float accel = 1100.0f;
    const float decel = 1400.0f;
    if (npc->target_vel_x != 0.0f) {
        if (npc->vel_x < npc->target_vel_x) {
            npc->vel_x += accel * dt;
            if (npc->vel_x > npc->target_vel_x) npc->vel_x = npc->target_vel_x;
        } else if (npc->vel_x > npc->target_vel_x) {
            npc->vel_x -= accel * dt;
            if (npc->vel_x < npc->target_vel_x) npc->vel_x = npc->target_vel_x;
        }
    } else {
        if (npc->vel_x > 0.0f) {
            npc->vel_x -= decel * dt;
            if (npc->vel_x < 0.0f) npc->vel_x = 0.0f;
        } else if (npc->vel_x < 0.0f) {
            npc->vel_x += decel * dt;
            if (npc->vel_x > 0.0f) npc->vel_x = 0.0f;
        }
    }
}

void npc_update(NPC *npc, const Player *player, float dt) {
    if (!npc->alive) {
        return;
    }

    if (npc->cooldown_timer > 0.0f) {
        npc->cooldown_timer -= dt;
        if (npc->cooldown_timer < 0.0f) {
            npc->cooldown_timer = 0.0f;
        }
    }
    if (npc->invuln_timer > 0.0f) {
        npc->invuln_timer -= dt;
        if (npc->invuln_timer < 0.0f) {
            npc->invuln_timer = 0.0f;
        }
    }

    float player_center_x = player->body.x + player->body.w * 0.5f;
    float npc_center_x = npc->body.x + npc->body.w * 0.5f;
    float dist = player_center_x - npc_center_x;
    float abs_dist = fabsf(dist);
    bool can_see_player = (player->alive && abs_dist <= npc->aggro_range);
    bool in_attack_range = (abs_dist <= npc->attack_range);
    npc->target_vel_x = 0.0f;

    if (npc->is_attacking) {
        npc->attack_timer += dt;
        anim_update(&npc->attack_anim, dt);
        if (npc->attack_timer >= npc->attack_duration) {
            npc->is_attacking = false;
            npc->attack_timer = 0.0f;
            npc->attack_has_hit = false;
            anim_reset(&npc->attack_anim);
        }
        npc->ai_state = NPC_ATTACK;
        npc->state = ANIM_ATTACK;
    } else if (can_see_player) {
        npc->last_seen_player_x = player_center_x;
        npc->facing = (dist >= 0.0f) ? 1 : -1;
        if (in_attack_range && npc->cooldown_timer <= 0.0f) {
            npc_set_ai_state(npc, NPC_ATTACK);
            npc->is_attacking = true;
            npc->attack_timer = 0.0f;
            npc->cooldown_timer = npc->attack_cooldown;
            anim_reset(&npc->attack_anim);
            npc->state = ANIM_ATTACK;
        } else {
            npc_set_ai_state(npc, NPC_CHASE);
            npc->target_vel_x = (dist > 0.0f) ? NPC_SPEED : -NPC_SPEED;
            npc->state = ANIM_WALK;
        }
    } else {
        if (npc->ai_state == NPC_CHASE || npc->ai_state == NPC_ATTACK) {
            npc->investigate_target_x = npc->last_seen_player_x - (npc->body.w * 0.5f);
            npc_set_ai_state(npc, NPC_INVESTIGATE);
        }

        if (npc->ai_state == NPC_IDLE) {
            npc->state_timer -= dt;
            npc->state = ANIM_IDLE;
            if (npc->state_timer <= 0.0f) {
                npc_set_ai_state(npc, NPC_PATROL);
            }
        }

        if (npc->ai_state == NPC_PATROL) {
            if (npc->body.x <= npc->patrol_left) {
                npc->patrol_dir = 1;
            } else if (npc->body.x + npc->body.w >= npc->patrol_right) {
                npc->patrol_dir = -1;
            }
            npc->facing = npc->patrol_dir;
            npc->target_vel_x = npc->patrol_dir * (NPC_SPEED * 0.60f);
            npc->state = ANIM_WALK;
        } else if (npc->ai_state == NPC_INVESTIGATE) {
            float inv_dist = npc->investigate_target_x - npc->body.x;
            float abs_inv = fabsf(inv_dist);
            npc->investigate_timer -= dt;
            if (abs_inv > 8.0f && npc->investigate_timer > 0.0f) {
                npc->target_vel_x = (inv_dist > 0.0f) ? (NPC_SPEED * 0.75f) : -(NPC_SPEED * 0.75f);
                npc->facing = (inv_dist > 0.0f) ? 1 : -1;
                npc->state = ANIM_WALK;
            } else {
                npc_set_ai_state(npc, NPC_IDLE);
                npc->state = ANIM_IDLE;
            }
        }
    }

    npc_apply_velocity_smoothing(npc, dt);

    if (!npc->is_attacking && fabsf(npc->vel_x) > 3.0f) {
        npc->state = ANIM_WALK;
        anim_update(&npc->walk_anim, dt);
        anim_reset(&npc->idle_anim);
    } else if (!npc->is_attacking) {
        npc->target_vel_x = 0.0f;
        npc->state = ANIM_IDLE;
        anim_update(&npc->idle_anim, dt);
        anim_reset(&npc->walk_anim);
    }

    npc->body.x += (npc->vel_x + npc->knockback_x) * dt;
    npc->knockback_x *= 0.85f;
    if (fabsf(npc->knockback_x) < 2.0f) {
        npc->knockback_x = 0.0f;
    }

    if (npc->body.x < npc->world_min_x) {
        npc->body.x = npc->world_min_x;
    }
    if (npc->body.x + npc->body.w > npc->world_max_x) {
        npc->body.x = npc->world_max_x - npc->body.w;
    }
}

void npc_take_damage(NPC *npc, int damage, float source_x) {
    if (!npc->alive || npc->invuln_timer > 0.0f) {
        return;
    }

    npc->hp -= damage;
    if (npc->hp <= 0) {
        npc->hp = 0;
        npc->alive = false;
    }
    npc->invuln_timer = 0.25f;
    npc->knockback_x = (npc->body.x > source_x) ? 280.0f : -280.0f;
}

void npc_force_investigate(NPC *npc, float world_x) {
    if (!npc->alive || npc->is_attacking) {
        return;
    }
    npc->investigate_target_x = world_x - (npc->body.w * 0.5f);
    npc_set_ai_state(npc, NPC_INVESTIGATE);
}

Hitbox npc_get_attack_hitbox(const NPC *npc) {
    Hitbox hb = {0};
    if (!npc->is_attacking || !npc->alive) {
        return hb;
    }
    int frame = npc->attack_anim.current_frame;
    if (frame >= 2 && frame <= 3) {
        hb.active = true;
        hb.rect.h = npc->body.h * 0.60f;
        hb.rect.w = 60.0f;
        hb.rect.y = npc->body.y + 25.0f;
        if (npc->facing > 0) {
            hb.rect.x = npc->body.x + npc->body.w - 3.0f;
        } else {
            hb.rect.x = npc->body.x - hb.rect.w + 3.0f;
        }
    }
    return hb;
}

SDL_Rect npc_get_render_rect(const NPC *npc) {
    SDL_Rect rect = {(int)npc->body.x, (int)npc->body.y, (int)npc->body.w, (int)npc->body.h};
    return rect;
}

int npc_get_attack_frame(const NPC *npc) {
    return npc->attack_anim.current_frame;
}
