/**
 * Bootloader definitions.
 *
 * This header may be used also in app code.
 */

#ifndef BL_DEFS_H
#define BL_DEFS_H
#include "samv71q21b.h"
// Memory parameters

#define BL_STAY_CMD_ID 0

// This is the address in the memory space (you can directly read from it). But
// hal functions like flash_{read,write} translate the addresses and expect
// address starting from zero.
#define BL_FLASH_START                      IFLASH_ADDR
#define BL_FLASH_END                        (IFLASH_ADDR + IFLASH_SIZE)
#define BL_FLASH_SECTOR_SIZE_B              (128*1024)

// Erase block - smallest region that can be erased in one go
// It is 16 pages, as this applies to all sectors. It might be smaller or
// larger, but that wouldn't apply to all sectors.
#define BL_FLASH_ERASE_BLOCK_SIZE_B         8192

#define BL_FLASH_PAGE_SIZE_B                512
#define BL_FLASH_PAGES_PER_SECTOR           (BL_FLASH_SECTOR_SIZE_B / BL_FLASH_PAGE_SIZE_B)
#define BL_FLASH_PAGES_PER_ERASE_BLOCK      (BL_FLASH_ERASE_BLOCK_SIZE_B / BL_FLASH_PAGE_SIZE_B)

#define BL_ERASE_BLOCKS_PER_SECTOR          (BL_FLASH_SECTOR_SIZE_B / BL_FLASH_ERASE_BLOCK_SIZE_B)

/** Flash protection region size in bytes */
#define BL_PR_REGION_SIZE_B                 (EFC_PAGES_PR_REGION * IFLASH_PAGE_SIZE)

/** Size of a writable EC'd flash cell, in bytes */
#define BL_FLASH_CELL_SIZE_B     16 // 128bit flash latch buffer
#define BL_FLASH_CELL_SIZE_W     (BL_FLASH_CELL_SIZE_B/4)

#define BL_RAM_START            IRAM_ADDR
#define BL_RAM_END              (IRAM_ADDR + IRAM_SIZE)



// magic numbers for BL commands
#define BL_APP_MAGIC_CRC_VALID              (0xC001B007)  // "cool, boot"
#define BL_CSP_MAGIC_GO                     (0x80070601)  // "boot go!"
#define BL_CSP_MAGIC_GO_TO                  (0x80070602)  // "boot go2"
#define BL_CSP_MAGIC_APP_CONFIG             (0x8007ACF6)  // "boot acfg"
#define BL_CSP_MAGIC_ERASE                  (0x8007E2A5)  // "boot eras"
#define BL_CSP_MAGIC_READ                   (0x80072EAD)  // "boot read"
#define BL_CSP_MAGIC_GET_CRC                (0x80070C7C)  // "boot crc"
#define BL_CSP_MAGIC_GET_APP_CFG            (0x86E7ACF6)  // "boot get acfg"
#define BL_CSP_MAGIC_SAVE_ROUTES            (0x80075275)  // "boot save rts"
#define BL_CSP_MAGIC_WRITE                  (0x8007217E)  // "boot rite"
#define BL_CSP_MAGIC_WRITE_BUF              (0x8007217B)  // "boot rit b"
#define BL_CSP_MAGIC_COMMIT_BUF             (0x8007CBFE)  // "boot commit buffer"
#define BL_CSP_MAGIC_STAY                   (0x800757A1)  // "boot stai"
#define BL_CSP_MAGIC_STAY_UNSAFE            (0x8007DADA)  // "boot danger"
#define BL_CSP_MAGIC_SET_HOSTNAME           (0x5E1EC01D)  // "selec id"

/*
 * We use the last register of General Purpose Backup Registers.
 * This should work, so long as Vbat is connected to Vdd or a battery is present.
 */

/** \brief GPBR hardware registers */
typedef struct {
    volatile uint32_t SYS_GPBR[8];    /**< (GPBR Offset: 0x00) General Purpose Backup Register 0 */
} Gpbr;

#define GPBR_ADDR (0x400E1890U)

#define BL_STAY_REGISTER (((Gpbr *)GPBR_ADDR)->SYS_GPBR[7])

/* Boot magic values used in the "stay" register */
#define BL_STAY_MAGIC            0x800757A1
#define BL_STAY_UNSAFE_MAGIC     0x57A1BAAD

// Memory layout

// - Bootloader ROM is in the first sector (0)
// - Bootloader persist is in the last sector (15)
// (this is to allow updating one or both ROMs by st-link without overwriting persist)

// App ROM and persist are in one contiguous block of sectors 1-14.
// The bootloader treats this as one memory area.

// Versions should fit to one sector (BL_FLASH_SECTOR_SIZE_B). The formula is
// BL_FLASH_SECTOR_SIZE_B >
//      (BL_PERSIST_MAX_VERSIONS * cell_aligned_sizeof(struct PersistPointer) +
//      (BL_PERSIST_MAX_VERSIONS * cell_aligned_sizeof(struct bl_config)
// So:
// 131072 > BL_PERSIST_MAX_VERSIONS * 32 + BL_PERSIST_MAX_VERSIONS * 352 => 333

#define BL_PERSIST_MAX_VERSIONS 333 // good value for bl_config size of 352 bytes (aligned)
#define BL_PERSIST_SECTOR_NUM   15

/* Initialize a `struct persist_handle` with the right fields for BL persist */
#define BL_PERSIST_MAKE_HANDLE() \
  {                                          \
    .sector_num = BL_PERSIST_SECTOR_NUM,     \
    .max_versions = BL_PERSIST_MAX_VERSIONS, \
  }

// What erase blocks can be erased by the bl erase command, MAX is inclusive. This is the app area.
#define BL_FLASH_ERASECMD_ERASE_BLOCK_MIN   BL_ERASE_BLOCKS_PER_SECTOR
#define BL_FLASH_ERASECMD_ERASE_BLOCK_MAX   (15 * BL_ERASE_BLOCKS_PER_SECTOR - 1)
#define BL_FLASH_MAX_ERASE_BLOCK            (16 * BL_ERASE_BLOCKS_PER_SECTOR - 1)

// App area parameters for bootloader
// These addresses are not the translated ones used by hal api
// (like flash_read). These adresses are memory mapped flash.
#define BL_FLASH_WRITECMD_ADDR_MIN          0x00420000 /* start of the app flash sector */
#define BL_FLASH_WRITECMD_ADDR_MAX          0x005DFFFF /* right before bootloader persist */
#define BL_FLASH_APP_START_DEFAULT          BL_FLASH_WRITECMD_ADDR_MIN /* app ROM can start from here */
/* full size of the app flash area */
#define BL_FLASH_APP_LEN_MAX  (BL_FLASH_WRITECMD_ADDR_MAX - BL_FLASH_WRITECMD_ADDR_MIN + 1)


#endif //BL_DEFS_H
