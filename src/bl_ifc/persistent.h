/**
 * Persistent storage for a configuration struct with checksum checking and back-up copies.
 */

#ifndef _BL_PERSISTENT_H
#define _BL_PERSISTENT_H

#include <stdint.h>

//#include "persistent_io.h"

struct persist_handle {
  /** Persistent store sector number */
  uint32_t sector_num;
  /**
   * Size of the revision table, each entry uses 32 bytes (sizeof(struct
   * PersistPointer)).
   * The table resides at the beginning of the persist sector.
   *
   * Table size MUST NOT be changed once the persist is inited and written.
   * The persistent data starts immediately after the revision table.
   */
  uint32_t max_versions;
};

/**
 * Read persistent data. Find the latest version and verify its checksum. If it fails, go to an earlier version.
 *
 * The persistence system uses a "pointer table" at the start of the persistent area.
 *
 * Compared to storing the pointers as a linked list together with the data, this means only a fixed pre-defined
 * number of versions can be stored before an erase, but it also makes the memory protected from bit flips in the
 * pointers area - we always know where the next pointer should be, even if one is corrupted.
 *
 * The end of the pointers table is clearly indicated by an empty flash cell (all 0xFF) or the end address
 * of the pointers area.
 *
 * @param[out] ptr - a pointer into the flash memory
 * @param[out] len - a length of the found region in bytes
 * @param[out] tag - tag attached to the record
 * @return 0=success, -EINVAL if args are invalid, -ENOENT if no data found
 */
int persistent_read(const struct persist_handle *pHandle, const void **ptr, uint32_t *len, uint32_t *tag);

/**
 * Write new data to bootloader persistence memory.
 * Performs sector erase if required.
 *
 * @param[in] record_data source pointer to copy from
 * @param record_len src length in bytes, must be multiple of FLASH_CELLSZ (16)
 * @param tag additional data attached to the record, e.g. for versioning
 * @return 0=success, -EINVAL if args are invalid
 */
int persistent_write(const struct persist_handle *pHandle, const void *record_data, uint32_t record_len, uint32_t tag);

/**
 * Erase the bootloader persistence memory.
 * Do not use when just updating - write takes care of erasing when needed.
 *
 * @return 0=success
 */
int persistent_erase(const struct persist_handle *pHandle);

#endif
