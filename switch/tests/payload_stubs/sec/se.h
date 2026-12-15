#pragma once
#include <openssl/sha.h>
static inline int se_calc_sha256_oneshot(void *hash, const void *data, u32 size) {
    return SHA256(data,size,hash) != NULL;
}
