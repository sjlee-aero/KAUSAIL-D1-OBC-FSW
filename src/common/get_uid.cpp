//
// Created by zz on 3.7.25.
//
#include "get_uid.h"

#define IFLASH0_ADDR 0x00400000

// Function must be placed in RAM section
__attribute__((section(".ramfunc")))
void ReadUniqueID(uint32_t *uniqueID)
{
    __disable_irq();
    uint32_t status;

    // Send Start Read Unique Identifier command (STUI)
    EFC_REGS->EEFC_FCR = EEFC_FCR_FKEY_PASSWD | EEFC_FCR_FCMD_STUI;

    // Wait for flash ready status to fall
    do {
        status = EFC_REGS->EEFC_FSR;
    } while ((status & EEFC_FSR_FRDY_Msk) == EEFC_FSR_FRDY_Msk);

    // Read the 128-bit unique identifier from flash memory mapping
    uniqueID[0] = *(uint32_t *)IFLASH0_ADDR;
    uniqueID[1] = *(uint32_t *)(IFLASH0_ADDR + 4);
    uniqueID[2] = *(uint32_t *)(IFLASH0_ADDR + 8);
    uniqueID[3] = *(uint32_t *)(IFLASH0_ADDR + 12);

    // Send Stop Read Unique Identifier command (SPUI)
    EFC_REGS->EEFC_FCR = EEFC_FCR_FKEY_PASSWD | EEFC_FCR_FCMD_SPUI;

    // Wait for flash ready status to rise
    do {
        status = EFC_REGS->EEFC_FSR;
    } while ((status & EEFC_FSR_FRDY_Msk) != EEFC_FSR_FRDY_Msk);

    __enable_irq();
}