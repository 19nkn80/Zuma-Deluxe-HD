#ifndef ENGINE_H
#define ENGINE_H

#define SDL_MAIN_HANDLED

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <miniaudio.h>
#include <stdio.h>
#include <stdbool.h>
#include "miniaudio_libxmp_data_source.h"

#define STR_ERR_BUFFER_SIZE 128
#define STR_PATH_BUFFER_SIZE 256

#if 0
/* content paths are resolved at runtime via Engine_SetContentPathFromExe() */
#endif

#define WINDOW_WIDTH 1280.0
#define WINDOW_HEIGHT 720.0

typedef struct _Font {
	SDL_Texture* texture;
	int charsLen;
	char* chars;
	int* widthList;
	SDL_Rect* rectList;
	SDL_Point* offsetList;

	int kerningPairsLen;
	struct { char ch[2]; } *kerningPairs;
	int* kerningValues;
} Font;

struct {
    /* Graphics */
    SDL_Window* 	win;
	SDL_Renderer* 	render;
	SDL_Texture** 	textures;
	unsigned int 	texturesLen;

	float 			scale_x;
	float 			scale_y;

	Font** 			fonts;
	unsigned int 	fontsLen;

	/* Base path to repository's content/ directory (set at startup). */
	char contentPath[STR_PATH_BUFFER_SIZE];

	bool fullScr;

	/* Scores */
	

	/* Sound and Music */
	ma_engine		maEngine;
	ma_libxmp_ds	maXmp;

	float 			volMus;
	float 			volSnd;

	ma_sound*		music;
	unsigned int 	soundsLen;
	ma_sound**		sounds;
	unsigned int 	soundsSfxLen;
	ma_sound**		soundsSfx;
	ma_sound_group	soundsGroup;
} engine;

void Engine_PushError(const char*, const char*);
void Engine_PushErrorCode(const char*, int);
void Engine_PushErrorFile(const char*, const char*);
void Engine_PushErrorFileCode(const char*, int);

/* Set content path based on executable location. */
void Engine_SetContentPathFromExe();

int Engine_Init();
void Engine_Destroy();

/* === Graphics === */
int Engine_CreateWindow(const char*, int, int);
SDL_Texture* Engine_TextureLoad(const char*);
int Engine_TexturesLoad(const char**, int);
SDL_Texture* Engine_GetTextureSDL(int);

/* Font */
Font* Engine_FontLoad(const char*);
int Engine_FontsLoad(const char**, int);
void Engine_FontFree(Font*);

/* Drawing */
void Engine_DrawTexture(int, float, float);
void Engine_DrawTextureWithRot(int, float, float, float);
void Engine_DrawTextureSDL(SDL_Texture*, float, float);
void Engine_DrawTextScale(const char*, int, float, float, float);
void Engine_DrawText(const char*, int, float, float);
int Engine_GetTextWidth(const char* str, int fontID);
void Engine_DrawTextExt(const char* str, int fontID, 
	SDL_Color color, bool drawShadow, bool center, 
	float x, float y);
void Engine_DrawTextExtScale(const char* str, int fontID, 
	float scale, SDL_Color color, bool drawShadow, bool center, 
	float x, float y);


/* === Sound and Music === */
int Engine_MusicLoad(const char*);

ma_sound* Engine_SoundLoad(const char*);
ma_sound* Engine_SoundSfxLoad(const char*);
int Engine_SoundsLoad(const char**, int);
int Engine_SoundsSfxLoad(const char**, int);
ma_sound* Engine_GetSoundSample(int);

void Engine_PlayMusic(int);
void Engine_StopMusic();
void Engine_PlaySound(int);
void Engine_StopSound(int);
void Engine_PlaySoundSfxPitch(int, float);
void Engine_StopSoundSfx(int);


void Engine_GetMousePos(int* mx, int* my);

int Engine_SaveSettings();
int Engine_LoadSettings();

int randInt(const int, const int);
float fsign(float x);
float lerp(float start, float end, float val);

#endif	