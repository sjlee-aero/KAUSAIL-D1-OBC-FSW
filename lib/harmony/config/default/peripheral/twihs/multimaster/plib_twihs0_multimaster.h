/*******************************************************************************
  TWIHS Peripheral Library Interface Header File

  Company
    Microchip Technology Inc.

  File Name
    plib_twihs0_master.h

  Summary
    TWIHS Master peripheral library interface.

  Description
    This file defines the interface to the TWIHS peripheral library.  This
    library provides access to and control of the associated peripheral
    instance.

  Remarks:

*******************************************************************************/

// DOM-IGNORE-BEGIN
/*******************************************************************************
* Copyright (C) 2018 Microchip Technology Inc. and its subsidiaries.
*
* Subject to your compliance with these terms, you may use Microchip software
* and any derivatives exclusively with Microchip products. It is your
* responsibility to comply with third party license terms applicable to your
* use of third party software (including open source software) that may
* accompany Microchip software.
*
* THIS SOFTWARE IS SUPPLIED BY MICROCHIP "AS IS". NO WARRANTIES, WHETHER
* EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS SOFTWARE, INCLUDING ANY IMPLIED
* WARRANTIES OF NON-INFRINGEMENT, MERCHANTABILITY, AND FITNESS FOR A
* PARTICULAR PURPOSE.
*
* IN NO EVENT WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE,
* INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY KIND
* WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF MICROCHIP HAS
* BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE FORESEEABLE. TO THE
* FULLEST EXTENT ALLOWED BY LAW, MICROCHIP'S TOTAL LIABILITY ON ALL CLAIMS IN
* ANY WAY RELATED TO THIS SOFTWARE WILL NOT EXCEED THE AMOUNT OF FEES, IF ANY,
* THAT YOU HAVE PAID DIRECTLY TO MICROCHIP FOR THIS SOFTWARE.
*******************************************************************************/
// DOM-IGNORE-END

#ifndef PLIB_TWIHS0_MULTIMASTER_H
#define PLIB_TWIHS0_MULTIMASTER_H

// *****************************************************************************
// *****************************************************************************
// Section: Included Files
// *****************************************************************************
// *****************************************************************************

#include "stdbool.h"

// DOM-IGNORE-BEGIN
#ifdef __cplusplus  // Provide C++ Compatibility

    extern "C" {

#endif
// DOM-IGNORE-END

/* TWIHS Transfer type

Summary:
List of transfer direction.

Description:
This enum defines the I2C transfer direction.

Remarks:
None.
*/

typedef enum
{
    /* TWIHS Master is writing to slave */
    TWIHS_MM_TRANSFER_DIR_WRITE = 0,

    /* TWIHS Master is reading from slave */
    TWIHS_MM_TRANSFER_DIR_READ  = 1,
}TWIHS_MM_TRANSFER_DIR;

/* TWIHS slave transfer event

  Summary:
    This enum defines list of possible events

  Description:
    This enum defines list of possible events passed to the application callback

  Remarks:
    None.
*/
typedef enum
{
    TWIHS_MM_TRANSFER_EVENT_NONE = 0U,

    /* Address match event */
    TWIHS_MM_TRANSFER_EVENT_ADDR_MATCH,

    /* Data sent by I2C Master is available */
    TWIHS_MM_TRANSFER_EVENT_RX_READY,

    /* I2C slave can respond to data read request from I2C Master */
    TWIHS_MM_TRANSFER_EVENT_TX_READY,

    /* I2C stop condition received or start condtion with other slave address detected */
    TWIHS_MM_TRANSFER_EVENT_TRANSMISSION_COMPLETE,

}TWIHS_MM_TRANSFER_EVENT;

typedef enum
{
    /* TWIHS PLib Task Error State */
    TWIHS_MM_STATE_ERROR = -1,

    /* TWIHS PLib Task Idle State */
    TWIHS_MM_STATE_IDLE,

    /* TWIHS PLib Task Address Send State */
    TWIHS_MM_STATE_ADDR_SEND,

    /* TWIHS PLib Task Read Transfer State */
    TWIHS_MM_STATE_TRANSFER_READ,

    /* TWIHS PLib Task Write Transfer State */
    TWIHS_MM_STATE_TRANSFER_WRITE,

    /* TWIHS PLib Task Transfer Complete State */
    TWIHS_MM_STATE_WAIT_FOR_TXCOMP,

    /* TWIHS PLib Task Transfer Done State */
    TWIHS_MM_STATE_TRANSFER_DONE,

} TWIHS_MM_STATE;

typedef void (*TWIHS_MM_CALLBACK)
(
        /* Transfer context */
        TWIHS_MM_TRANSFER_EVENT event,
        uintptr_t contextHandle

);

typedef enum
{
    /* No Error */
    TWIHS_MM_ERROR_NONE,

    /* Slave returned Nack */
    TWIHS_MM_ERROR_NACK,

    /* Bus error / Aribitration lost error */
    TWIHS_MM_BUS_ERROR

} TWIHS_MM_ERROR;

typedef struct
{
    bool    in_slave_state;

    uint16_t address;
    uint8_t *writeBuffer;
    uint8_t *readBuffer;
    size_t  writeSize;
    size_t  readSize;
    size_t  writeCount;
    size_t  readCount;

    /* State */
    TWIHS_MM_STATE state;

    /* Transfer status */
    TWIHS_MM_ERROR error;

    /* Transfer Event Callback */
    TWIHS_MM_CALLBACK callback;

    /* Transfer context */
    uintptr_t context;

    //properties from slave_common
    bool                        isBusy;
    bool                        isAddrMatchEventNotified;
    bool                        isFirstTxPending;

} TWIHS_MULTIMASTER_OBJ;


typedef struct
{
    /* TWIHS Clock Speed */
    uint32_t clkSpeed;

} TWIHS_MM_TRANSFER_SETUP;

// *****************************************************************************
// *****************************************************************************
// Section: Interface Routines
// *****************************************************************************
// *****************************************************************************

void TWIHS0_MM_Initialize( void );
void TWIHS0_MM_Initialize2(bool as_master, uint16_t bitrate_kbps, uint16_t address);

void TWIHS0_MM_CallbackRegister( TWIHS_MM_CALLBACK callback, uintptr_t contextHandle );

bool TWIHS0_MM_IsBusy( void );

bool TWIHS0_MM_Read( uint16_t address, uint8_t *pdata, size_t length );

bool TWIHS0_MM_Write( uint16_t address, uint8_t *pdata, size_t length );

bool TWIHS0_MM_WriteRead( uint16_t address, uint8_t *wdata, size_t wlength, uint8_t *rdata, size_t rlength );

TWIHS_MM_ERROR TWIHS0_MM_ErrorGet( void );

bool TWIHS0_MM_TransferSetup( TWIHS_MM_TRANSFER_SETUP* setup, uint32_t srcClkFreq );

void TWIHS0_MM_TransferAbort( void );

uint8_t TWIHS0_MM_ReadByte(void);

void TWIHS0_MM_NACKDataPhase(bool isNACKEnable);

bool TWIHS0_MM_SwitchToMaster(uint16_t address, uint16_t bitrate_kbps);
bool TWIHS0_MM_SwitchToSlave(uint16_t address, uint16_t bitrate_kbps);

// DOM-IGNORE-BEGIN
#ifdef __cplusplus  // Provide C++ Compatibility

    }

#endif
// DOM-IGNORE-END

#endif //PLIB_TWIHS0_MULTIMASTER_H
