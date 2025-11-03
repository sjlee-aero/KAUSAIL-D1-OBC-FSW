/**
 * Bootloader config struct.
 *
 * May be accessed from app via BL persist API
 */

#ifndef _DT_BL_CONFIG_STRUCT_H
#define _DT_BL_CONFIG_STRUCT_H

#include <stdint.h>

// Both affect the bl config struct!
#define BL_HOSTNAME_LEN 20
// This might be smaller, but an update would change bl_config struct, so leave
// the size as is at the moment.
#define BL_RTABLE_LEN 256

#define BL_NUM_BOOT_SLOTS 5

struct __attribute__((packed)) bl_boot_slot {
    // App code start address
    // This is the physical address. It is not the translated one
    // (which starts from zero) which is passed to hal functions.
    uint32_t addr;

    // App code length
    uint32_t len;

    // App code CRC
    uint32_t crc;
};

/**
 * Bootloader configuration structure. This struct is saved in BL persist.
 *
 * App and bootloader must be compiled with the same version of the struct, or bad things can happen!
 */
struct __attribute__((packed)) bl_config_t {
    // Bootloader CSP node address
    uint8_t node;

    // Index of the last used boot slot, which will be used again to reboot
    uint8_t active_boot_slot;

    // Number of allowed boot attempts, set when issuing the BL GO command and decremented each time BL jumps to app.
    // When exhausted (0), BL disables comm watchdog and stays as if the stay flag was set.
    uint16_t go_count;

    // (this table is word-aligned)
    struct bl_boot_slot boot_slots[BL_NUM_BOOT_SLOTS]; // 12 bytes per entry

    // Lifetime boot counter, for statistics.
    // Incremented each time BL jumps to app.
    uint32_t boot_count;

    // Bootloader CSP hostname
    char hostname[BL_HOSTNAME_LEN];

    // Bootloader CSP routing table
    char saved_rtable[BL_RTABLE_LEN];
};

#endif //_DT_BL_CONFIG_STRUCT_H
