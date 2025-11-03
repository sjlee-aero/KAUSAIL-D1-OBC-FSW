#ifndef _CRC32_H
#define _CRC32_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * Calculate single step of crc32
 */
uint32_t chksum_crc32_step(uint32_t crc, uint8_t byte);

/**
 * Calculate single step of crc32 by givin 4 byte integer
 */

uint32_t chksum_crc32_step_4b(uint32_t crc, uint32_t value);

/**
 * Caluclate crc32 of a block
 */
uint32_t chksum_crc32(const uint8_t *block, unsigned int length);


#ifdef __cplusplus
}
#endif

#endif
