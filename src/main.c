#include "../include/combat.h"
#include "../include/game.h"
#include "../include/npc.h"
#include "../include/player.h"
#include "../include/render.h"
#include <SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef struct Platform {
    SDL_FRect rect;
} Platform;

typedef struct Trap {
    SDL_FRect rect;
    float cooldown;
    float noise_timer;
} Trap;

typedef struct Bomb {
    SDL_FRect rect;
    bool armed;
    bool exploded;
    float trigger_radius;
    float explosion_timer;
    float explosion_radius;
} Bomb;

typedef struct Projectile {
    SDL_FRect rect;
    float vx;
    float life;
    bool active;
} Projectile;

typedef struct Gift {
    SDL_FRect rect;
    int type;
    bool active;
} Gift;

#define WORLD_WIDTH 7800.0f
#define MAX_NPCS 14
#define MAX_PLATFORMS 40
#define MAX_TRAPS 8
#define MAX_PROJECTILES 24
#define MAX_GIFTS 10
#define MAX_BOMBS 10

static void try_start_player_attack(Player *player) {
    if (!player->alive || player->is_attacking || player->cooldown_timer > 0.0f) {
        return;
    }
    player->is_attacking = true;
    player->attack_timer = 0.0f;
    player->cooldown_timer = player->attack_cooldown;
    player->attack_has_hit = false;
    player->attack_anim.current_frame = 0;
    player->attack_anim.timer = 0.0f;
}

static void try_fire_projectile(Player *player, Projectile *projectiles) {
    int i;
    if (!player->alive || player->ranged_timer > 0.0f) {
        return;
    }
    for (i = 0; i < MAX_PROJECTILES; ++i) {
        if (!projectiles[i].active) {
            projectiles[i].active = true;
            projectiles[i].life = 1.9f;
            projectiles[i].rect.w = 20.0f;
            projectiles[i].rect.h = 12.0f;
            projectiles[i].rect.y = player->body.y + 38.0f;
            if (player->facing > 0) {
                projectiles[i].rect.x = player->body.x + player->body.w;
                projectiles[i].vx = 760.0f;
            } else {
                projectiles[i].rect.x = player->body.x - projectiles[i].rect.w;
                projectiles[i].vx = -760.0f;
            }
            player->ranged_timer = player->ranged_cooldown;
            break;
        }
    }
}

static void draw_digit(SDL_Renderer *renderer, int x, int y, int scale, int digit) {
    static const int seg[10][7] = {
        {1,1,1,0,1,1,1}, {0,0,1,0,0,1,0}, {1,0,1,1,1,0,1}, {1,0,1,1,0,1,1}, {0,1,1,1,0,1,0},
        {1,1,0,1,0,1,1}, {1,1,0,1,1,1,1}, {1,0,1,0,0,1,0}, {1,1,1,1,1,1,1}, {1,1,1,1,0,1,1}
    };
    SDL_Rect r;
    if (digit < 0 || digit > 9) return;
    if (seg[digit][0]) { r = (SDL_Rect){x + scale, y, scale * 3, scale}; SDL_RenderFillRect(renderer, &r); }
    if (seg[digit][1]) { r = (SDL_Rect){x, y + scale, scale, scale * 3}; SDL_RenderFillRect(renderer, &r); }
    if (seg[digit][2]) { r = (SDL_Rect){x + scale * 4, y + scale, scale, scale * 3}; SDL_RenderFillRect(renderer, &r); }
    if (seg[digit][3]) { r = (SDL_Rect){x + scale, y + scale * 4, scale * 3, scale}; SDL_RenderFillRect(renderer, &r); }
    if (seg[digit][4]) { r = (SDL_Rect){x, y + scale * 5, scale, scale * 3}; SDL_RenderFillRect(renderer, &r); }
    if (seg[digit][5]) { r = (SDL_Rect){x + scale * 4, y + scale * 5, scale, scale * 3}; SDL_RenderFillRect(renderer, &r); }
    if (seg[digit][6]) { r = (SDL_Rect){x + scale, y + scale * 8, scale * 3, scale}; SDL_RenderFillRect(renderer, &r); }
}

static void draw_number(SDL_Renderer *renderer, int x, int y, int scale, int value, int min_digits) {
    int digits[12];
    int count = 0;
    int i;
    if (value < 0) value = 0;
    do {
        digits[count++] = value % 10;
        value /= 10;
    } while (value > 0 && count < 12);
    while (count < min_digits && count < 12) digits[count++] = 0;
    for (i = count - 1; i >= 0; --i) {
        draw_digit(renderer, x, y, scale, digits[i]);
        x += scale * 6;
    }
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        printf("SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *window = SDL_CreateWindow(
        "SDL2 Mini Game - Player vs NPC",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
    if (!window) {
        printf("SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        printf("SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    Player player;
    NPC npcs[MAX_NPCS];
    Platform platforms[MAX_PLATFORMS];
    Trap traps[MAX_TRAPS];
    Bomb bombs[MAX_BOMBS];
    Projectile projectiles[MAX_PROJECTILES] = {0};
    Gift gifts[MAX_GIFTS];
    int npc_count = 14;
    int platform_count = 0;
    int trap_count = 0;
    int gift_count = 0;
    int bomb_count = 0;
    float camera_x = 0.0f;
    int i;
    int score = 0;
    float run_timer = 0.0f;
    int title_timer_accum = 0;

    srand((unsigned int)time(NULL));
    player_init(&player);
    player.body.x = 80.0f;
    player.body.y = 540.0f - player.body.h;
    for (i = 0; i < npc_count; ++i) {
        npc_init(&npcs[i]);
        npcs[i].body.x = 1200.0f + (float)i * 470.0f;
        npcs[i].body.y = 540.0f - npcs[i].body.h;
        npcs[i].patrol_left = npcs[i].body.x - 120.0f;
        npcs[i].patrol_right = npcs[i].body.x + 140.0f;
        npcs[i].world_max_x = WORLD_WIDTH;
    }
    platforms[platform_count++].rect = (SDL_FRect){420.0f, 470.0f, 170.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){740.0f, 410.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){1050.0f, 350.0f, 140.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){1260.0f, 450.0f, 130.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){1470.0f, 390.0f, 170.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){1740.0f, 320.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){2020.0f, 470.0f, 160.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){2280.0f, 400.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){2550.0f, 330.0f, 170.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){2860.0f, 460.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){3120.0f, 390.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){3360.0f, 320.0f, 170.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){3680.0f, 450.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){3960.0f, 390.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){4250.0f, 320.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){4540.0f, 470.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){4820.0f, 390.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){5100.0f, 310.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){5420.0f, 460.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){5700.0f, 380.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){5990.0f, 310.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){6280.0f, 460.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){6580.0f, 390.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){6880.0f, 320.0f, 180.0f, 16.0f};
    platforms[platform_count++].rect = (SDL_FRect){7200.0f, 450.0f, 220.0f, 16.0f};

    traps[trap_count++].rect = (SDL_FRect){880.0f, 520.0f, 30.0f, 20.0f};
    traps[trap_count++].rect = (SDL_FRect){1620.0f, 520.0f, 30.0f, 20.0f};
    traps[trap_count++].rect = (SDL_FRect){2140.0f, 520.0f, 30.0f, 20.0f};
    traps[trap_count++].rect = (SDL_FRect){3010.0f, 520.0f, 30.0f, 20.0f};
    traps[trap_count++].rect = (SDL_FRect){4620.0f, 520.0f, 30.0f, 20.0f};
    traps[trap_count++].rect = (SDL_FRect){6460.0f, 520.0f, 30.0f, 20.0f};
    for (i = 0; i < trap_count; ++i) {
        traps[i].cooldown = 0.0f;
        traps[i].noise_timer = 0.0f;
    }

    for (i = 0; i < MAX_GIFTS; ++i) {
        gifts[i].active = false;
    }
    gift_count = 10;
    for (i = 0; i < gift_count; ++i) {
        gifts[i].active = true;
        gifts[i].type = rand() % 5;
        gifts[i].rect = (SDL_FRect){650.0f + (float)i * 730.0f, 490.0f - (float)(rand() % 3) * 90.0f, 24.0f, 24.0f};
    }
    bomb_count = 10;
    for (i = 0; i < bomb_count; ++i) {
        bombs[i].rect = (SDL_FRect){980.0f + i * 650.0f, 510.0f - (float)(i % 3) * 95.0f, 28.0f, 28.0f};
        bombs[i].armed = true;
        bombs[i].exploded = false;
        bombs[i].trigger_radius = 78.0f;
        bombs[i].explosion_timer = 0.0f;
        bombs[i].explosion_radius = 130.0f;
    }

    render_init_assets(renderer);

    bool running = true;
    Uint32 prev_ticks = SDL_GetTicks();
    int prev_npc_hp = NPC_MAX_HP;

    while (running) {
        Uint32 now = SDL_GetTicks();
        float dt = (float)(now - prev_ticks) / 1000.0f;
        if (dt > 0.033f) {
            dt = 0.033f;
        }
        prev_ticks = now;
        run_timer += dt;
        title_timer_accum += (int)(dt * 1000.0f);

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = false;
            }
            if (e.type == SDL_KEYDOWN && e.key.repeat == 0) {
                if (e.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
                    running = false;
                } else if (e.key.keysym.scancode == SDL_SCANCODE_SPACE) {
                    try_start_player_attack(&player);
                } else if (e.key.keysym.scancode == SDL_SCANCODE_LCTRL || e.key.keysym.scancode == SDL_SCANCODE_J) {
                    try_fire_projectile(&player, projectiles);
                }
            }
        }

        const Uint8 *keys = SDL_GetKeyboardState(NULL);
        player_handle_input(&player, keys);

        player_update(&player, dt);
        if (player.body.x < 0.0f) player.body.x = 0.0f;
        if (player.body.x > WORLD_WIDTH - player.body.w) player.body.x = WORLD_WIDTH - player.body.w;

        for (i = 0; i < platform_count; ++i) {
            SDL_FRect p = platforms[i].rect;
            if (player.vel_y >= 0.0f &&
                player.body.x + player.body.w > p.x &&
                player.body.x < p.x + p.w &&
                player.body.y + player.body.h >= p.y &&
                player.body.y + player.body.h <= p.y + 22.0f) {
                player.body.y = p.y - player.body.h;
                player.vel_y = 0.0f;
                player.on_ground = true;
            }
        }

        for (i = 0; i < trap_count; ++i) {
            if (traps[i].cooldown > 0.0f) traps[i].cooldown -= dt;
            if (traps[i].noise_timer > 0.0f) traps[i].noise_timer -= dt;
            if (player.body.x + player.body.w > traps[i].rect.x &&
                player.body.x < traps[i].rect.x + traps[i].rect.w &&
                player.body.y + player.body.h > traps[i].rect.y &&
                player.body.y < traps[i].rect.y + traps[i].rect.h &&
                traps[i].cooldown <= 0.0f) {
                traps[i].cooldown = 2.0f;
                traps[i].noise_timer = 0.65f;
                for (int k = 0; k < npc_count; ++k) {
                    npc_force_investigate(&npcs[k], traps[i].rect.x);
                }
            }
        }

        for (i = 0; i < gift_count; ++i) {
            if (gifts[i].active &&
                player.body.x + player.body.w > gifts[i].rect.x &&
                player.body.x < gifts[i].rect.x + gifts[i].rect.w &&
                player.body.y + player.body.h > gifts[i].rect.y &&
                player.body.y < gifts[i].rect.y + gifts[i].rect.h) {
                gifts[i].active = false;
                player_apply_random_gift(&player, gifts[i].type);
                score += 120;
            }
        }

        for (i = 0; i < bomb_count; ++i) {
            if (!bombs[i].armed || bombs[i].exploded) continue;
            {
                float bx = bombs[i].rect.x + bombs[i].rect.w * 0.5f;
                float by = bombs[i].rect.y + bombs[i].rect.h * 0.5f;
                float px = player.body.x + player.body.w * 0.5f;
                float py = player.body.y + player.body.h * 0.5f;
                float dx = px - bx;
                float dy = py - by;
                float dist2 = dx * dx + dy * dy;
                if (dist2 <= bombs[i].trigger_radius * bombs[i].trigger_radius) {
                    bombs[i].armed = false;
                    bombs[i].exploded = true;
                    bombs[i].explosion_timer = 0.45f;
                    if (dist2 <= bombs[i].explosion_radius * bombs[i].explosion_radius) {
                        player_take_damage(&player, 16, bombs[i].rect.x);
                    }
                    for (int k = 0; k < npc_count; ++k) {
                        if (!npcs[k].alive) continue;
                        {
                            float nx = npcs[k].body.x + npcs[k].body.w * 0.5f;
                            float ny = npcs[k].body.y + npcs[k].body.h * 0.5f;
                            float ndx = nx - bx;
                            float ndy = ny - by;
                            float nd2 = ndx * ndx + ndy * ndy;
                            if (nd2 <= bombs[i].explosion_radius * bombs[i].explosion_radius) {
                                npc_take_damage(&npcs[k], 30, bombs[i].rect.x);
                            }
                        }
                    }
                }
            }
        }

        prev_npc_hp = NPC_MAX_HP;
        for (i = 0; i < npc_count; ++i) {
            bool was_alive = npcs[i].alive;
            npc_update(&npcs[i], &player, dt);
            combat_handle_player_vs_npc(&player, &npcs[i]);
            combat_handle_npc_vs_player(&npcs[i], &player);
            if (was_alive && !npcs[i].alive) {
                score += 240;
            }
            if (npcs[i].hp > 0 && npcs[i].hp < prev_npc_hp) prev_npc_hp = npcs[i].hp;
        }

        for (i = 0; i < MAX_PROJECTILES; ++i) {
            if (!projectiles[i].active) continue;
            projectiles[i].life -= dt;
            projectiles[i].rect.x += projectiles[i].vx * dt;
            if (projectiles[i].life <= 0.0f || projectiles[i].rect.x < 0.0f || projectiles[i].rect.x > WORLD_WIDTH) {
                projectiles[i].active = false;
                continue;
            }
            for (int k = 0; k < npc_count; ++k) {
                if (!npcs[k].alive) continue;
                if (projectiles[i].rect.x < npcs[k].body.x + npcs[k].body.w &&
                    projectiles[i].rect.x + projectiles[i].rect.w > npcs[k].body.x &&
                    projectiles[i].rect.y < npcs[k].body.y + npcs[k].body.h &&
                    projectiles[i].rect.y + projectiles[i].rect.h > npcs[k].body.y) {
                    int rdmg = player.ranged_damage + (player.power_boost_timer > 0.0f ? 6 : 0);
                    bool was_alive = npcs[k].alive;
                    npc_take_damage(&npcs[k], rdmg, player.body.x);
                    if (was_alive && !npcs[k].alive) score += 240;
                    projectiles[i].active = false;
                    break;
                }
            }
        }
        for (i = 0; i < bomb_count; ++i) {
            if (bombs[i].exploded && bombs[i].explosion_timer > 0.0f) {
                bombs[i].explosion_timer -= dt;
                if (bombs[i].explosion_timer < 0.0f) bombs[i].explosion_timer = 0.0f;
            }
        }


        camera_x = player.body.x - (SCREEN_WIDTH * 0.35f);
        if (camera_x < 0.0f) camera_x = 0.0f;
        if (camera_x > WORLD_WIDTH - SCREEN_WIDTH) camera_x = WORLD_WIDTH - SCREEN_WIDTH;
        render_set_camera_x(camera_x);
        if (title_timer_accum >= 200) {
            char title[256];
            int minutes = (int)(run_timer / 60.0f);
            int seconds = (int)run_timer % 60;
            SDL_snprintf(title, sizeof(title),
                         "Inside 4.0 | Time %02d:%02d | Score %d | HP %d | Melee[SPACE] Ranged[J or CTRL]",
                         minutes, seconds, score, player.hp);
            SDL_SetWindowTitle(window, title);
            title_timer_accum = 0;
        }

        SDL_SetRenderDrawColor(renderer, 18, 24, 36, 255);
        SDL_RenderClear(renderer);

        for (i = 0; i < 8; ++i) {
            SDL_Rect hill = {(int)(-camera_x * (0.08f + i * 0.02f) + i * 1050.0f), 220 + i * 24, 860, 320};
            SDL_SetRenderDrawColor(renderer, 30 + i * 4, 46 + i * 3, 74 + i * 3, 255);
            SDL_RenderFillRect(renderer, &hill);
        }

        SDL_Rect floor = {(int)-camera_x, 540, (int)WORLD_WIDTH, 180};
        SDL_SetRenderDrawColor(renderer, 62, 58, 50, 255);
        SDL_RenderFillRect(renderer, &floor);
        {
            SDL_Rect ladder = {(int)(620.0f - camera_x), 190, 40, 350};
            SDL_SetRenderDrawColor(renderer, 95, 82, 62, 255);
            SDL_RenderFillRect(renderer, &ladder);
        }
        for (i = 0; i < platform_count; ++i) {
            SDL_Rect plat = {(int)(platforms[i].rect.x - camera_x), (int)platforms[i].rect.y, (int)platforms[i].rect.w, (int)platforms[i].rect.h};
            SDL_SetRenderDrawColor(renderer, 112, 94, 68, 255);
            SDL_RenderFillRect(renderer, &plat);
        }
        for (i = 0; i < trap_count; ++i) {
            SDL_Rect tr = {(int)(traps[i].rect.x - camera_x), (int)traps[i].rect.y, (int)traps[i].rect.w, (int)traps[i].rect.h};
            if (traps[i].noise_timer > 0.0f) SDL_SetRenderDrawColor(renderer, 255, 120, 50, 255);
            else SDL_SetRenderDrawColor(renderer, 200, 80, 40, 255);
            SDL_RenderFillRect(renderer, &tr);
        }
        for (i = 0; i < bomb_count; ++i) {
            SDL_Rect br = {(int)(bombs[i].rect.x - camera_x), (int)bombs[i].rect.y, (int)bombs[i].rect.w, (int)bombs[i].rect.h};
            if (bombs[i].armed) {
                SDL_SetRenderDrawColor(renderer, 50, 50, 55, 255);
                SDL_RenderFillRect(renderer, &br);
                SDL_SetRenderDrawColor(renderer, 210, 50, 50, 255);
                SDL_Rect dot = {br.x + br.w / 2 - 3, br.y + br.h / 2 - 3, 6, 6};
                SDL_RenderFillRect(renderer, &dot);
            } else if (bombs[i].explosion_timer > 0.0f) {
                SDL_SetRenderDrawColor(renderer, 255, 170, 70, 220);
                SDL_Rect ex = {
                    (int)(bombs[i].rect.x - camera_x - bombs[i].explosion_radius * 0.5f),
                    (int)(bombs[i].rect.y - bombs[i].explosion_radius * 0.5f),
                    (int)bombs[i].explosion_radius,
                    (int)bombs[i].explosion_radius
                };
                SDL_RenderFillRect(renderer, &ex);
            }
        }
        for (i = 0; i < gift_count; ++i) {
            if (!gifts[i].active) continue;
            SDL_Rect gr = {(int)(gifts[i].rect.x - camera_x), (int)gifts[i].rect.y, (int)gifts[i].rect.w, (int)gifts[i].rect.h};
            switch (gifts[i].type) {
                case 0: SDL_SetRenderDrawColor(renderer, 60, 220, 80, 255); break;
                case 1: SDL_SetRenderDrawColor(renderer, 220, 60, 60, 255); break;
                case 2: SDL_SetRenderDrawColor(renderer, 90, 150, 255, 255); break;
                case 3: SDL_SetRenderDrawColor(renderer, 250, 220, 70, 255); break;
                default: SDL_SetRenderDrawColor(renderer, 240, 100, 220, 255); break;
            }
            SDL_RenderFillRect(renderer, &gr);
        }

        SDL_Rect cam_view = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
        SDL_RenderSetViewport(renderer, &cam_view);

        render_player(renderer, &player);
        for (i = 0; i < npc_count; ++i) {
            render_npc(renderer, &npcs[i]);
        }
        for (i = 0; i < MAX_PROJECTILES; ++i) {
            if (!projectiles[i].active) continue;
            SDL_Rect pr = {(int)(projectiles[i].rect.x - camera_x), (int)projectiles[i].rect.y, (int)projectiles[i].rect.w, (int)projectiles[i].rect.h};
            SDL_SetRenderDrawColor(renderer, 255, 230, 90, 255);
            SDL_RenderFillRect(renderer, &pr);
        }

        draw_health_bar(renderer, 24, 24, player.hp, PLAYER_MAX_HP, 320, 28);
        if (player.shield_timer > 0.0f) {
            draw_health_bar(renderer, 24, 58, (int)(player.shield_timer * 10.0f), 70, 220, 16);
        }
        {
            int minutes = (int)(run_timer / 60.0f);
            int seconds = (int)run_timer % 60;
            SDL_SetRenderDrawColor(renderer, 30, 30, 34, 220);
            SDL_Rect bg = {20, 80, 270, 54};
            SDL_RenderFillRect(renderer, &bg);
            SDL_SetRenderDrawColor(renderer, 90, 180, 255, 255);
            draw_number(renderer, 30, 90, 2, minutes, 2);
            SDL_Rect colon1 = {30 + 2 * 6 * 2 + 2, 96, 4, 4};
            SDL_Rect colon2 = {30 + 2 * 6 * 2 + 2, 106, 4, 4};
            SDL_RenderFillRect(renderer, &colon1);
            SDL_RenderFillRect(renderer, &colon2);
            draw_number(renderer, 30 + 2 * 6 * 2 + 12, 90, 2, seconds, 2);
        }
        {
            SDL_SetRenderDrawColor(renderer, 30, 30, 34, 220);
            SDL_Rect bg = {20, 138, 270, 54};
            SDL_RenderFillRect(renderer, &bg);
            SDL_SetRenderDrawColor(renderer, 255, 205, 70, 255);
            draw_number(renderer, 30, 148, 2, score, 5);
        }

        if (player.is_attacking) {
            Hitbox hb = player_get_attack_hitbox(&player);
            if (hb.active) {
                SDL_Rect debug = {(int)(hb.rect.x - camera_x), (int)hb.rect.y, (int)hb.rect.w, (int)hb.rect.h};
                SDL_SetRenderDrawColor(renderer, 255, 220, 80, 100);
                SDL_RenderFillRect(renderer, &debug);
            }
        }
        for (i = 0; i < npc_count; ++i) {
            if (npcs[i].is_attacking) {
                Hitbox hb = npc_get_attack_hitbox(&npcs[i]);
                if (hb.active) {
                    SDL_Rect debug = {(int)(hb.rect.x - camera_x), (int)hb.rect.y, (int)hb.rect.w, (int)hb.rect.h};
                    SDL_SetRenderDrawColor(renderer, 255, 120, 120, 100);
                    SDL_RenderFillRect(renderer, &debug);
                }
            }
        }

        SDL_RenderSetViewport(renderer, NULL);

        SDL_RenderPresent(renderer);
    }

    render_destroy_assets();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
