
/* by carstene1ns, 2026 - under the same license as miniaudio (PD/MIT-0) */

/* This implements a backend for miniaudio based on SDL2 */

#include <SDL2/SDL.h>

#include "miniaudio_sdl_driver.h"
#include "miniaudio_libvorbis.h"

static ma_engine *maEngine = NULL;
static ma_resource_manager maResMan;
static SDL_AudioDeviceID deviceID;

static void data_callback(void* pUserData, ma_uint8* pBuffer, int bufferSizeInBytes) {
    (void)pUserData;

    ma_uint32 bufferSizeInFrames = (ma_uint32)bufferSizeInBytes / ma_get_bytes_per_frame(ma_format_f32, ma_engine_get_channels(maEngine));
    ma_engine_read_pcm_frames(maEngine, pBuffer, bufferSizeInFrames, NULL);
}

ma_result miniaudio_sdl_driver_init(ma_engine *e) {
    maEngine = e;

    /* SDL */
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        return MA_NO_BACKEND;
    }

    SDL_AudioSpec desiredSpec, obtainedSpec;
    memset(&desiredSpec, 0, sizeof(SDL_AudioSpec));
    desiredSpec.freq = 44100;
    desiredSpec.format = AUDIO_F32;
    desiredSpec.channels = 2;
    desiredSpec.samples  = 512;
    desiredSpec.callback = data_callback;
    desiredSpec.userdata = NULL;

    deviceID = SDL_OpenAudioDevice(NULL, 0, &desiredSpec, &obtainedSpec,
        SDL_AUDIO_ALLOW_FREQUENCY_CHANGE|SDL_AUDIO_ALLOW_CHANNELS_CHANGE|SDL_AUDIO_ALLOW_SAMPLES_CHANGE);
    if (deviceID == 0) {
        return MA_NO_DEVICE;
    }

    /* miniaudio */
    ma_decoding_backend_vtable* pCustomBackendVTables[] = { ma_decoding_backend_libvorbis };

    ma_resource_manager_config resourceManagerConfig;
    resourceManagerConfig = ma_resource_manager_config_init();
    resourceManagerConfig.ppCustomDecodingBackendVTables = pCustomBackendVTables;
    resourceManagerConfig.customDecodingBackendCount = 1;
    ma_result result = ma_resource_manager_init(&resourceManagerConfig, &maResMan);
    if (result != MA_SUCCESS) {
        return result;
    }

    ma_engine_config engineConfig;
    engineConfig = ma_engine_config_init();
    engineConfig.pResourceManager = &maResMan;
    engineConfig.noDevice = MA_TRUE;
    engineConfig.channels = obtainedSpec.channels;
    engineConfig.sampleRate = obtainedSpec.freq;
    result = ma_engine_init(&engineConfig, e);
    if(result != MA_SUCCESS) {
        return result;
    }

    /* Start playback. */
    SDL_PauseAudioDevice(deviceID, 0);

    return MA_SUCCESS;
}

void miniaudio_sdl_driver_uninit() {
    ma_engine_uninit(maEngine);
    ma_resource_manager_uninit(&maResMan);

    SDL_CloseAudioDevice(deviceID);
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}
