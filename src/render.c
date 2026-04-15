#include "../include/render.h"
#include <stdio.h>

typedef struct RenderAssets {
    SDL_Texture *player_sheet;
    int player_sheet_w;
    int player_sheet_h;
    int player_cols;
    int player_rows;

    SDL_Texture *npc_idle[5];
    SDL_Texture *npc_walk[5];
    SDL_Texture *npc_attack[5];
} RenderAssets;

static RenderAssets g_assets = {0};
static float g_camera_x = 0.0f;

void render_set_camera_x(float camera_x) {
    g_camera_x = camera_x;
}

static SDL_Texture *make_placeholder_texture(SDL_Renderer *renderer, int w, int h, Uint8 r, Uint8 g, Uint8 b) {
    SDL_Surface *s = SDL_CreateRGBSurface(0, w, h, 32, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
    SDL_Texture *t;
    if (!s) {
        return NULL;
    }
    SDL_FillRect(s, NULL, SDL_MapRGB(s->format, r, g, b));
    t = SDL_CreateTextureFromSurface(renderer, s);
    SDL_FreeSurface(s);
    return t;
}

static SDL_Texture *load_texture(SDL_Renderer *renderer, const char *relative_path) {
    SDL_Surface *surface = SDL_LoadBMP(relative_path);
    SDL_Texture *tex = NULL;
    if (surface) {
        tex = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_FreeSurface(surface);
        if (tex) {
            return tex;
        }
    }

    {
        const char *base = SDL_GetBasePath();
        if (base) {
            char full_path[1024];
            SDL_snprintf(full_path, sizeof(full_path), "%s%s", base, relative_path);
            surface = SDL_LoadBMP(full_path);
            if (surface) {
                tex = SDL_CreateTextureFromSurface(renderer, surface);
                SDL_FreeSurface(surface);
            }
            if (tex) {
                return tex;
            }
        }
    }

    fprintf(stderr, "[render] Failed to load texture '%s': %s\n", relative_path, SDL_GetError());
    return NULL;
}

static void destroy_texture_array(SDL_Texture **arr, int count) {
    int i;
    for (i = 0; i < count; ++i) {
        if (arr[i]) {
            SDL_DestroyTexture(arr[i]);
            arr[i] = NULL;
        }
    }
}

bool render_init_assets(SDL_Renderer *renderer) {
    const char *npc_idle_paths[5] = {
        "assets/bmp/npc/craft1.bmp",
        "assets/bmp/npc/craft2.bmp",
        "assets/bmp/npc/craft3.bmp",
        "assets/bmp/npc/craft4.bmp",
        "assets/bmp/npc/craft5.bmp"
    };
    const char *npc_walk_paths[5] = {
        "assets/bmp/npc/climb1.bmp",
        "assets/bmp/npc/climb2.bmp",
        "assets/bmp/npc/climb3.bmp",
        "assets/bmp/npc/climb4.bmp",
        "assets/bmp/npc/climb5.bmp"
    };
    const char *npc_attack_paths[5] = {
        "assets/bmp/npc/attack1.1.bmp",
        "assets/bmp/npc/attack2.1.bmp",
        "assets/bmp/npc/attack3.1.bmp",
        "assets/bmp/npc/attack4.1.bmp",
        "assets/bmp/npc/attack5.1.bmp"
    };
    int i;

    g_assets.player_cols = 4;
    g_assets.player_rows = 4;
    g_assets.player_sheet = load_texture(renderer, "assets/bmp/player/player_sheet.bmp");
    if (g_assets.player_sheet) {
        SDL_QueryTexture(g_assets.player_sheet, NULL, NULL, &g_assets.player_sheet_w, &g_assets.player_sheet_h);
    } else {
        g_assets.player_sheet = make_placeholder_texture(renderer, 512, 512, 40, 130, 240);
        g_assets.player_sheet_w = 512;
        g_assets.player_sheet_h = 512;
    }

    for (i = 0; i < 5; ++i) {
        g_assets.npc_idle[i] = load_texture(renderer, npc_idle_paths[i]);
        g_assets.npc_walk[i] = load_texture(renderer, npc_walk_paths[i]);
        g_assets.npc_attack[i] = load_texture(renderer, npc_attack_paths[i]);
        if (!g_assets.npc_idle[i]) {
            g_assets.npc_idle[i] = make_placeholder_texture(renderer, 96, 128, 150, 70, 70);
        }
        if (!g_assets.npc_walk[i]) {
            g_assets.npc_walk[i] = make_placeholder_texture(renderer, 96, 128, 180, 90, 90);
        }
        if (!g_assets.npc_attack[i]) {
            g_assets.npc_attack[i] = make_placeholder_texture(renderer, 96, 128, 230, 110, 110);
        }
    }
    return true;
}

void render_destroy_assets(void) {
    if (g_assets.player_sheet) {
        SDL_DestroyTexture(g_assets.player_sheet);
        g_assets.player_sheet = NULL;
    }
    destroy_texture_array(g_assets.npc_idle, 5);
    destroy_texture_array(g_assets.npc_walk, 5);
    destroy_texture_array(g_assets.npc_attack, 5);
}

void draw_health_bar(SDL_Renderer *renderer, int x, int y, int current_hp, int max_hp, int width, int height) {
    if (current_hp < 0) {
        current_hp = 0;
    }
    if (current_hp > max_hp) {
        current_hp = max_hp;
    }

    SDL_Rect bg = {x, y, width, height};
    SDL_SetRenderDrawColor(renderer, 70, 70, 70, 255);
    SDL_RenderFillRect(renderer, &bg);

    float ratio = (max_hp > 0) ? (float)current_hp / (float)max_hp : 0.0f;
    int r = (int)((1.0f - ratio) * 220.0f);
    int g = (int)(ratio * 220.0f);
    SDL_Rect fg = {x + 2, y + 2, (int)((width - 4) * ratio), height - 4};

    SDL_SetRenderDrawColor(renderer, r, g, 40, 255);
    SDL_RenderFillRect(renderer, &fg);

    SDL_SetRenderDrawColor(renderer, 20, 20, 20, 255);
    SDL_RenderDrawRect(renderer, &bg);
}

void render_player(SDL_Renderer *renderer, const Player *player) {
    if (!player->alive) {
        return;
    }

    SDL_Rect r = player_get_render_rect(player);
    r.x -= (int)g_camera_x;
    if (g_assets.player_sheet && g_assets.player_sheet_w > 0 && g_assets.player_sheet_h > 0) {
        int row = 0;
        int frame_index = 0;
        SDL_Rect src;
        SDL_RendererFlip flip = (player->facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;

        if (player->state == ANIM_WALK) {
            row = 1;
            frame_index = player->walk_anim.current_frame;
        } else if (player->state == ANIM_ATTACK) {
            row = 2;
            frame_index = player->attack_anim.current_frame;
        } else {
            row = 0;
            frame_index = player->idle_anim.current_frame;
        }
        frame_index %= g_assets.player_cols;
        row %= g_assets.player_rows;
        src.w = g_assets.player_sheet_w / g_assets.player_cols;
        src.h = g_assets.player_sheet_h / g_assets.player_rows;
        src.x = frame_index * src.w;
        src.y = row * src.h;

        if (player->invuln_timer > 0.0f) {
            SDL_SetTextureColorMod(g_assets.player_sheet, 255, 150, 150);
        } else {
            SDL_SetTextureColorMod(g_assets.player_sheet, 255, 255, 255);
        }
        SDL_RenderCopyEx(renderer, g_assets.player_sheet, &src, &r, 0.0, NULL, flip);
        return;
    }

    if (player->state == ANIM_ATTACK) {
        SDL_SetRenderDrawColor(renderer, 255, 180, 90, 255);
    } else if (player->state == ANIM_WALK) {
        SDL_SetRenderDrawColor(renderer, 80, 170, 255, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 50, 120, 250, 255);
    }
    SDL_RenderFillRect(renderer, &r);
}

void render_npc(SDL_Renderer *renderer, const NPC *npc) {
    if (!npc->alive) {
        return;
    }
    SDL_Rect r = npc_get_render_rect(npc);
    r.x -= (int)g_camera_x;
    {
        SDL_Texture *tex = NULL;
        int frame_index = 0;
        SDL_RendererFlip flip = (npc->facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        if (npc->state == ANIM_WALK) {
            frame_index = npc->walk_anim.current_frame % 5;
            tex = g_assets.npc_walk[frame_index];
        } else if (npc->state == ANIM_ATTACK) {
            frame_index = npc->attack_anim.current_frame % 5;
            tex = g_assets.npc_attack[frame_index];
        } else {
            frame_index = npc->idle_anim.current_frame % 5;
            tex = g_assets.npc_idle[frame_index];
        }
        if (tex) {
            if (npc->invuln_timer > 0.0f) {
                SDL_SetTextureColorMod(tex, 255, 140, 140);
            } else {
                SDL_SetTextureColorMod(tex, 255, 255, 255);
            }
            SDL_RenderCopyEx(renderer, tex, NULL, &r, 0.0, NULL, flip);
            draw_health_bar(renderer, (int)(npc->body.x - g_camera_x), (int)npc->body.y - 14, npc->hp, NPC_MAX_HP, (int)npc->body.w, 10);
            return;
        }
    }

    if (npc->state == ANIM_ATTACK) {
        SDL_SetRenderDrawColor(renderer, 255, 110, 110, 255);
    } else if (npc->state == ANIM_WALK) {
        SDL_SetRenderDrawColor(renderer, 195, 90, 90, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 160, 60, 60, 255);
    }
    SDL_RenderFillRect(renderer, &r);

    draw_health_bar(renderer, (int)(npc->body.x - g_camera_x), (int)npc->body.y - 14, npc->hp, NPC_MAX_HP, (int)npc->body.w, 10);
}
