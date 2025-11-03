#pragma once

#ifdef __cplusplus
extern "C" {
#endif
#include <stdint.h>

extern struct bl_config_t bl_config;

void bl_ifc_load_config(void);
int8_t bl_ifc_get_node(void);
char *bl_ifc_get_hostname(void);
uint32_t bl_ifc_get_uid(void);
void bl_ifc_set_stay(void);

#ifdef __cplusplus
}
#endif