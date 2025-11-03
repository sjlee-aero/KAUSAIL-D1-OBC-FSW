#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stddef.h>

#include <sys/errno.h>
#include <memory.h>
#include "definitions.h"

#include "persistent.h"
#include "bl_defs.h"
#include "crc32.h"

#define PERSIST_MAGIC 0x8007da7a // boot data


uint32_t persistent_crc_of_buffer(const void *buf, uint32_t buf_len)
{
    if (buf_len % 4U != 0U) {
        LOG_MESSAGE(LOG_LVL_ERROR, "crc len must be word aligned");
        return 0U;
    }
    return chksum_crc32(buf, buf_len);
}

struct PersistPointer {
    /** Magic word identifying this as a valid record */
    uint32_t magic;
    /** Address of the data */
    uint32_t start;
    /** Length of the data. The actual amount of flash memory used may be greater due to alignment. */
    uint32_t len;
    /** CRC of the data */
    uint32_t crc;
    /** Arbitrary tag */
    uint32_t tag;
    uint32_t _pad[2];
    /** CRC of the preceding fields, must be the last field in the pointer! */
    uint32_t pointer_crc;
};

// TODO Handle PersistPointer smaller than flash cell size (align accesses) and
// remove that assert then. This is useful only for porting to different
// architectures.
_Static_assert(sizeof(struct PersistPointer) >= BL_FLASH_CELL_SIZE_B, "persist pointer has wrong size!");


/** Get address of the version table (and also the start of the persist sector) */
static const void *persist_table_start(const struct persist_handle *pHandle)
{
    return (void *) (BL_FLASH_START + BL_FLASH_SECTOR_SIZE_B * pHandle->sector_num);
}

/** Get version table size in bytes */
static uint32_t persist_table_len(const struct persist_handle *pHandle)
{
    return pHandle->max_versions * sizeof(struct PersistPointer);
}

/** Get start address of the data area */
static const void *persist_data_start(const struct persist_handle *pHandle)
{
    return persist_table_start(pHandle) + persist_table_len(pHandle);
}

/** Get persist data area size in bytes */
static uint32_t persist_data_len(const struct persist_handle *pHandle)
{
    return BL_FLASH_SECTOR_SIZE_B - persist_table_len(pHandle);
}

/** Thoroughly check if the persist pointer struct is all pristine bytes (erased Flash) */
static bool is_persist_pointer_clean(const struct PersistPointer *pointer)
{
    const uint8_t *p = (const void *) pointer;
    for (int i = 0; i < sizeof(struct PersistPointer); i++) {
        if (*p++ != 0xFF) {
            // flash corruption?
            return false;
        }
    }
    return true;
}

static bool is_pointer_valid(const struct PersistPointer *cursor, uint32_t data_start, uint32_t data_len)
{
    // CRC is slow, so first check the values for obvious nonsense.
    if (cursor->magic != PERSIST_MAGIC) { return false; }
    if (cursor->start < data_start) { return false; }
    if (cursor->len > data_len) { return false; }
    if (cursor->start + cursor->len >= data_start + data_len) { return false; }

    const uint32_t expected = cursor->pointer_crc;
    const uint32_t real = persistent_crc_of_buffer(cursor, sizeof(struct PersistPointer) - sizeof(uint32_t));
    return expected == real;
}


static const struct PersistPointer *find_first_empty_slot(const void *table_start, const void *data_start)
{
    const struct PersistPointer *cursor = table_start;
    while ((const void *) cursor < data_start) {
        // Faster checking, we don't need to calculate CRC just to find an empty slot.
        if (is_persist_pointer_clean(cursor)) {
            return cursor;
        }
        cursor++; // incrementing a typed pointer advanced by the length of the type!
    }
    return NULL;
}

static const struct PersistPointer *find_last_valid_slot_before(
    const struct PersistPointer *before,
    const void *table_start,
    const void *data_start,
    uint32_t data_len)
{
    const struct PersistPointer *lastValidSlot = NULL;
    if (before != NULL && before != table_start) {
        // Find the last really valid slot
        lastValidSlot = before - 1; // this advances one whole slot

        do {
            if (is_pointer_valid(lastValidSlot, (uint32_t) data_start, data_len)) {
                LOG_PRINT(LOG_LVL_ALWAYS,"Found latest valid slot at %p", lastValidSlot);
                return lastValidSlot;
            }
            LOG_PRINT(LOG_LVL_ALWAYS,"slot %p is bad, try older", lastValidSlot);
        } while ((void *) (--lastValidSlot) >= table_start);
    }
    return NULL;
}

int persistent_read(const struct persist_handle *pHandle, const void **ptr, uint32_t *len, uint32_t *tag)
{
    if (!ptr || !len) { /* tag can be null as Don't Care */
        LOG_PRINT(LOG_LVL_ALWAYS,"NULL arg");
        return -EINVAL;
    }

    const void *table_start = persist_table_start(pHandle);
    const void *data_start = persist_data_start(pHandle);
    const uint32_t data_len = persist_data_len(pHandle);

    const struct PersistPointer *lastValidSlot = NULL;

    {
        // Start by finding the first empty slot. If found, the last valid slot will be somewhere before it.
        // This way we don't have to calculate checksums of every slot just to find the last good one.
        const struct PersistPointer *emptySlot = find_first_empty_slot(table_start, data_start); // we'll write the pointer here
        if (emptySlot == NULL) {
            // pretend an empty slot was just past the end of the table, for the purpose of looking at preceding slots
            emptySlot = data_start;
        }
        lastValidSlot = find_last_valid_slot_before(emptySlot, table_start, data_start, data_len);
    }

    if (NULL == lastValidSlot) {
        LOG_PRINT(LOG_LVL_ALWAYS,"persist - no valid data found");
        *ptr = NULL;
        *len = 0;
        return -ENOENT;
    }

    // we have a valid pointer, check CRC of the data
    while (1) {
        uint32_t crc = persistent_crc_of_buffer((void *) lastValidSlot->start, lastValidSlot->len);

        if (crc == lastValidSlot->crc) {
            LOG_PRINT(LOG_LVL_ALWAYS,"persist - read OK");
            // the checksum matches!
            *ptr = (void *) lastValidSlot->start;
            *len = lastValidSlot->len;
            if (tag) { *tag = lastValidSlot->tag; }
            return 0;
        } else {
            LOG_PRINT(LOG_LVL_ALWAYS,"persist - data CRC fail, try older");
        }

        // fall back to a previous valid slot
        while (1) {
            // if this was the first slot already, we didn't find anything
            if ((void *) lastValidSlot == table_start) {
                LOG_PRINT(LOG_LVL_ALWAYS,"persist - no valid data found");
                *ptr = NULL;
                *len = 0;
                return -ENOENT;
            }

            LOG_PRINT(LOG_LVL_ALWAYS,"persist - try older version");
            lastValidSlot--;
            // Check fields and CRC in the next slot to try
            if (is_pointer_valid(lastValidSlot, (uint32_t) data_start, data_len)) {
                break; // continue the outer loop, testing the data checksum
            }
        }
    }
}
