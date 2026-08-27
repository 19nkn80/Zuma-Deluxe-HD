
/* by carstene1ns, 2026 - under the same license as miniaudio (PD/MIT-0) */

/* This implements a data source that decodes IT streams via libxmp */

#ifndef miniaudio_libxmp_ds_h
#define miniaudio_libxmp_ds_h

#ifdef __cplusplus
extern "C" {
#endif

#include "miniaudio.h"
#include <xmp.h>

/* the data_source */
typedef struct {
    ma_data_source_base base;
    /* custom data */
    xmp_context ctx;
} ma_libxmp_ds;

MA_API ma_result ma_libxmp_ds_init(const char* pFilePath, ma_libxmp_ds* pXmp);
MA_API void ma_libxmp_ds_uninit(ma_libxmp_ds* pXmp);

#ifdef __cplusplus
}
#endif
#endif  /* miniaudio_libxmp_ds_h */
