#ifndef GAME_H
#define GAME_H

#if defined(__has_include)
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#else
#include <SDL.h>
#endif
#include <stdbool.h>

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720

#define PLAYER_MAX_HP 100
#define NPC_MAX_HP 100

#define PLAYER_SPEED 320.0f
#define NPC_SPEED 180.0f

typedef enum AnimState {
    ANIM_IDLE = 0,
    ANIM_WALK = 1,
    ANIM_ATTACK = 2
} AnimState;

typedef struct Animation {
    int frame_count;
    float frame_time;
    float timer;
    int current_frame;
} Animation;

typedef struct HealthBarStyle {
    int width;
    int height;
} HealthBarStyle;

typedef struct Hitbox {
    SDL_FRect rect;
    bool active;
} Hitbox;

#endif
