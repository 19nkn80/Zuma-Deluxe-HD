#include "Application.h"

#include "global/Consts.h"
#include "global/Enums.h"
#include "global/Engine.h"

#include "gameplay/Game.h"
#include "menu/MenuMgr.h"

#define MAX_FPS 60
#define FRAME_DELAY 1000 / MAX_FPS

static struct {
    Game game;
    MenuMgr menuMgr;

    int curLvl;
    int curDifficulty;

    int inMenu;
    int mouseClicked;

    uint32_t frameStart;
    int frameTime;

    bool isRunning;
} app;


static int ApplicationZuma_LoadResources(void) {
    if (!Engine_LoadSettings()) {
        FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
        if (flog) { fprintf(flog, "LoadResources: Engine_LoadSettings failed\n"); fclose(flog); }
        return 9;
    }

    if (!Engine_TexturesLoad(filesTextures, TEXTURES_COUNT)) {
        FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
        if (flog) { fprintf(flog, "LoadResources: Engine_TexturesLoad failed\n"); fclose(flog); }
        return 3;
    }
        /* Log texture sizes for debugging sprite atlas issues */
        {
            FILE* tf = fopen("/tmp/zuma_texture_sizes.log", "w");
            if (tf) {
                SDL_Texture* tex = NULL;
                for (int i = 0; i < TEXTURES_COUNT; i++) {
                    tex = Engine_GetTextureSDL(i);
                    if (!tex) {
                        fprintf(tf, "tex[%d]=NULL file=%s\n", i, filesTextures[i]);
                        continue;
                    }
                    int w=0,h=0;
                    if (SDL_QueryTexture(tex, NULL, NULL, &w, &h) == 0)
                        fprintf(tf, "tex[%d]=%s size=%dx%d\n", i, filesTextures[i], w, h);
                    else
                        fprintf(tf, "tex[%d]=%s queryfail\n", i, filesTextures[i]);
                }
                fclose(tf);
            }
        }
    if (!Engine_FontsLoad(filesFonts, FONTS_COUNT)) {
        FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
        if (flog) { fprintf(flog, "LoadResources: Engine_FontsLoad failed\n"); fclose(flog); }
        return 4;
    }
    if (!Engine_SoundsLoad(filesSounds, SOUNDS_COUNT)) {
        FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
        if (flog) { fprintf(flog, "LoadResources: Engine_SoundsLoad failed\n"); fclose(flog); }
        return 5;
    }
    if (!Engine_SoundsSfxLoad(filesSoundsSfx, SOUNDS_SFX_COUNT)) {
        FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
        if (flog) { fprintf(flog, "LoadResources: Engine_SoundsSfxLoad failed\n"); fclose(flog); }
        return 6;
    }
    if (!Engine_MusicLoad(fileMusic)) {
        FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
        if (flog) { fprintf(flog, "LoadResources: Engine_MusicLoad failed\n"); fclose(flog); }
        return 7;
    }

    if (!LevelMgr_LoadLevels("levels.xml")) {
        FILE* flog = fopen("/tmp/zuma_error_log.txt", "a");
        if (flog) { fprintf(flog, "LoadResources: LevelMgr_LoadLevels failed\n"); fclose(flog); }
        return 8;
    }
    /* All resources loaded successfully */
    return 0;
}


static int ApplicationZuma_ShowStartupImage(void) {
    char path[STR_PATH_BUFFER_SIZE];
    snprintf(path, STR_PATH_BUFFER_SIZE, "%s/images/disclaimer.jpg", engine.contentPath);
    SDL_Texture* texDisc = Engine_TextureLoad(path);
    FILE* flog = fopen("/tmp/zuma_texture_errors.log", "a");
    if (flog) {
        fprintf(flog, "ShowStartupImage: requested %s -> tex=%p\n", path, (void*)texDisc);
        fclose(flog);
    }
    if (!texDisc)
        return 10;

    /* Sanity-check the texture before rendering */
    {
        int w=0,h=0,fmt=0;
        if (SDL_QueryTexture(texDisc, &fmt, NULL, &w, &h) != 0) {
            FILE* flog2 = fopen("/tmp/zuma_texture_errors.log", "a");
            if (flog2) { fprintf(flog2, "ShowStartupImage: SDL_QueryTexture failed for %s: %s\n", path, SDL_GetError()); fclose(flog2); }
        } else {
            FILE* flog2 = fopen("/tmp/zuma_texture_errors.log", "a");
            if (flog2) { fprintf(flog2, "ShowStartupImage: texture %p size=%dx%d fmt=%d\n", (void*)texDisc, w, h, fmt); fclose(flog2); }
        }
    }

    SDL_RenderCopy(engine.render, texDisc, NULL, NULL);
    SDL_RenderPresent(engine.render);
    SDL_Delay(2000);
}


static void ApplicationZuma_HandleEvents(void) {
    app.mouseClicked = 0;

    SDL_Event e;
    while(SDL_PollEvent(&e) != 0) {
        switch (e.type) {
            case SDL_QUIT:
                exit(0);
                break;
            case SDL_MOUSEBUTTONDOWN:

                switch (e.button.button) {
                    case SDL_BUTTON_LEFT: 
                        app.mouseClicked = 1;
                        break;
                    case SDL_BUTTON_RIGHT: 
                        app.mouseClicked = 2;
                        break;

                }
            break;
        }
    }
}


static void ApplicationZuma_Update(void) {
    SDL_RenderClear(engine.render);

    if (app.inMenu) {
        MenuMgr_Update(&app.menuMgr);
        
        if (app.menuMgr.roomID == MR_GAME && app.inMenu) {
            app.inMenu = 0;
            Game_Init(&app.game, app.curLvl, app.curDifficulty);
        }

        MenuMgr_Draw(&app.menuMgr);
    } else {
        Game_Update(&app.game, &app.inMenu, app.mouseClicked);
        if (app.inMenu) {
            MenuMgr_Set(&app.menuMgr, MR_GAUNTLET);
            return;
        }

        Game_Draw(&app.game);
    }

    SDL_RenderPresent(engine.render);
}


int ApplicationZuma_Start(void) {
    if (!Engine_Init())
        return 1;

    if (!Engine_CreateWindow("Zuma HD. By GalaxyShad and s4lat", WINDOW_WIDTH, WINDOW_HEIGHT))
        return 2;

    ApplicationZuma_ShowStartupImage();
    int res = ApplicationZuma_LoadResources();
    if (res != 0) {
        Engine_PushError("Startup failed", "Resource loading failed. See /tmp/zuma_error_log.txt");
        return res;
    }

    srand(time(NULL));

    app.curLvl = 0;
    app.curDifficulty = 0;
    app.inMenu = 1;
    app.isRunning = true;

    MenuMgr_Init(&app.menuMgr, &app.curLvl, &app.curDifficulty);
    MenuMgr_Set(&app.menuMgr, MR_MAIN);

    while (app.isRunning) {
        ApplicationZuma_HandleEvents();

        app.frameStart = SDL_GetTicks();

        ApplicationZuma_Update();

        app.frameTime = SDL_GetTicks() - app.frameStart;

        if (app.frameTime < FRAME_DELAY)
            SDL_Delay(FRAME_DELAY - app.frameTime);
    }

    LevelMgr_Free();
    Engine_Destroy();

    return 0;
}