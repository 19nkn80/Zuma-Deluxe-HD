#include "Engine.h"

#include <unistd.h>
#include <string.h>

#include "miniaudio_sdl_driver.h"

// ==== Common ==== //
void Engine_PushError(const char* header, const char* main) {
    char errMsg[STR_ERR_BUFFER_SIZE];
    snprintf(errMsg, STR_ERR_BUFFER_SIZE, "%s\n%s", header, main);
    /* Log to /tmp before showing UI so headless runs capture the message */
    {
        FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
        if (flog) {
            fprintf(flog, "%s: %s\n", header, main);
            fclose(flog);
        }
    }
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,
                             "Error",
                             errMsg,
                             NULL);
}

void Engine_PushErrorCode(const char* header, int code) {
    char errMsg[STR_ERR_BUFFER_SIZE];
    snprintf(errMsg, STR_ERR_BUFFER_SIZE, "%s\nError code: %d", header, code);
    /* Log numeric error code to /tmp for diagnostics */
    {
        FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
        if (flog) {
            fprintf(flog, "%s: code=%d\n", header, code);
            fclose(flog);
        }
    }
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,
                             "Error",
                             errMsg,
                             NULL);
}

void Engine_PushErrorFile(const char* file, const char* main) {
    char pathMsg[STR_ERR_BUFFER_SIZE];
    snprintf(
        pathMsg, STR_ERR_BUFFER_SIZE,
        "Error loading file \"%s\".", 
        file
    );
    /* also log to /tmp for headless debugging (log before showing UI to avoid blocking)
       so automated runs or CI capture the message even if the messagebox isn't dismissed */
    FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
    if (flog) {
        fprintf(flog, "%s: %s\n", pathMsg, main);
        fclose(flog);
    }
    Engine_PushError(pathMsg, main);
}

void Engine_PushErrorFileCode(const char* file, int code) {
    char pathMsg[STR_ERR_BUFFER_SIZE];
    snprintf(
        pathMsg, STR_ERR_BUFFER_SIZE,
        "Error loading file \"%s\".", 
        file
    );
    FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
    if (flog) {
        fprintf(flog, "%s: code=%d\n", pathMsg, code);
        fclose(flog);
    }
    Engine_PushErrorCode(pathMsg, code);
}

int Engine_Init() {
    engine.win = NULL;
    engine.render = NULL;
    engine.textures = NULL;
    engine.texturesLen = 0;

    engine.fullScr = false;

    engine.scale_x = 1.5;
    engine.scale_y = 1.5;

    engine.music = NULL;
    engine.sounds = NULL;
    engine.soundsLen = 0;
    engine.soundsSfx = NULL;
    engine.soundsSfxLen = 0;

    engine.volMus = 1.0f;
    engine.volSnd = 1.0f;

    /* Determine content path based on executable location */
    Engine_SetContentPathFromExe();

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        Engine_PushError("SDL.dll graphics library initialization error:", 
                            SDL_GetError());
        return 0;
    }

    int flags = IMG_INIT_JPG | IMG_INIT_PNG;
    if (!(IMG_Init(flags) & flags)) {
        Engine_PushError("SDL_Image.dll initialization error:", 
                            IMG_GetError());
        return 0;
    }

    ma_result result = miniaudio_sdl_driver_init(&engine.maEngine);
    if(result != MA_SUCCESS) {
        Engine_PushError("Failed to initialize miniaudio engine:",
                            ma_result_description(result));
        return 0;
    }
    ma_sound_group_init(&engine.maEngine, 0, NULL, &engine.soundsGroup);

    return 1;
}

void Engine_SetContentPathFromExe() {
    char exePath[STR_PATH_BUFFER_SIZE];
    ssize_t len = readlink("/proc/self/exe", exePath, STR_PATH_BUFFER_SIZE - 1);
    if (len != -1) {
        exePath[len] = '\0';
        /* Trim to parent directory twice (executable in build/bin) */
        for (int i = 0; i < 2; i++) {
            char* slash = strrchr(exePath, '/');
            if (!slash) break;
            *slash = '\0';
        }
        snprintf(engine.contentPath, STR_PATH_BUFFER_SIZE, "%s/content", exePath);
    } else {
        /* Fallback to relative path */
        snprintf(engine.contentPath, STR_PATH_BUFFER_SIZE, "../../content");
    }
}

void Engine_Destroy() {
    /* Graphics */
    for (int i = 0; i < engine.texturesLen; i++)
        SDL_DestroyTexture(engine.textures[i]);
    free(engine.textures);

    for (int i = 0; i < engine.fontsLen; i++)
        Engine_FontFree(engine.fonts[i]);
    free(engine.fonts);

    SDL_DestroyWindow(engine.win);
    engine.win = NULL;
    SDL_DestroyRenderer(engine.render);
    engine.render = NULL;

    /* Sound and music */
    for (int i = 0; i < engine.soundsLen; i++) {
        Engine_StopSound(i);
        ma_sound_uninit(engine.sounds[i]);
        free(engine.sounds[i]);
    }
    free(engine.sounds);
    engine.sounds = NULL;

    for (int i = 0; i < engine.soundsSfxLen; i++) {
        Engine_StopSoundSfx(i);
        ma_sound_uninit(engine.soundsSfx[i]);
        free(engine.soundsSfx[i]);
    }
    free(engine.soundsSfx);
    engine.soundsSfx = NULL;
    ma_sound_group_uninit(&engine.soundsGroup);

    Engine_StopMusic();
    ma_sound_uninit(engine.music);
    free(engine.music);
    engine.music = NULL;

    miniaudio_sdl_driver_uninit();
    IMG_Quit();
    SDL_Quit();
}

/////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////
// ==== Graphics ==== //

int Engine_CreateWindow(const char* cap, int w, int h) {
    engine.win = SDL_CreateWindow(
        cap, 
        SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 
        w, h, 
        SDL_WINDOW_OPENGL
    );

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "2");

    engine.render = SDL_CreateRenderer(
        engine.win, -1, 
        SDL_RENDERER_ACCELERATED | 
        SDL_RENDERER_PRESENTVSYNC 
    );

    if (!engine.render) {
        Engine_PushError("Error while creating render:", 
            SDL_GetError());
        return 0;
    }

    SDL_RenderSetLogicalSize(engine.render, w, h);

    return 1;
}

SDL_Texture* Engine_TextureLoad(const char* fileName) {
    SDL_Texture* newTexture = NULL;

    SDL_Surface* loadedSurface = IMG_Load(fileName);
    if(!loadedSurface) {
        FILE* flog = fopen("/tmp/zuma_texture_errors.log", "a");
        if (flog) { fprintf(flog, "IMG_Load failed for %s: %s\n", fileName, IMG_GetError()); fclose(flog); }
        Engine_PushErrorFile(fileName, IMG_GetError());
        return NULL;
    } else {
        newTexture = SDL_CreateTextureFromSurface( 
            engine.render, loadedSurface);
        if (!newTexture) {
            FILE* flog = fopen("/tmp/zuma_texture_errors.log", "a");
            if (flog) { fprintf(flog, "SDL_CreateTextureFromSurface failed for %s: %s\n", fileName, SDL_GetError()); fclose(flog); }
            Engine_PushErrorFile(fileName, SDL_GetError());
        } else {
            /* Log texture info for diagnostics */
            int w=0,h=0,fmt=0;
            if (SDL_QueryTexture(newTexture, &fmt, NULL, &w, &h) == 0) {
                FILE* flog = fopen("/tmp/zuma_texture_errors.log", "a");
                if (flog) { fprintf(flog, "Loaded texture %s -> tex=%p size=%dx%d fmt=%d\n", fileName, (void*)newTexture, w, h, fmt); fclose(flog); }
            } else {
                FILE* flog = fopen("/tmp/zuma_texture_errors.log", "a");
                if (flog) { fprintf(flog, "Loaded texture %s but SDL_QueryTexture failed: %s\n", fileName, SDL_GetError()); fclose(flog); }
            }
        }

        SDL_FreeSurface( loadedSurface );
    }

    return newTexture;
}

int Engine_TexturesLoad(const char** files, int n) {
    if (n <= 0)
        return 0;

    engine.textures = malloc(sizeof(SDL_Texture*) * n);
    if (!engine.textures) {
        Engine_PushError("Critical Error!", "Out of memory.");
        return 0;
    }

    char path[STR_PATH_BUFFER_SIZE];
    for (int i = 0; i < n; i++) {
        snprintf(path, STR_PATH_BUFFER_SIZE, "%s/images/%s", engine.contentPath, files[i]);

        engine.textures[i] = Engine_TextureLoad(path);
        if (!engine.textures[i]) {
            FILE* flog = fopen("/tmp/zuma_texture_errors.log", "a");
            if (flog) {
                fprintf(flog, "Failed to load texture: %s\n", path);
                fclose(flog);
            }
            return 0;
        }
    }
    engine.texturesLen = n;

    return 1;
}

SDL_Texture* Engine_GetTextureSDL(int textureID) {
    if (textureID < 0 || textureID >= engine.texturesLen)
        return NULL;

    return engine.textures[textureID];
}


/* Font */
Font* Engine_FontLoad(const char* fileName) {
    Font* font = malloc(sizeof(Font));
    if (!font) {
        Engine_PushErrorFile(fileName, "Out of Memory!");
        return NULL;
    }

    font->texture = NULL;
    font->chars = NULL;
    font->charsLen = 0;
    font->widthList = NULL;
    font->rectList = NULL;
    font->offsetList = NULL;
    font->kerningPairsLen = 0;
    font->kerningPairs = NULL;
    font->kerningValues = NULL;
    
    char path[STR_PATH_BUFFER_SIZE];
    
    snprintf(path, STR_PATH_BUFFER_SIZE, "%s/fonts/%s.png", engine.contentPath, fileName);
    font->texture = Engine_TextureLoad(path);
    if (!font->texture) {
        Engine_PushErrorFile(path, "");
        return NULL;
    }

    snprintf(path, STR_PATH_BUFFER_SIZE, "%s/fonts/%s.txt", engine.contentPath, fileName);
    FILE* file = fopen(path, "r");
    if (!file) {
        Engine_PushErrorFile(path, "");
        return NULL;
    }

    int n;
    int errFlag = 0;
    char str[64];
    /* track last parsed section/index for diagnostics */
    char lastSection[64] = "<none>";
    int lastIndex = -1;

    /* limit string reads to avoid buffer overflow */
    while (fscanf(file, "%63s", str) != EOF) {
        if (fscanf(file, "%d", &n) != 1) { errFlag = 1; break; }

        if (strcmp(str, "CharList") == 0) {
            strncpy(lastSection, "CharList", sizeof(lastSection)-1);
            lastIndex = -1;
            font->chars = (char*)malloc(sizeof(char) * n);
            if (!font->chars) { errFlag = 1; break; }

            font->charsLen = n;
            for (int i = 0; i < n; i++) {
                char temp;
                lastIndex = i;
                if (fscanf(file, " %c", &temp) != 1) { errFlag = 1; break; }
                font->chars[i] = temp;
            }
        } else if (strcmp(str, "WidthList") == 0) {
            strncpy(lastSection, "WidthList", sizeof(lastSection)-1);
            lastIndex = -1;
            font->widthList = malloc(sizeof(int) * n);
            if (!font->widthList) { errFlag = 1; break; }

            for (int i = 0; i < n; i++) {
                int temp;
                lastIndex = i;
                if (fscanf(file, "%d", &temp) != 1) { errFlag = 1; break; }
                font->widthList[i] = temp;
            }
        } else if (strcmp(str, "RectList") == 0) {
            strncpy(lastSection, "RectList", sizeof(lastSection)-1);
            lastIndex = -1;
            font->rectList = malloc(sizeof(SDL_Rect) * n);
            if (!font->rectList) { errFlag = 1; break; }

            for (int i = 0; i < n; i++) {
                SDL_Rect temp;
                lastIndex = i;
                if (fscanf(file, "%d %d %d %d", &temp.x, &temp.y, &temp.w, &temp.h) != 4) { errFlag = 1; break; }
                font->rectList[i] = temp;
            }
        } else if (strcmp(str, "OffsetList") == 0) {
            strncpy(lastSection, "OffsetList", sizeof(lastSection)-1);
            lastIndex = -1;
            font->offsetList = malloc(sizeof(SDL_Point) * n);
            if (!font->offsetList) { errFlag = 1; break; }

            for (int i = 0; i < n; i++) {
                SDL_Point temp;
                lastIndex = i;
                if (fscanf(file, "%d%d", &temp.x, &temp.y) != 2) { errFlag = 1; break; }
                /* Clamp suspicious offset values and log them */
                if (temp.x < -100 || temp.x > 100 || temp.y < -100 || temp.y > 100) {
                    FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
                    if (flog) {
                        fprintf(flog, "Warning: clamping offset in %s at %s[%d] from (%d,%d) to (0,0)\n", fileName, lastSection, lastIndex, temp.x, temp.y);
                        fclose(flog);
                    }
                    temp.x = 0; temp.y = 0;
                }
                font->offsetList[i] = temp;
            }
        } else if (strcmp(str, "KerningPairs") == 0) {
            /* Kerning pairs are optional/tolerant: on parse problems we log and skip them. */
            strncpy(lastSection, "KerningPairs", sizeof(lastSection)-1);
            lastIndex = -1;
            font->kerningPairs = malloc(sizeof(*font->kerningPairs) * n);
            if (!font->kerningPairs) {
                FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
                if (flog) { fprintf(flog, "Warning: out of memory allocating kerningPairs for %s\n", fileName); fclose(flog); }
                /* skip tokens */
                for (int i = 0; i < n; i++) { char skipbuf[64]; if (fscanf(file, "%63s", skipbuf) != 1) break; }
                font->kerningPairsLen = 0;
            } else {
                int readFailed = 0;
                font->kerningPairsLen = n;
                for (int i = 0; i < n; i++) {
                    char tempbuf[64];
                    lastIndex = i;
                    if (fscanf(file, "%63s", tempbuf) != 1) { readFailed = 1; break; }
                    /* extract up to two meaningful characters, stripping quotes and handling backslash escapes */
                    char a = '\0', b = '\0';
                    for (int t = 0; tempbuf[t] != '\0' && (a == '\0' || b == '\0'); t++) {
                        char c = tempbuf[t];
                        if (c == '"') continue;
                        if (c == '\\' && tempbuf[t+1] != '\0') { t++; c = tempbuf[t]; }
                        if (a == '\0') a = c;
                        else if (b == '\0') b = c;
                    }
                    font->kerningPairs[i].ch[0] = a;
                    font->kerningPairs[i].ch[1] = b;
                }
                if (readFailed) {
                    FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
                    if (flog) { fprintf(flog, "Warning: malformed KerningPairs in %s at index %d — skipping kerning pairs\n", fileName, lastIndex); fclose(flog); }
                    free(font->kerningPairs);
                    font->kerningPairs = NULL;
                    font->kerningPairsLen = 0;
                    /* attempt to skip remaining tokens to keep file aligned */
                    for (int i = lastIndex + 1; i < n; i++) { char skipbuf[64]; if (fscanf(file, "%63s", skipbuf) != 1) break; }
                }
            }
        } else if (strcmp(str, "KerningValues") == 0) {
            /* Kerning values correspond to KerningPairs; tolerate missing/invalid values. */
            strncpy(lastSection, "KerningValues", sizeof(lastSection)-1);
            lastIndex = -1;
            font->kerningValues = malloc(sizeof(int) * n);
            if (!font->kerningValues) {
                FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
                if (flog) { fprintf(flog, "Warning: out of memory allocating kerningValues for %s\n", fileName); fclose(flog); }
                for (int i = 0; i < n; i++) { char skipbuf[64]; if (fscanf(file, "%63s", skipbuf) != 1) break; }
                /* ensure no kerning is used if values absent */
                if (font->kerningPairs) { free(font->kerningPairs); font->kerningPairs = NULL; font->kerningPairsLen = 0; }
                font->kerningValues = NULL;
            } else {
                int readFailed = 0;
                for (int i = 0; i < n; i++) {
                    int temp;
                    lastIndex = i;
                    if (fscanf(file, "%d", &temp) != 1) { readFailed = 1; break; }
                    font->kerningValues[i] = temp;
                }
                if (readFailed) {
                    FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
                    if (flog) { fprintf(flog, "Warning: malformed KerningValues in %s at index %d — discarding kerning\n", fileName, lastIndex); fclose(flog); }
                    free(font->kerningValues);
                    font->kerningValues = NULL;
                    /* free kerning pairs too to avoid mismatched state */
                    if (font->kerningPairs) { free(font->kerningPairs); font->kerningPairs = NULL; font->kerningPairsLen = 0; }
                    /* skip remaining tokens */
                    for (int i = lastIndex + 1; i < n; i++) { char skipbuf[64]; if (fscanf(file, "%63s", skipbuf) != 1) break; }
                }
            }
        }
    }
    fclose(file);

    if (errFlag) {
        FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
        if (flog) {
            fprintf(flog, "Parse error in font file '%s' at section '%s' index %d\n", fileName, lastSection, lastIndex);
            fclose(flog);
        }
        free(font);
        Engine_PushErrorFile(fileName, "Parse error");
        return NULL;
    }

    return font;
}

void Engine_FontFree(Font* font) {
    SDL_DestroyTexture(font->texture);
    free(font->chars);
    free(font->widthList);
    free(font->rectList);
    free(font->offsetList);
    free(font->kerningPairs);
    free(font->kerningValues);

    free(font);
}

int Engine_FontsLoad(const char** files, int n) {
    engine.fonts = malloc(sizeof(Font) * n);
    if (!engine.fonts) {
        Engine_PushError("Critical Error!", "Out of memory.");
        return 0;
    }

    for (int i = 0; i < n; i++) {
        engine.fonts[i] = Engine_FontLoad(files[i]);
        if (!engine.fonts[i]) 
            return 0;
    }
    engine.fontsLen = n;

    return 1;
}

/* Draw */
void Engine_DrawTexture(int texID, float x, float y) {
    if (texID < 0 || texID >= engine.texturesLen)
        return;
    SDL_Texture* tex = engine.textures[texID];
    if (!tex) {
        FILE* flog = fopen("/tmp/zuma_texture_errors.log", "a"); if (flog) { fprintf(flog, "DrawTexture: texture id %d is NULL\n", texID); fclose(flog); }
        return;
    }

    int w, h;
    if (SDL_QueryTexture(tex, NULL, NULL, &w, &h) != 0) {
        FILE* flog = fopen("/tmp/zuma_texture_errors.log", "a"); if (flog) { fprintf(flog, "DrawTexture: SDL_QueryTexture failed for id %d: %s\n", texID, SDL_GetError()); fclose(flog); }
        return;
    }
    SDL_FRect rect = {x-(w/2), y-(h/2), w, h};

    if (!engine.render) return;
    if (SDL_RenderCopyF(engine.render, tex, NULL, &rect) != 0) {
        FILE* flog = fopen("/tmp/zuma_texture_errors.log", "a"); if (flog) { fprintf(flog, "DrawTexture: SDL_RenderCopyF failed for id %d: %s\n", texID, SDL_GetError()); fclose(flog); }
    }
}

void Engine_DrawTextureWithRot(int texID, float x, float y, float angle) {
    if (texID < 0 || texID >= engine.texturesLen)
        return;
    SDL_Texture* tex = engine.textures[texID];
    if (!tex) { FILE* flog = fopen("/tmp/zuma_texture_errors.log", "a"); if (flog) { fprintf(flog, "DrawTextureWithRot: texture id %d is NULL\n", texID); fclose(flog); } return; }
    int w,h;
    if (SDL_QueryTexture(tex, NULL, NULL, &w, &h) != 0) { FILE* flog = fopen("/tmp/zuma_texture_errors.log", "a"); if (flog) { fprintf(flog, "DrawTextureWithRot: SDL_QueryTexture failed for id %d: %s\n", texID, SDL_GetError()); fclose(flog); } return; }
    SDL_FRect rect = {x-(w/2), y-(h/2), w, h};
    if (!engine.render) return;
    if (SDL_RenderCopyExF(engine.render, tex, NULL, &rect, angle, NULL, SDL_FLIP_NONE) != 0) { FILE* flog = fopen("/tmp/zuma_texture_errors.log", "a"); if (flog) { fprintf(flog, "DrawTextureWithRot: SDL_RenderCopyExF failed for id %d: %s\n", texID, SDL_GetError()); fclose(flog); } }
}

void Engine_DrawTextureSDL(SDL_Texture* tex, float x, float y) {
    if (!tex) { FILE* flog = fopen("/tmp/zuma_texture_errors.log", "a"); if (flog) { fprintf(flog, "DrawTextureSDL: tex is NULL\n"); fclose(flog); } return; }
    int w,h;
    if (SDL_QueryTexture(tex, NULL, NULL, &w, &h) != 0) { FILE* flog = fopen("/tmp/zuma_texture_errors.log", "a"); if (flog) { fprintf(flog, "DrawTextureSDL: SDL_QueryTexture failed: %s\n", SDL_GetError()); fclose(flog); } return; }
    SDL_FRect rect = {x-(w/2), y-(h/2), w, h};
    if (!engine.render) return;
    if (SDL_RenderCopyF(engine.render, tex, NULL, &rect) != 0) { FILE* flog = fopen("/tmp/zuma_texture_errors.log", "a"); if (flog) { fprintf(flog, "DrawTextureSDL: SDL_RenderCopyF failed: %s\n", SDL_GetError()); fclose(flog); } }
}

void Engine_DrawTextScale(const char* str, int fontID, float scale, float x, float y) {
    if (fontID < 0 || fontID >= engine.fontsLen)
        return;
    
    int i = 0;
    int width = 0;
    int height = 0;
    Font* font = engine.fonts[fontID];
    while(str[i] != '\0') {
        int ch = 0;

        if (str[i] == '\n') {
            width = 0;
            height += font->rectList[0].h;
        }
        if (str[i] == ' ')  {
            width += font->widthList[0];
        }

        for (int j = 0; j < font->charsLen; j++) {
            if (str[i] == font->chars[j]) {
                for (int k = 0; k < font->kerningPairsLen; k++) {
                    if (str[i] == font->kerningPairs[k].ch[0] && 
                        str[i+1] == font->kerningPairs[k].ch[1])
                            width += font->kerningValues[k];
                }

                SDL_FRect rect = {
                    x + (width + font->offsetList[j].x) * engine.scale_x * scale, 
                    y + (height+ font->offsetList[j].y) * engine.scale_y * scale, 
                    font->rectList[j].w * engine.scale_x * scale, 
                    font->rectList[j].h * engine.scale_y * scale
                };

                SDL_RenderCopyF(
                    engine.render, 
                    font->texture, 
                    &font->rectList[j], 
                    &rect
                );

                width += font->widthList[j];

                break;
            }
        }
        i++;
    }
}

void Engine_DrawText(const char* str, int fontID, float x, float y) {
    Engine_DrawTextScale(str, fontID, 1, x, y);
}

int Engine_GetTextWidth(const char* str, int fontID) {
    if (fontID < 0 || fontID >= engine.fontsLen)
        return 0; 

    int i = 0;
    int maxWidth = 0;
    int width = 0;
    int dWidth = 0;
    Font* font = engine.fonts[fontID];

    while(str[i] != '\0') {
        int ch = 0;

        if (str[i] == '\n') {
            if (maxWidth < dWidth)
                maxWidth = dWidth;

            width = 0;
        }
        if (str[i] == ' ') {
            width += font->widthList[0];
        }

        for (int j = 0; j < font->charsLen; j++) {
            if (str[i] == font->chars[j]) {
                for (int k = 0; k < font->kerningPairsLen; k++) {
                    if (str[i] == font->kerningPairs[k].ch[0] && 
                        str[i+1] == font->kerningPairs[k].ch[1])
                            width += font->kerningValues[k];
                }

                width += font->widthList[j];
                dWidth = width * engine.scale_x;
                
                break;
            }
        }
        i++;
    }

    if (maxWidth < dWidth)
        maxWidth = dWidth;

    return maxWidth;
}

void Engine_DrawTextExt(const char* str, int fontID, SDL_Color color, bool drawShadow, bool center, float x, float y) {
    Font* font = engine.fonts[fontID];

    int dx = 0;
    if (center)
        dx = Engine_GetTextWidth(str, fontID) / 2;

    if (drawShadow) {
        SDL_SetTextureColorMod(font->texture,
            0, 0, 0);
        SDL_SetTextureAlphaMod(font->texture, 192);
        Engine_DrawText(str, fontID, x-dx+1, y-1);
        SDL_SetTextureAlphaMod(font->texture, 255);
    }
   
    SDL_SetTextureColorMod(font->texture,
        color.r, color.g, color.b);

    Engine_DrawText(str, fontID, x-dx, y);

    SDL_SetTextureColorMod( font->texture,
        255, 255, 255);

}

void Engine_DrawTextExtScale(const char* str, int fontID, float scale, SDL_Color color, bool drawShadow, bool center, float x, float y) {
    Font* font = engine.fonts[fontID];

    int dx = 0;
    if (center)
        dx = (Engine_GetTextWidth(str, fontID) / 2) * scale;

    if (drawShadow) {
        SDL_SetTextureColorMod(font->texture,
            0, 0, 0);
        SDL_SetTextureAlphaMod(font->texture, 192);
        Engine_DrawTextScale(str, fontID, scale, x-dx+1, y-1);
        SDL_SetTextureAlphaMod(font->texture, 255);
    }
   
    SDL_SetTextureColorMod(font->texture,
        color.r, color.g, color.b);

    Engine_DrawTextScale(str, fontID, scale, x-dx, y);

    SDL_SetTextureColorMod( font->texture,
        255, 255, 255);

}

/////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////
// ==== Sound And Music ==== //

int Engine_MusicLoad(const char* fileName) {
    char path[STR_PATH_BUFFER_SIZE];
    snprintf(path, STR_PATH_BUFFER_SIZE, "%s/music/%s", engine.contentPath, fileName);

    engine.music = malloc(sizeof(ma_sound));
    if (!engine.music) {
        Engine_PushErrorFile(fileName, "Out of memory.");
        return 0;
    }

    ma_result result = ma_libxmp_ds_init(path, &engine.maXmp);
    if (result != MA_SUCCESS) {
        Engine_PushErrorFile(fileName, ma_result_description(result));
        return 0;
    }

    result = ma_sound_init_from_data_source(&engine.maEngine, &engine.maXmp,
        MA_SOUND_FLAG_STREAM | MA_SOUND_FLAG_LOOPING | MA_SOUND_FLAG_NO_PITCH | MA_SOUND_FLAG_NO_SPATIALIZATION,
        NULL, engine.music);
    if (result != MA_SUCCESS) {
        Engine_PushErrorFile(fileName, ma_result_description(result));
        return 0;
    }

    return 1;
}

ma_sound* Engine_SoundLoad(const char* fileName) {
    ma_sound *sound = malloc(sizeof(ma_sound));
    if (!sound) {
        Engine_PushErrorFile(fileName, "Out of memory.");
        return 0;
    }

    ma_result result = ma_sound_init_from_file(&engine.maEngine, fileName,
        MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_PITCH | MA_SOUND_FLAG_NO_SPATIALIZATION,
        &engine.soundsGroup, NULL, sound);
    if (result != MA_SUCCESS) {
        Engine_PushErrorFile(fileName, ma_result_description(result));
        return 0;
    }

    return sound;
}

int Engine_SoundsLoad(const char** files, int n) {
    if (n <= 0)
        return 0;

    engine.sounds = malloc(sizeof(ma_sound*) * n);
    if (!engine.sounds) {
        Engine_PushError("Critical Error!", "Out of memory.");
        return 0;
    }

    for (int i = 0; i < n; i++) {
        char path[STR_PATH_BUFFER_SIZE];
        snprintf(path, STR_PATH_BUFFER_SIZE, "%s/sounds/%s", engine.contentPath, files[i]);

        engine.sounds[i] = Engine_SoundLoad(path);
        if (!engine.sounds[i]) 
            return 0;
    }
    engine.soundsLen = n;

    return 1;
}

ma_sound* Engine_SoundSfxLoad(const char* fileName) {
    ma_sound *sound = malloc(sizeof(ma_sound));
    if (!sound) {
        Engine_PushErrorFile(fileName, "Out of memory.");
        return 0;
    }

    ma_result result = MA_SUCCESS;
    result = ma_sound_init_from_file(&engine.maEngine, fileName,
        MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION, &engine.soundsGroup, NULL, sound);
    if (result != MA_SUCCESS) {
        Engine_PushErrorFile(fileName, ma_result_description(result));
        return 0;
    }

    return sound;
}

int Engine_SoundsSfxLoad(const char** files, int n) {
    if (n <= 0)
        return 0;

    engine.soundsSfx = malloc(sizeof(ma_sound*) * n);
    if (!engine.soundsSfx) {
        Engine_PushError("Critical Error!", "Out of memory.");
        return 0;
    }

    for (int i = 0; i < n; i++) {
        char path[STR_PATH_BUFFER_SIZE];
        snprintf(path, STR_PATH_BUFFER_SIZE, "%s/sounds/%s", engine.contentPath, files[i]);

        engine.soundsSfx[i] = Engine_SoundSfxLoad(path);
        if (!engine.soundsSfx[i]) 
            return 0;
    }
    engine.soundsSfxLen = n;

    return 1;
}

ma_sound* Engine_GetSoundSample(int soundID) {
    if (soundID < 0 || soundID >= engine.soundsLen)
        return 0;

    return engine.sounds[soundID];
}

void Engine_PlayMusic(int musicID) {
    xmp_set_position(engine.maXmp.ctx, musicID);
    if(!ma_sound_is_playing(engine.music))
        ma_sound_start(engine.music);
}

void Engine_StopMusic() {
    ma_sound_stop(engine.music);
}

void Engine_PlaySound(int soundID) {
    if (soundID < 0 || soundID >= engine.soundsLen)
        return;

    ma_sound_seek_to_pcm_frame(engine.sounds[soundID], 0); /* rewind */
    ma_sound_start(engine.sounds[soundID]);
}

void Engine_StopSound(int soundID) {
    if (soundID < 0 || soundID >= engine.soundsLen)
        return;

    ma_sound_stop(engine.sounds[soundID]);
}

void Engine_PlaySoundSfxPitch(int soundID, float pitch) {
    if (soundID < 0 || soundID >= engine.soundsSfxLen) return;
    if (!engine.soundsSfx) return;

    ma_sound_seek_to_pcm_frame(engine.soundsSfx[soundID], 0); /* rewind */
    ma_sound_start(engine.soundsSfx[soundID]);
    ma_sound_set_pitch(engine.soundsSfx[soundID], (pitch+60.f)/60.f);
}

void Engine_StopSoundSfx(int soundID) {
    if (soundID < 0 || soundID >= engine.soundsSfxLen) return;
    if (!engine.soundsSfx) return;

    ma_sound_stop(engine.soundsSfx[soundID]);
}

/////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////
/* ==== Misc ==== */

void Engine_GetMousePos(int* mx, int* my) {
    int wWidth, wHeight;
    int _mx, _my;

    SDL_GetMouseState(&_mx, & _my);
    SDL_GetWindowSize(engine.win, &wWidth, &wHeight);
    _mx /= wWidth / WINDOW_WIDTH;
    _my /= wHeight / WINDOW_HEIGHT;

    *mx = _mx;
    *my = _my;
}

int randInt(const int min, const int max) {
    return rand() % (max - min + 1) + min;
}

float fsign(float x) {
	if (x > 0) return 1.0;
	else if (x < 0) return -1.0;
	else return 0;
}

float lerp(float start, float end, float val) {

    return start + val * (end - start);
}

// ==== Saved data ==== //
int Engine_SaveSettings() {
    FILE* file;
    file = fopen("settings.txt", "w");
    if (!file) {
        Engine_PushError("File save error",
            "Unable to write file \"settings.txt\"");
        return 0;
    }

    int mus = (int)(engine.volMus * 100);
    fprintf(file, "MUSIC %d\n", mus);

    int snd = (int)(engine.volSnd * 100);
    fprintf(file, "SOUNDS %d\n", snd);

    fprintf(file, "FULLSCREEN %d", engine.fullScr);

    fclose(file);
    return 1;
}

int Engine_LoadSettings() {
    FILE* file;
    file = fopen("settings.txt", "r");
    if (!file) {
        Engine_SaveSettings();
        return 1;
    }

    char buff[11];
    fscanf(file, "%s", buff);
    if (strcmp(buff, "MUSIC") != 0) {
        Engine_PushError("Failed to load \"settings.txt\"",
            "Invalid file format!");
        fclose(file);
        return 0;
    }

    int mus = -1;
    if (fscanf(file, "%d", &mus) == 1 && mus >= 0 && mus <= 100) {
        engine.volMus = (float)mus / 100.0f;
        ma_sound_set_volume(engine.music, engine.volMus);
    } else {
        Engine_PushError("Failed to load \"settings.txt\"",
            "Invalid parameter value MUSIC.");
        fclose(file);
        return 0;
    }

    fscanf(file, "%s", buff);
    if (strcmp(buff, "SOUNDS") != 0) {
        Engine_PushError("Failed to load \"settings.txt\"",
            "Invalid file format!");
        fclose(file);
        return 0;
    }

    int snd = -1;
    if (fscanf(file, "%d", &snd) == 1 && snd >= 0 && snd <= 100) {
        engine.volSnd = (float)snd / 100.0f;
        ma_sound_set_volume(&engine.soundsGroup, engine.volSnd);
    } else {
        Engine_PushError("Failed to load \"settings.txt\"",
            "Invalid parameter value SOUNDS.");
        fclose(file);
        return 0;
    }

    fscanf(file, "%s", buff);
    if (strcmp(buff, "FULLSCREEN") != 0) {
        Engine_PushError("Failed to load \"settings.txt\"",
            "Invalid file format!");
        fclose(file);
        return 0;
    }

    int fullInt = -1;
    if (fscanf(file, "%d", &fullInt) == 1 && fullInt >= 0 && fullInt <= 1) {
        engine.fullScr = (fullInt != 0);
        if (engine.fullScr) {
            SDL_SetWindowFullscreen(
                engine.win, SDL_WINDOW_FULLSCREEN);
        }
    } else {
        Engine_PushError("Failed to load \"settings.txt\"",
            "Invalid parameter value FULLSCREEN.");
        fclose(file);
        return 0;
    }

    return 1;
}

