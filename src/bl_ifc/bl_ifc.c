#include <bl_config_struct.h>
#include <bl_defs.h>
#include <dt/status.h>
#include <get_uid.h>
#include <persistent.h>
#include <string.h>

#include "bl_ifc.h"

struct bl_config_t bl_config = {};

const struct persist_handle bl_persist_handle = BL_PERSIST_MAKE_HANDLE();

void bl_ifc_load_config()
{
    LOG_MESSAGE(LOG_LVL_ALWAYS, "loading BL config in app");

    const void *ptr = NULL;
    uint32_t len = 0;
    int rv = persistent_read(&bl_persist_handle, &ptr, &len, NULL);
    if (rv != 0) {
        LOG_MESSAGE(LOG_LVL_ALWAYS, "fail to read BL config");
        // Don't restore the defaults as in bootloader
    } else {
        // Valid config slot found, copy config to RAM
        if (ptr && len == sizeof(struct bl_config_t)) {
            memcpy(&bl_config, ptr, len);
        }
    }
}

int8_t bl_ifc_get_node()
{
    return (int8_t) bl_config.node;
}

char *bl_ifc_get_hostname()
{
    // Ensure it's terminated. The nul bytes should already be there, this is
    // just paranoia.
    bl_config.hostname[BL_HOSTNAME_LEN - 1] = '\0';
    return bl_config.hostname;
}

void bl_ifc_set_stay()
{
    BL_STAY_REGISTER = BL_STAY_MAGIC;
}


uint32_t bl_ifc_get_uid()
{
    uint32_t uid=0U;
    ReadUniqueID(&uid);
    return uid;
}
