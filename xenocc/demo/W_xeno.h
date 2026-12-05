#pragma once
#include <stdint.h>
#include <string.h>
extern const unsigned char W_blob[], W_blob_end[];
static const unsigned W_rows = 12288, W_cols = 2048;
static inline void W_gemv(const float *x, float *y) {
    const unsigned char *p = W_blob; uint32_t nb; memcpy(&nb, p + 12, 4);
    unsigned rpb = XENO_V7_BLK / W_cols;
    for (uint32_t b = 0; b < nb; b++) {
        uint32_t o; memcpy(&o, p + 16 + 4 * b, 4);
        xeno_v7_gemv_blk(p + o, x, W_cols, y + b * rpb);
    }
}
