
/* by carstene1ns, 2026 - under the same license as miniaudio (PD/MIT-0) */

/* This implements a data source that decodes IT streams via libxmp */

#include "miniaudio_libxmp_data_source.h"

#include <xmp.h>
#include <stdio.h>
#include <string.h> /* For memset(). */

#define XMP_FMT ma_format_s16
#define XMP_FREQ 44100
#define XMP_CHAN 2

static int g_loops = 1;

static ma_result ma_libxmp_ds_read(ma_data_source* pDataSource, void* pFramesOut, ma_uint64 frameCount, ma_uint64* pFramesRead) {
    if (pFramesRead != NULL) {
        *pFramesRead = 0;
    }
    if (frameCount == 0) {
        return MA_INVALID_ARGS;
    }

    ma_libxmp_ds *pXmp = (ma_libxmp_ds *)pDataSource;
    if (pXmp == NULL) {
        return MA_INVALID_ARGS;
    }

    ma_result result;
    ma_uint64 framesRead = 0;
    int res = xmp_play_buffer(pXmp->ctx, pFramesOut,
        (int)(frameCount * ma_get_bytes_per_frame(XMP_FMT, XMP_CHAN)), g_loops);
    if (res == -XMP_ERROR_STATE) {
        result = MA_ERROR; /* Error while decoding. */
    } else if (res == -XMP_END) {
        result = MA_AT_END; /* Module ended without looping */
    } else {
        framesRead = frameCount;
        result = MA_SUCCESS;
    }

#if 0
    struct xmp_frame_info fi;
    xmp_get_frame_info(pXmp->ctx, &fi);
    printf("pos: %3d row: %3d/%3d (seq: %2d) (%d frames)\n",
        fi.pos, fi.row, fi.num_rows, fi.sequence, frameCount);
#endif

    if (pFramesRead != NULL) {
        *pFramesRead = framesRead;
    }

    return result;
}

static ma_result ma_libxmp_ds_get_data_format(ma_data_source* pDataSource, ma_format* pFormat, ma_uint32* pChannels, ma_uint32* pSampleRate, ma_channel* pChannelMap, size_t channelMapCap) {
    /* Defaults for safety. */
    if (pFormat != NULL) {
        *pFormat = ma_format_unknown;
    }
    if (pChannels != NULL) {
        *pChannels = 0;
    }
    if (pSampleRate != NULL) {
        *pSampleRate = 0;
    }
    if (pChannelMap != NULL) {
        memset(pChannelMap, 0, sizeof(*pChannelMap) * channelMapCap);
    }

    if (pDataSource == NULL) {
        return MA_INVALID_OPERATION;
    }

    if (pFormat != NULL) {
        *pFormat = XMP_FMT;
    }
    if (pChannels != NULL) {
        *pChannels = XMP_CHAN;
    }
    if (pSampleRate != NULL) {
        *pSampleRate = XMP_FREQ;
    }
    if (pChannelMap != NULL) {
        ma_channel_map_init_standard(ma_standard_channel_map_default, pChannelMap, channelMapCap, 2);
    }

    return MA_SUCCESS;
}

static ma_result ma_libxmp_ds_seek(ma_data_source* pDataSource, ma_uint64 frameIndex) {
    return MA_NOT_IMPLEMENTED;
}

static ma_result ma_libxmp_ds_get_cursor(ma_data_source* pDataSource, ma_uint64* pCursor) {
    return MA_NOT_IMPLEMENTED;
}

static ma_result ma_libxmp_ds_get_length(ma_data_source* pDataSource, ma_uint64* pLength) {
    return MA_NOT_IMPLEMENTED;
}

static ma_result ma_libxmp_ds_set_looping(ma_data_source* pDataSource, ma_bool32 isLooping) {
    g_loops = isLooping ? 0 : 1;
}

static ma_data_source_vtable g_ma_libxmp_ds_vtable = {
    ma_libxmp_ds_read,
    ma_libxmp_ds_seek,
    ma_libxmp_ds_get_data_format,
    ma_libxmp_ds_get_cursor,
    ma_libxmp_ds_get_length,
    ma_libxmp_ds_set_looping,
    0 /* flags */
};

MA_API ma_result ma_libxmp_ds_init(const char* pFilePath, ma_libxmp_ds* pXmp) {
    if (pXmp == NULL) {
        return MA_INVALID_ARGS;
    }
    memset(pXmp, 0, sizeof(*pXmp));

    ma_data_source_config baseConfig;
    baseConfig = ma_data_source_config_init();
    baseConfig.vtable = &g_ma_libxmp_ds_vtable;

    ma_result result = ma_data_source_init(&baseConfig, &pXmp->base);
    if (result != MA_SUCCESS) {
        return result; /* Failed to initialize the base data source. */
    }

    pXmp->ctx = xmp_create_context();
    if (pXmp->ctx == NULL) {
        ma_data_source_uninit(&pXmp->base);
        return MA_OUT_OF_MEMORY;
    }

    /* These settings can be fine-tuned */
    xmp_set_player(pXmp->ctx, XMP_PLAYER_INTERP, XMP_INTERP_LINEAR);
    xmp_set_player(pXmp->ctx, XMP_PLAYER_DSP, XMP_DSP_ALL);
    xmp_set_player(pXmp->ctx, XMP_PLAYER_AMP, 1); // add loudness
    xmp_set_player(pXmp->ctx, XMP_PLAYER_DEFPAN, 50);

    int res = xmp_load_module(pXmp->ctx, pFilePath);
    if (res < 0) {
        ma_data_source_uninit(&pXmp->base);
        xmp_free_context(pXmp->ctx);
        return MA_INVALID_FILE;
    }
    xmp_start_player(pXmp->ctx, XMP_FREQ, 0);

    return MA_SUCCESS;
}

MA_API void ma_libxmp_ds_uninit(ma_libxmp_ds* pXmp) {
    if (pXmp == NULL) {
        return;
    }

    xmp_stop_module(pXmp->ctx);
    xmp_end_player(pXmp->ctx);
    xmp_release_module(pXmp->ctx);
    xmp_free_context(pXmp->ctx);
    ma_data_source_uninit(&pXmp->base);
}
