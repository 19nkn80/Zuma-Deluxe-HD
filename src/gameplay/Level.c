#include "Level.h"

static void LevelParser_ParseGraphics(
    void *data, const char *element, const char **attribute
) {

    LevelGraphics* ptr = realloc(
        levelMgr.graphics,
        sizeof(LevelGraphics) * (levelMgr.graphicsLen+1)
    );

    if (!ptr) {
        Engine_PushErrorFile("levels.xml", "Out of Memory!");
        return;
    }

    levelMgr.graphics = ptr;
    levelMgr.graphicsLen++;

    LevelGraphics* g = &levelMgr.graphics[levelMgr.graphicsLen-1];
    strcpy(g->id, "none");
    strcpy(g->spiralFile, "none");
    strcpy(g->spiral2File, "none");
    strcpy(g->textureFile, "none");
    strcpy(g->textureTopLayerFile, "none");
    strcpy(g->dispName, "none");
    g->frogPos.x = 0;
    g->frogPos.y = 0;
    g->coinsLen = 0;
    g->coinsPos = NULL;

    for (int i = 0; attribute[i]; i += 2) {
        if (strcmp(attribute[i], "id") == 0)
            strcpy(g->id, attribute[i+1]);
        else if (strcmp(attribute[i], "curve") == 0)
            strcpy(g->spiralFile, attribute[i+1]);
        else if (strcmp(attribute[i], "curve2") == 0)
            strcpy(g->spiral2File, attribute[i+1]);
        else if (strcmp(attribute[i], "image") == 0) 
            strcpy(g->textureFile, attribute[i+1]);
        else if (strcmp(attribute[i], "image-top") == 0)
            strcpy(g->textureTopLayerFile, attribute[i+1]);
        else if (strcmp(attribute[i], "dispname") == 0)
            strcpy(g->dispName, attribute[i+1]);
        else if (strcmp(attribute[i], "gx") == 0)
            g->frogPos.x = atof(attribute[i+1]);
        else if (strcmp(attribute[i], "gy") == 0)
            g->frogPos.y = atof(attribute[i+1]);
    }

}


static void LevelParser_ParseTreasurePoints(
    void *data, const char *element, const char **attribute
) {
    LevelGraphics* g = &levelMgr.graphics[levelMgr.graphicsLen-1];
        
    SDL_FPoint* ptr = (SDL_FPoint*)realloc(
        g->coinsPos,
        sizeof(SDL_FPoint) * (g->coinsLen+1));
    if (!ptr) {
        Engine_PushErrorFile("levels.xml", "Out of Memory!");
        return;
    }

    g->coinsPos = ptr;
    g->coinsLen++;

    for (int i = 0; attribute[i]; i += 2) {
        if (strcmp(attribute[i], "x") == 0)
            g->coinsPos[g->coinsLen-1].x = atof(attribute[i+1]);
        else if (strcmp(attribute[i], "y") == 0)
            g->coinsPos[g->coinsLen-1].y = atof(attribute[i+1]);
    } 
}


static void LevelParser_ParseSettings(
    void *data, const char *element, const char **attribute
) {
    LevelSettings* ptr = realloc(
        levelMgr.settings,
        sizeof(LevelSettings) * (levelMgr.settingsLen+1)
    );

    if (!ptr) {
        Engine_PushErrorFile("levels.xml", "Out of Memory!");
        return;
    }

    levelMgr.settings = ptr;
    levelMgr.settingsLen++;

    LevelSettings* s = &levelMgr.settings[levelMgr.settingsLen-1];

    strcpy(s->id, "none");
    s->ballSpd = 0.5;
    s->ballStartCount = 35;
    s->gaugeScore = 1000;
    s->repeatChance = 40;
    s->singleChance = 6;
    s->ballColors = 4;
    s->partTime = 30;
    s->slowFactor = 4;

    for (int i = 0; attribute[i]; i += 2) {
        if (strcmp(attribute[i], "id") == 0)
            strcpy(s->id, attribute[i+1]);
        else if (strcmp(attribute[i], "speed") == 0)
            s->ballSpd = atof(attribute[i+1]);
        else if (strcmp(attribute[i], "start") == 0)
            s->ballStartCount = atoi(attribute[i+1]);
        else if (strcmp(attribute[i], "score") == 0)
            s->gaugeScore = atoi(attribute[i+1]);
        else if (strcmp(attribute[i], "repeat") == 0)
            s->repeatChance = atoi(attribute[i+1]);
        else if (strcmp(attribute[i], "colors") == 0)
            s->ballColors = atoi(attribute[i+1]);
        else if (strcmp(attribute[i], "single") == 0)
            s->singleChance = atoi(attribute[i+1]);
        else if (strcmp(attribute[i], "partime") == 0)
            s->partTime = atoi(attribute[i+1]);
        else if (strcmp(attribute[i], "slowfactor") == 0)
            s->slowFactor = atof(attribute[i+1]);
    }
}


static void LevelParser_ParseStageProgression(
    void *data, const char *element, const char **attribute
) {

    for (int i = 0; i < STAGE_COUNT; i++)
        levelMgr.stages[i].levelsLen = 0;

    for (int i = 0; attribute[i]; i += 2) {
        if (strncmp(attribute[i], "stage", 5) == 0) {
            char* cid = strtok((char*)attribute[i], "stage");
            int stageID = atoi(cid)-1;

            char* gID = strtok((char*)attribute[i+1], ",");
            while (gID) {
                for (int i = 0; i < levelMgr.graphicsLen; i++) {
                    if (strcmp(gID, levelMgr.graphics[i].id) == 0) {
                        Level* ptr = realloc(
                            levelMgr.stages[stageID].levels,
                            sizeof(Level) * (levelMgr.stages[stageID].levelsLen+1));
                        if (!ptr) {
                            Engine_PushErrorFile("levels.xml", "Out of Memory!");
                            return;
                        }

                        levelMgr.stages[stageID].levels = ptr;
                        levelMgr.stages[stageID].levelsLen++;

                        Level* lv = &levelMgr.stages[stageID].levels[levelMgr.stages[stageID].levelsLen-1];
                        lv->settingsID = NULL;
                        lv->graphicsID = i;
                        break;
                    }
                }
                gID = strtok(NULL, ",");
            }
        } else if (strncmp(attribute[i], "diffi", 5) == 0) {
            char* cid = strtok((char*)attribute[i], "diffi");
            int stageID = atoi(cid)-1;

            char* sID = strtok((char*)attribute[i+1], ",");
            int j = 0;
            while (sID) {
                for (int i = 0; i < levelMgr.settingsLen; i++) {
                    if (strcmp(sID, levelMgr.settings[i].id) == 0) {
                        Level* lv = &levelMgr.stages[stageID].levels[j];
                        lv->settingsID  = malloc(sizeof(int));
                        lv->settingsID[0] = i;
                        break;
                    }
                }
                sID = strtok(NULL, ",");
                j++;
            }
        }
    }
}


void XML_StartElement(void *data, const char *element, const char **attribute) {
    if (strcmp(element, "Graphics") == 0) {
        LevelParser_ParseGraphics(data, element, attribute);
    } else if (xmlDepth == 2 && strcmp(element, "TreasurePoint") == 0) {
        LevelParser_ParseTreasurePoints(data, element, attribute);
    } else if (strcmp(element, "Settings") == 0) {
        LevelParser_ParseSettings(data, element, attribute);
    } else if (strcmp(element, "LevelProgression") == 0) {
        // TODO
    } else if (strcmp(element, "Level") == 0) {
        // TODO
    } else if (strcmp(element, "StageProgression") == 0) {
        LevelParser_ParseStageProgression(data, element, attribute);
    }

    xmlDepth++;
}

void XML_EndElement(void *data, const char *element) {
    xmlDepth--;
}

int LevelMgr_LoadLevels(const char* fileName) {
    levelMgr.graphics = NULL;
    levelMgr.graphicsLen = 0;
    levelMgr.settings = NULL;
    levelMgr.settingsLen = 0;
    levelMgr.survivalLevels = NULL;
    levelMgr.survivalLevelsLen = 0;

    for (int i = 0; i < 11; i++) {
        for (int j = 0; j < 11; j++) {
            levelMgr.bestScore[i][j] = 0;
            levelMgr.bestTime[i][j]  = 0;
        }
    }

    int done;

    char path[STR_PATH_BUFFER_SIZE];
    snprintf(path, STR_PATH_BUFFER_SIZE, "%s/%s/%s", engine.contentPath, PATH_LEVEL, fileName);

    char* buff = malloc(XML_BUFF_SIZE);
    if (!buff) {
        Engine_PushErrorFile(path, "Out of memory!");
        return 0;
    }

    FILE *fp = fopen(path, "r");
    if (!fp) {
        Engine_PushErrorFile(path, "�� ������� ������� ����!");
        return 0;
    }

    XML_Parser parser = XML_ParserCreate(NULL);
    XML_SetElementHandler(parser, XML_StartElement, XML_EndElement);

    do {
        int len = (int)fread(buff, 1, XML_BUFF_SIZE, fp);
        done = len < XML_BUFF_SIZE;
        if (XML_Parse(parser, buff, len, done) == XML_STATUS_ERROR) {
            Engine_PushErrorFile(path, XML_ErrorString(XML_GetErrorCode(parser)));
            free(buff);
            fclose(fp);
            XML_ParserFree(parser);
            return 0;
        }
    } while(!done);

    free(buff);
    fclose(fp);
    XML_ParserFree(parser);

    if (!LevelMgr_LoadProgress())
        return 0;

    return 1;
}

int LevelMgr_SaveProgress() {
    FILE* file = fopen("progress.bin", "wb");
    if (!file) {
        return 0;
    }

    fputs("zumahdprog", file);
    for (int i = 0; i < LEVELS_COUNT; i++) {
        for (int j = 0; j < 4; j++) {
            fwrite(&levelMgr.bestScore[i][j],
                sizeof(int), 1, file);
            fwrite(&levelMgr.bestTime[i][j], 
                sizeof(int), 1, file);
        }
    }

    fclose(file);
    return 1;
}

int LevelMgr_LoadProgress() {
    FILE* file = fopen("progress.bin", "rb");
    if (!file) {
        if (!LevelMgr_SaveProgress()) {
            Engine_PushError("Error reading file \"progress.bin\".",
                "Could not open file for reading.");
            return 0;
        }
        return 1;
    }

    char buff[11];
    fgets(buff, 11, file);
    if (strcmp(buff, "zumahdprog") != 0) {
        Engine_PushError("Error reading file \"progress.bin\".",
            "Wrong file type.");
        fclose(file);
        return 0;
    }

    for (int i = 0; i < LEVELS_COUNT; i++) {
        for (int j = 0; j < 4; j++) {
            if (fread(&levelMgr.bestScore[i][j],
                sizeof(int), 1, file) != 1) {
                    Engine_PushError("File read error \"progress.bin\".",
                        "The file is damaged.");
                    fclose(file);
                    return 0;
                }
            
            if (fread(&levelMgr.bestTime[i][j], 
                sizeof(int), 1, file) != 1) {
                    Engine_PushError("File read error \"progress.bin\".",
                        "The file is damaged.");
                    fclose(file);
                    return 0;
                }
        }
    }

    fclose(file);
    return 1;
}

Stage* LevelMgr_GetStage(int stageID) {
    if (stageID < 0 || stageID >= STAGE_COUNT)
        return NULL;

    return &levelMgr.stages[stageID];
}

Level* LevelMgr_GetLevelFromStage(int stageID, int lvID) {
    if (stageID < 0 || stageID >= STAGE_COUNT)
        return NULL;

    if (lvID < 0 || lvID >= levelMgr.stages[stageID].levelsLen)
        return NULL;

    return &levelMgr.stages[stageID].levels[lvID];
}

LevelGraphics* LevelMgr_GetLevelGraphics(Level* lv) {
    if (!lv)
        return NULL;

    return &levelMgr.graphics[lv->graphicsID];
}

LevelSettings* LevelMgr_GetLevelSettings(Level* lv, int settingID) {
    if (!lv)
        return NULL;

    if (settingID < 0)
        return NULL;

    return &levelMgr.settings[lv->settingsID[settingID]];
}

int LevelMgr_Free() {
    for (int i = 0; i < levelMgr.graphicsLen; i++)
        free(levelMgr.graphics[i].coinsPos);

    free(levelMgr.graphics);
    free(levelMgr.settings);

    for (int i = 0; i < STAGE_COUNT; i++)
        free(levelMgr.stages[i].levels);
}

////////////////////////////////////
////////////////////////////////////

int Level_Load(Level* level) {
    char path[STR_PATH_BUFFER_SIZE];

    /* Defensive checks */
    FILE* dbg = fopen("/tmp/zuma_level_load.log", "a");
    if (!level) {
        if (dbg) { fprintf(dbg, "Level_Load: level==NULL\n"); fclose(dbg); }
        return 0;
    }
    if (level->graphicsID < 0 || level->graphicsID >= (int)levelMgr.graphicsLen) {
        if (dbg) { fprintf(dbg, "Level_Load: invalid graphicsID=%d (graphicsLen=%u)\n", level->graphicsID, levelMgr.graphicsLen); fclose(dbg); }
        return 0;
    }

    snprintf(
        path, STR_PATH_BUFFER_SIZE,
        "%s/%s/%s/%s.jpg", 
        engine.contentPath,
        PATH_LEVEL,
        levelMgr.graphics[level->graphicsID].id,
        levelMgr.graphics[level->graphicsID].textureFile
    );
    if (dbg) { fprintf(dbg, "Level_Load: texture path='%s'\n", path); fflush(dbg); }
    level->texture = Engine_TextureLoad(path); 
    if (!level->texture) {
        if (dbg) { fprintf(dbg, "Level_Load: Engine_TextureLoad returned NULL for '%s'\n", path); fclose(dbg); }
        return 0;
    }

    level->textureTopLayer = NULL;
    if (!(strcmp(levelMgr.graphics[level->graphicsID].textureTopLayerFile, "none") == 0)) {
        snprintf(
            path, STR_PATH_BUFFER_SIZE,
            "%s/%s/%s/%s.png", 
            engine.contentPath,
            PATH_LEVEL,
            levelMgr.graphics[level->graphicsID].id,
            levelMgr.graphics[level->graphicsID].textureTopLayerFile
        );
        level->textureTopLayer = Engine_TextureLoad(path); 
    }

    level->spiral2 = NULL;
    
    snprintf(
        path, STR_PATH_BUFFER_SIZE,
        "%s/%s/%s/%s.dat", 
        engine.contentPath,
        PATH_LEVEL,
        levelMgr.graphics[level->graphicsID].id,
        levelMgr.graphics[level->graphicsID].spiralFile
    );
    if (dbg) { fprintf(dbg, "Level_Load: spiral path='%s'\n", path); fflush(dbg); }
    FILE* file = fopen(path, "rb");
    if (!file) {
        if (dbg) { fprintf(dbg, "Level_Load: failed to open spiral file '%s'\n", path); fclose(dbg); }
        return 0;
    }

    if (fseek(file, 0x10, SEEK_SET) != 0) {
        if (dbg) { fprintf(dbg, "Level_Load: fseek failed on '%s'\n", path); fclose(dbg); }
        fclose(file); return 0;
    }


    int count = 0;
    if (fread(&count, sizeof(int), 1, file) != 1) {
        if (dbg) { fprintf(dbg, "Level_Load: fread count failed on '%s'\n", path); fclose(dbg); }
        fclose(file); return 0;
    }
    if (dbg) { fprintf(dbg, "Level_Load: spiral count=%d\n", count); fflush(dbg); }

    if (fseek(file, 0x14 + count * 10, SEEK_SET) != 0) {
        if (dbg) { fprintf(dbg, "Level_Load: fseek to data failed (count=%d) on '%s'\n", count, path); fclose(dbg); }
        fclose(file); return 0;
    }

    int c = 0;
    float cx = 0.0f, cy = 0.0f;
    if (fread(&c, sizeof(int), 1, file) != 1 ||
        fread(&cx, sizeof(float), 1, file) != 1 ||
        fread(&cy, sizeof(float), 1, file) != 1) {
        if (dbg) { fprintf(dbg, "Level_Load: failed to read spiral header (c/cx/cy) on '%s'\n", path); fclose(dbg); }
        fclose(file); return 0;
    }
    if (dbg) { fprintf(dbg, "Level_Load: spiral header c=%d cx=%f cy=%f\n", c, cx, cy); fflush(dbg); }

    level->spiralStart.x = cx;
    level->spiralStart.y = cy;

    if (c <= 1) {
        if (dbg) { fprintf(dbg, "Level_Load: invalid spiral length c=%d on '%s'\n", c, path); fclose(dbg); }
        fclose(file); return 0;
    }

    level->spiralLen = c - 1;
    level->spiral = malloc(sizeof(SpiralDot) * level->spiralLen);
    if (!level->spiral) {
        if (dbg) { fprintf(dbg, "Level_Load: malloc failed for spiralLen=%d\n", level->spiralLen); fclose(dbg); }
        fclose(file); return 0;
    }
    if (dbg) { fprintf(dbg, "Level_Load: allocated spiral array len=%d\n", level->spiralLen); fflush(dbg); }

    int i;
    for (i = 0; i < level->spiralLen; i++) {
        unsigned char t1, t2;
        signed char sx, sy;
        if (fread(&t1, 1, 1, file) != 1 ||
            fread(&t2, 1, 1, file) != 1 ||
            fread(&sx, 1, 1, file) != 1 ||
            fread(&sy, 1, 1, file) != 1) {
            if (dbg) { fprintf(dbg, "Level_Load: failed to read spiral element %d/%d on '%s'\n", i, level->spiralLen, path); }
            free(level->spiral);
            fclose(file);
            if (dbg) fclose(dbg);
            return 0;
        }
        if (dbg && (i < 8 || i == level->spiralLen-1)) { fprintf(dbg, "Level_Load: spiral[%d]=t1=%u t2=%u sx=%d sy=%d\n", i, t1, t2, (int)sx, (int)sy); fflush(dbg); }

        level->spiral[i].t1 = (char)t1;
        level->spiral[i].t2 = (char)t2;
        level->spiral[i].dx = (float)sx / 100.0f;
        level->spiral[i].dy = (float)sy / 100.0f;
    }

    fclose(file);
    if (dbg) { fprintf(dbg, "Level_Load: loaded spiral with len=%d from '%s'\n", level->spiralLen, path); fclose(dbg); }
    return 1;
}

void Level_Free(Level* level) {
    SDL_DestroyTexture(level->texture);
    SDL_DestroyTexture(level->textureTopLayer);

    free(level->spiral);
    free(level->spiral2);
}

void Level_Draw(Level* lvl) {
    int w, h;
    SDL_RenderGetLogicalSize(engine.render, &w, &h);
    Engine_DrawTextureSDL(lvl->texture, w / 2, h / 2);
}

void Level_DrawTopLayer(Level* lvl) {
    int w, h;
    SDL_RenderGetLogicalSize(engine.render, &w, &h);
    Engine_DrawTextureSDL(lvl->textureTopLayer, w / 2, h / 2);
}

void Level_DrawDebug(Level* lvl) {
    float sx, sy;
    sx = (104 + lvl->spiralStart.x) * engine.scale_x;
    sy = lvl->spiralStart.y * engine.scale_y;
    SDL_SetRenderDrawColor(engine.render, 255, 255, 255, 160);
    for(int i = 0; i < lvl->spiralLen; i++) {
        if (lvl->spiral[i].t1)
            SDL_SetRenderDrawColor(engine.render,
                0, 255, 0, 255);
        else 
            SDL_SetRenderDrawColor(engine.render,
                255, 255, 255, 255);

        SDL_RenderDrawLineF(
            engine.render, 
            sx, 
            sy, 
            sx+lvl->spiral[i].dx * engine.scale_x, 
            sy+lvl->spiral[i].dy * engine.scale_y
        );

        /*if (lvl->spiral[i].t2) {
            SDL_SetRenderDrawColor(engine.render,
                0, 0, 255, 128);

            SDL_Rect rect = {sx, sy, 16, 16};
            SDL_RenderFillRect(engine.render, &rect);

            SDL_SetRenderDrawColor(engine.render,
                255, 255, 255, 255);
        }*/

        sx = sx+lvl->spiral[i].dx*engine.scale_x;
        sy = sy+lvl->spiral[i].dy*engine.scale_y;
    }

    LevelGraphics* g = LevelMgr_GetLevelGraphics(lvl);
    SDL_SetRenderDrawColor(engine.render, 0, 255, 0, 160);
    for(int i = 0; i < g->coinsLen; i++) {
        SDL_FRect rect = {
            (104 + g->coinsPos[i].x - 16)*engine.scale_x, 
            (g->coinsPos[i].y - 16)*engine.scale_y,
            32,
            32
        };
        SDL_RenderDrawRectF(engine.render, &rect);
    }
}

char* Level_GetInfo(Level* lvl) {
    char* info = malloc(512);
    if (!info) return NULL;

    int remaining = 512;
    int pos = 0;

    pos += snprintf(info + pos, remaining - pos, " *- Graphics -*\n");
    LevelGraphics* g = LevelMgr_GetLevelGraphics(lvl);
    pos += snprintf(info + pos, remaining - pos, "id: %s\n", g->id);
    pos += snprintf(info + pos, remaining - pos, "dispName: %s\n", g->dispName);
    pos += snprintf(info + pos, remaining - pos, "spiral: %s\n", g->spiralFile);
    pos += snprintf(info + pos, remaining - pos, "spiral2: %s\n", g->spiral2File);
    pos += snprintf(info + pos, remaining - pos, "texture: %s\n", g->textureFile);
    pos += snprintf(info + pos, remaining - pos, "top texture: %s\n", g->textureTopLayerFile);
    pos += snprintf(info + pos, remaining - pos, "frog x: %lg; y: %lg\n\n", g->frogPos.x, g->frogPos.y);

    pos += snprintf(info + pos, remaining - pos, " *- Settings -*\n");
    LevelSettings* s = LevelMgr_GetLevelSettings(lvl, 0);
    pos += snprintf(info + pos, remaining - pos, "id: %s\n", s->id);
    pos += snprintf(info + pos, remaining - pos, "part time: %d\n", s->partTime);
    pos += snprintf(info + pos, remaining - pos, "repeat chance: %d\n", s->repeatChance);
    pos += snprintf(info + pos, remaining - pos, "single chance: %d\n", s->singleChance);
    pos += snprintf(info + pos, remaining - pos, "slow factor: %f\n", s->slowFactor);
    pos += snprintf(info + pos, remaining - pos, "balls colors: %d\n", s->ballColors);
    pos += snprintf(info + pos, remaining - pos, "balls spd: %f\n", s->ballSpd);
    pos += snprintf(info + pos, remaining - pos, "balls start count: %d\n", s->ballStartCount);
    pos += snprintf(info + pos, remaining - pos, "score: %d\n", s->gaugeScore);

    return info;
}