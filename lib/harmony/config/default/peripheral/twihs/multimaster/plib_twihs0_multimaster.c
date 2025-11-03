/*******************************************************************************
  TWIHS Peripheral Library Source File

  Company
    Microchip Technology Inc.

  File Name
    plib_twihs0_master.c

  Summary
    TWIHS Master peripheral library interface.

  Description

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

// *****************************************************************************
// *****************************************************************************
// Included Files
// *****************************************************************************
// *****************************************************************************

#include "device.h"
#include "plib_twihs0_multimaster.h"
#include "interrupts.h"
#include "stdbool.h"
#include "definitions.h"

// *****************************************************************************
// *****************************************************************************
// Global Data
// *****************************************************************************
// *****************************************************************************

volatile static TWIHS_MULTIMASTER_OBJ twihs0Obj;

// *****************************************************************************
// *****************************************************************************
// TWIHS0 PLib Interface Routines
// *****************************************************************************
// *****************************************************************************
void TWIHS0_MM_Initialize(void) // called from sys_initialize()
{
    //don't do anything at this point, we will call TWIHS0_MM_Initialize2 in init task with our specific settings
    twihs0Obj.callback = NULL;

}
void TWIHS0_MM_Initialize2(bool as_master, uint16_t bitrate_kbps, uint16_t address)
{
    /* Reset the TWIHS Module */
    TWIHS0_REGS->TWIHS_CR = TWIHS_CR_SWRST_Msk;

    /* Disable the TWIHS Master/Slave Mode */
    TWIHS0_REGS->TWIHS_CR = TWIHS_CR_MSDIS_Msk | TWIHS_CR_SVDIS_Msk;

    // Set Baud rate
    //153,141,0 - 400kHz
    //149,149,2 - 100kHz
    if (bitrate_kbps == 400) {
        TWIHS0_REGS->TWIHS_CWGR = (TWIHS_CWGR_HOLD_Msk & TWIHS0_REGS->TWIHS_CWGR) | TWIHS_CWGR_CLDIV(153) | TWIHS_CWGR_CHDIV(141) | TWIHS_CWGR_CKDIV(0);
    }else {
        TWIHS0_REGS->TWIHS_CWGR = (TWIHS_CWGR_HOLD_Msk & TWIHS0_REGS->TWIHS_CWGR) | TWIHS_CWGR_CLDIV(149) | TWIHS_CWGR_CHDIV(149) | TWIHS_CWGR_CKDIV(2);
    }
    /* Configure slave address */
    TWIHS0_REGS->TWIHS_SMR = TWIHS_SMR_SADR(address);

    /* Clear the Transmit Holding Register and set TXRDY, TXCOMP flags */
    TWIHS0_REGS->TWIHS_CR = TWIHS_CR_THRCLR_Msk;

    if(as_master) {
        // Disable TXRDY, TXCOMP and RXRDY interrupts
        TWIHS0_REGS->TWIHS_IDR = TWIHS_IDR_TXCOMP_Msk | TWIHS_IDR_TXRDY_Msk | TWIHS_IDR_RXRDY_Msk;

        // Enables interrupt on nack and arbitration lost
        TWIHS0_REGS->TWIHS_IER = TWIHS_IER_NACK_Msk | TWIHS_IER_ARBLST_Msk;
    }else {
        /* Initialize the TWIHS PLIB Object */
        /* Enable interrupt for Slave Access and End of Slave Access */
        TWIHS0_REGS->TWIHS_IER = TWIHS_IER_SVACC_Msk | TWIHS_IER_EOSACC_Msk;
    }


    if(as_master) {
        // Enable Master Mode
        TWIHS0_REGS->TWIHS_CR = TWIHS_CR_MSEN_Msk;

        // Initialize the twihs PLib Object
        twihs0Obj.error = TWIHS_MM_ERROR_NONE;
        twihs0Obj.state = TWIHS_MM_STATE_IDLE;
        twihs0Obj.in_slave_state = false;
    }else {
        twihs0Obj.in_slave_state = true;
        twihs0Obj.isBusy = false;
        twihs0Obj.isFirstTxPending = false;
        twihs0Obj.isAddrMatchEventNotified = false;

        /* Enable Slave Mode */
        TWIHS0_REGS->TWIHS_CR = TWIHS_CR_SVEN_Msk;
    }
}

bool TWIHS0_MM_SwitchToMaster(uint16_t address, uint16_t bitrate_kbps){
    bool result = false;

    if(twihs0Obj.in_slave_state){
        // Read the peripheral status
        uint32_t status = TWIHS0_REGS->TWIHS_SR;

        uint32_t timeout = 100U;
        while((status & TWIHS_SR_TXCOMP_Msk) == 0U && timeout>0U) {// wait until TXCOMP flag is set to 1
            status = TWIHS0_REGS->TWIHS_SR;
            timeout--;
            vTaskDelay(pdMS_TO_TICKS(1U));
        }
        if(timeout==0U){
            result = false;
        }else {
            TWIHS0_MM_Initialize2(true, bitrate_kbps, address);
            result = true;
        }
    }else{
        result = true; // already is master
    }

    return result;
}

bool TWIHS0_MM_SwitchToSlave(uint16_t address, uint16_t bitrate_kbps){
    bool result = false;

    if(!twihs0Obj.in_slave_state){
        // Read the peripheral status
        uint32_t status = TWIHS0_REGS->TWIHS_SR;

        uint32_t timeout = 100U;
        while((status & TWIHS_SR_TXCOMP_Msk) == 0U && timeout>0U) {// wait until TXCOMP flag is set to 1
            status = TWIHS0_REGS->TWIHS_SR;
            timeout--;
            vTaskDelay(1U);
        }
        if(timeout==0) {
            result = false;
        }else {
            TWIHS0_MM_Initialize2(false, bitrate_kbps, address);
            result = true;
        }
    }else{
        result = true; // already is slave
    }

    return result;
}

static void TWIHS0_MM_InitiateRead( void )
{
    twihs0Obj.state = TWIHS_MM_STATE_TRANSFER_READ;

    TWIHS0_REGS->TWIHS_MMR |= TWIHS_MMR_MREAD_Msk;

    /* When a single data byte read is performed,
     * the START and STOP bits must be set at the same time
     */
    if(twihs0Obj.readSize == 1U)
    {
        TWIHS0_REGS->TWIHS_CR = TWIHS_CR_START_Msk | TWIHS_CR_STOP_Msk;
    }
    else
    {
        TWIHS0_REGS->TWIHS_CR = TWIHS_CR_START_Msk;
    }

    __enable_irq();

    TWIHS0_REGS->TWIHS_IER = TWIHS_IER_RXRDY_Msk | TWIHS_IER_TXCOMP_Msk;
}

static bool TWIHS0_MM_InitiateTransfer( uint16_t address, bool type )
{
    uint32_t timeoutCntr = 48000;

    // 10-bit Slave Address
    if( address > 0x007FU )
    {
        TWIHS0_REGS->TWIHS_MMR = TWIHS_MMR_DADR(((uint32_t)address & 0x00007F00U) >> 8U) | TWIHS_MMR_IADRSZ(1);

        // Set internal address
        TWIHS0_REGS->TWIHS_IADR = TWIHS_IADR_IADR((uint32_t)address & 0x000000FFU );
    }
    // 7-bit Slave Address
    else
    {
        TWIHS0_REGS->TWIHS_MMR = TWIHS_MMR_DADR(address) | TWIHS_MMR_IADRSZ(0);
    }

    twihs0Obj.writeCount = 0;
    twihs0Obj.readCount = 0;

    // Write transfer
    if(type == false)
    {
        // Single Byte Write
        if( twihs0Obj.writeSize == 1U )
        {
            // Single Byte write only
            if( twihs0Obj.readSize == 0U )
            {
                // Load last byte in transmit register, issue stop condition
                // Generate TXCOMP interrupt after STOP condition has been sent
                twihs0Obj.state = TWIHS_MM_STATE_WAIT_FOR_TXCOMP;

                TWIHS0_REGS->TWIHS_THR = TWIHS_THR_TXDATA(twihs0Obj.writeBuffer[0]);
                twihs0Obj.writeCount++;
                TWIHS0_REGS->TWIHS_CR = TWIHS_CR_STOP_Msk;
                TWIHS0_REGS->TWIHS_IER = TWIHS_IER_TXCOMP_Msk;
            }
            // Single Byte write and than read transfer
            else
            {
                // START bit must be set before the byte is shifted out. Hence disabled interrupt
                __disable_irq();

                TWIHS0_REGS->TWIHS_THR = TWIHS_THR_TXDATA(twihs0Obj.writeBuffer[0]);
                twihs0Obj.writeCount++;

                // Wait for control byte to be transferred before initiating repeat start for read
                while((TWIHS0_REGS->TWIHS_SR & (TWIHS_SR_TXCOMP_Msk | TWIHS_SR_TXRDY_Msk)) != 0U)
                {
                    /* Do Nothing */
                }

                while((TWIHS0_REGS->TWIHS_SR & (TWIHS_SR_TXRDY_Msk)) == 0U)
                {
                    if (timeoutCntr == 0U)
                    {
                        twihs0Obj.error = TWIHS_MM_BUS_ERROR;
                        __enable_irq();
                        return false;
                    }
                    timeoutCntr--;
                }

                type = true;
            }
        }
        // Multi-Byte Write
        else
        {
            twihs0Obj.state = TWIHS_MM_STATE_TRANSFER_WRITE;

            TWIHS0_REGS->TWIHS_THR = TWIHS_THR_TXDATA(twihs0Obj.writeBuffer[0]);
            twihs0Obj.writeCount++;

            TWIHS0_REGS->TWIHS_IER = TWIHS_IDR_TXRDY_Msk | TWIHS_IER_TXCOMP_Msk;
        }
    }
    // Read transfer
    if(type)
    {
        TWIHS0_MM_InitiateRead();
    }
    return true;
}

void TWIHS0_MM_CallbackRegister( TWIHS_MM_CALLBACK callback, uintptr_t contextHandle )
{
    if (callback != NULL)
    {
        twihs0Obj.callback = callback;

        twihs0Obj.context = contextHandle;
    }
}

TWIHS_MM_TRANSFER_DIR TWIHS0_MM_TransferDirGet(void)
{
    return ((TWIHS0_REGS->TWIHS_SR & TWIHS_SR_SVREAD_Msk) != 0U)? TWIHS_MM_TRANSFER_DIR_READ: TWIHS_MM_TRANSFER_DIR_WRITE;
}

bool TWIHS0_MM_IsBusy( void )
{
    // Check for ongoing transfer
    if( twihs0Obj.state == TWIHS_MM_STATE_IDLE )
    {
        return false;
    }
    else
    {
        return true;
    }
}

bool TWIHS0_MM_Write(uint16_t address, uint8_t *pdata, size_t length )
{
    // Check for ongoing transfer
    if( twihs0Obj.state != TWIHS_MM_STATE_IDLE )
    {
        return false;
    }
    if ((TWIHS0_REGS->TWIHS_SR & (TWIHS_SR_SDA_Msk | TWIHS_SR_SCL_Msk)) != (TWIHS_SR_SDA_Msk | TWIHS_SR_SCL_Msk))
    {
        twihs0Obj.error = TWIHS_MM_BUS_ERROR;
        return false;
    }

    twihs0Obj.address = address;
    twihs0Obj.readBuffer = NULL;
    twihs0Obj.readSize = 0;
    twihs0Obj.writeBuffer = pdata;
    twihs0Obj.writeSize = length;
    twihs0Obj.error = TWIHS_MM_ERROR_NONE;

    return TWIHS0_MM_InitiateTransfer(address, false);
}

void TWIHS0_MM_TransferAbort( void )
{
    twihs0Obj.error = TWIHS_MM_ERROR_NONE;

    // Reset the PLib objects and Interrupts
    twihs0Obj.state = TWIHS_MM_STATE_IDLE;
    TWIHS0_REGS->TWIHS_IDR = TWIHS_IDR_TXCOMP_Msk | TWIHS_IDR_TXRDY_Msk | TWIHS_IDR_RXRDY_Msk;

    // Disable and Enable I2C Master
    TWIHS0_REGS->TWIHS_CR = TWIHS_CR_MSDIS_Msk;
    TWIHS0_REGS->TWIHS_CR = TWIHS_CR_MSEN_Msk;
}

bool TWIHS0_MM_Read( uint16_t address, uint8_t *pdata, size_t length )
{
    // Check for ongoing transfer
    if( twihs0Obj.state != TWIHS_MM_STATE_IDLE )
    {
        return false;
    }
    if ((TWIHS0_REGS->TWIHS_SR & (TWIHS_SR_SDA_Msk | TWIHS_SR_SCL_Msk)) != (TWIHS_SR_SDA_Msk | TWIHS_SR_SCL_Msk))
    {
        twihs0Obj.error = TWIHS_MM_BUS_ERROR;
        return false;
    }

    twihs0Obj.address = address;
    twihs0Obj.readBuffer = pdata;
    twihs0Obj.readSize = length;
    twihs0Obj.writeBuffer = NULL;
    twihs0Obj.writeSize = 0;
    twihs0Obj.error = TWIHS_MM_ERROR_NONE;

    return TWIHS0_MM_InitiateTransfer(address, true);
}

uint8_t TWIHS0_MM_ReadByte(void)
{
    return (uint8_t)(TWIHS0_REGS->TWIHS_RHR & TWIHS_RHR_RXDATA_Msk);
}

bool TWIHS0_MM_WriteRead( uint16_t address, uint8_t *wdata, size_t wlength, uint8_t *rdata, size_t rlength )
{

    // Check for ongoing transfer
    if( twihs0Obj.state != TWIHS_MM_STATE_IDLE )
    {
        return false;
    }
    if ((TWIHS0_REGS->TWIHS_SR & (TWIHS_SR_SDA_Msk | TWIHS_SR_SCL_Msk)) != (TWIHS_SR_SDA_Msk | TWIHS_SR_SCL_Msk))
    {
        twihs0Obj.error = TWIHS_MM_BUS_ERROR;
        return false;
    }

    twihs0Obj.address = address;
    twihs0Obj.readBuffer = rdata;
    twihs0Obj.readSize = rlength;
    twihs0Obj.writeBuffer = wdata;
    twihs0Obj.writeSize = wlength;
    twihs0Obj.error = TWIHS_MM_ERROR_NONE;

    return TWIHS0_MM_InitiateTransfer(address, false);
}

void TWIHS0_MM_NACKDataPhase(bool isNACKEnable)
{
    if (isNACKEnable == true)
    {
        TWIHS0_REGS->TWIHS_SMR = (TWIHS0_REGS->TWIHS_SMR & ~TWIHS_SMR_NACKEN_Msk) | TWIHS_SMR_NACKEN_Msk;
    }
    else
    {
        TWIHS0_REGS->TWIHS_SMR = (TWIHS0_REGS->TWIHS_SMR & ~TWIHS_SMR_NACKEN_Msk);
    }
}

TWIHS_MM_ERROR TWIHS0_MM_ErrorGet( void )
{
    TWIHS_MM_ERROR error = TWIHS_MM_ERROR_NONE;

    error = twihs0Obj.error;

    twihs0Obj.error = TWIHS_MM_ERROR_NONE;

    return error;
}

bool TWIHS0_MM_TransferSetup( TWIHS_MM_TRANSFER_SETUP* setup, uint32_t srcClkFreq )
{
    uint32_t i2cClkSpeed;
    uint32_t cldiv;
    uint8_t ckdiv = 0;

    if (setup == NULL)
    {
        return false;
    }

    i2cClkSpeed = setup->clkSpeed;

    /* Maximum I2C clock speed in Master mode cannot be greater than 400 KHz */
    if (i2cClkSpeed > 4000000U)
    {
        return false;
    }

    if(srcClkFreq == 0U)
    {
        srcClkFreq = 120000000;
    }

    /* Formula for calculating baud value involves two unknowns. Fix one unknown and calculate the other.
       Fix the CKDIV value and see if CLDIV (or CHDIV) fits into the 8-bit register. */

    /* Calculate CLDIV with CKDIV set to 0 */
    cldiv = (srcClkFreq /(2U * i2cClkSpeed)) - 3U;

    /* CLDIV must fit within 8-bits and CKDIV must fit within 3-bits */
    while ((cldiv > 255U) && (ckdiv < 7U))
    {
        ckdiv++;
        cldiv /= 2U;
    }

    if (cldiv > 255U)
    {
        /* Could not generate CLDIV and CKDIV register values for the requested baud rate */
        return false;
    }

    /* set clock waveform generator register */
    TWIHS0_REGS->TWIHS_CWGR = (TWIHS_CWGR_HOLD_Msk & TWIHS0_REGS->TWIHS_CWGR) | TWIHS_CWGR_CLDIV(cldiv) | TWIHS_CWGR_CHDIV(cldiv) | TWIHS_CWGR_CKDIV(ckdiv);

    return true;
}

void __attribute__((used)) TWIHS0_MM_InterruptHandler( void )
{
    uint32_t status;
    uintptr_t context = twihs0Obj.context;

    // Read the peripheral status
    status = TWIHS0_REGS->TWIHS_SR;

    if (twihs0Obj.in_slave_state) {
        if ((status & TWIHS0_REGS->TWIHS_IMR) != 0U)
        {
            if((status & TWIHS_SR_SVACC_Msk) != 0U)
            {
                if (twihs0Obj.isAddrMatchEventNotified == false)
                {
                    TWIHS0_REGS->TWIHS_IDR = TWIHS_IDR_SVACC_Msk;

                    if (TWIHS0_MM_TransferDirGet() == TWIHS_MM_TRANSFER_DIR_READ)
                    {
                        TWIHS0_REGS->TWIHS_IER = TWIHS_IER_TXRDY_Msk | TWIHS_IER_TXCOMP_Msk;

                        /* Set flag so that we do not check for NAK from master before transmitting the first byte */
                        twihs0Obj.isFirstTxPending = true;
                    }
                    else
                    {
                        TWIHS0_REGS->TWIHS_IER = TWIHS_IER_RXRDY_Msk | TWIHS_IER_TXCOMP_Msk;
                    }

                    twihs0Obj.isBusy = true;

                    if (twihs0Obj.callback != NULL)
                    {
                        (void) twihs0Obj.callback(TWIHS_MM_TRANSFER_EVENT_ADDR_MATCH, context);
                    }

                    twihs0Obj.isAddrMatchEventNotified = true;
                }

                /* I2C Master reads from slave */
                if (TWIHS0_MM_TransferDirGet() == TWIHS_MM_TRANSFER_DIR_READ)
                {
                    if ((status & TWIHS_SR_TXRDY_Msk) != 0U)
                    {
                        if ((twihs0Obj.isFirstTxPending == true) || ((status & TWIHS_SR_NACK_Msk) == 0U))
                        {
                            if (twihs0Obj.callback != NULL)
                            {
                                (void) twihs0Obj.callback(TWIHS_MM_TRANSFER_EVENT_TX_READY, context);
                            }
                            twihs0Obj.isFirstTxPending = false;
                        }
                        else
                        {
                            /* NAK received. Turn off TXRDY interrupt. */
                            TWIHS0_REGS->TWIHS_IDR = TWIHS_IDR_TXRDY_Msk;
                        }
                    }
                }
                else
                {
                    /* I2C Master writes to slave */
                    if ((status & TWIHS_SR_RXRDY_Msk) != 0U)
                    {
                        if (twihs0Obj.callback != NULL)
                        {
                            (void) twihs0Obj.callback(TWIHS_MM_TRANSFER_EVENT_RX_READY, context);
                        }
                    }
                }
            }
            else if ((status & TWIHS_SR_EOSACC_Msk) != 0U)
            {
                /* Either Repeated Start or Stop condition received */

                twihs0Obj.isAddrMatchEventNotified = false;

                TWIHS0_REGS->TWIHS_IDR = TWIHS_IDR_TXRDY_Msk | TWIHS_IDR_RXRDY_Msk;
                TWIHS0_REGS->TWIHS_IER = TWIHS_IER_SVACC_Msk;

                if ((status & TWIHS_SR_TXCOMP_Msk) != 0U)
                {
                    /* Stop condition received OR start condition with other slave address detected */

                    twihs0Obj.isBusy = true;

                    if (twihs0Obj.callback != NULL)
                    {
                        (void) twihs0Obj.callback(TWIHS_MM_TRANSFER_EVENT_TRANSMISSION_COMPLETE, context);
                    }

                    TWIHS0_REGS->TWIHS_IDR = TWIHS_IDR_TXCOMP_Msk;
                }
            }
            else if((status & TWIHS_SR_RXRDY_Msk) != 0U) {
                uint8_t pick_up = (uint8_t) (TWIHS0_REGS->TWIHS_RHR & TWIHS_RHR_RXDATA_Msk);
                (void)pick_up;
            }else if((status & TWIHS_SR_TXCOMP_Msk) != 0U) {
                TWIHS0_REGS->TWIHS_IDR = TWIHS_IDR_TXCOMP_Msk; // disable TX COMP interrupt, we dont need it here
            }else
            {
                /* Do Nothing*/
                uint32_t last_uncaught = status & TWIHS0_REGS->TWIHS_IMR;
                (void)last_uncaught;
            }
        }
    }else {
        /* checks if Slave has Nacked */
        if ((status & TWIHS_SR_NACK_Msk) != 0U) {
            twihs0Obj.state = TWIHS_MM_STATE_ERROR;
            twihs0Obj.error = TWIHS_MM_ERROR_NACK;
        }

        if ((status & TWIHS_SR_TXCOMP_Msk) != 0U) {
            /* Disable and Enable I2C Master */
            TWIHS0_REGS->TWIHS_CR = TWIHS_CR_MSDIS_Msk;
            TWIHS0_REGS->TWIHS_CR = TWIHS_CR_MSEN_Msk;

            /* Disable Interrupt */
            TWIHS0_REGS->TWIHS_IDR = TWIHS_IDR_TXCOMP_Msk | TWIHS_IDR_TXRDY_Msk | TWIHS_IDR_RXRDY_Msk;
        }

        /* checks if the arbitration is lost in multi-master scenario */
        if ((status & TWIHS_SR_ARBLST_Msk) != 0U) {
            /* Re-initiate the transfer if arbitration is lost in
             * between of the transfer
             */
            twihs0Obj.state = TWIHS_MM_STATE_ADDR_SEND;
        }

        if (twihs0Obj.error == TWIHS_MM_ERROR_NONE) {
            switch (twihs0Obj.state) {
                case TWIHS_MM_STATE_ADDR_SEND: {
                    if (twihs0Obj.writeSize != 0U) {
                        // Initiate Write transfer
                        (void) TWIHS0_MM_InitiateTransfer(twihs0Obj.address, false);
                    } else {
                        // Initiate Read transfer
                        (void) TWIHS0_MM_InitiateTransfer(twihs0Obj.address, true);
                    }
                }
                    break;

                case TWIHS_MM_STATE_TRANSFER_WRITE: {
                    /* checks if master is ready to transmit */
                    if ((status & TWIHS_SR_TXRDY_Msk) != 0U) {
                        size_t writeCount = twihs0Obj.writeCount;
                        bool lastByteWrPending = (writeCount == (twihs0Obj.writeSize - 1U));

                        // Write Last Byte and then initiate read transfer
                        if ((twihs0Obj.readSize != 0U) && (lastByteWrPending)) {
                            // START bit must be set before the last byte is shifted out to generate repeat start. Hence disabled interrupt
                            __disable_irq();
                            TWIHS0_REGS->TWIHS_IDR = TWIHS_IDR_TXRDY_Msk;
                            TWIHS0_REGS->TWIHS_THR = TWIHS_THR_TXDATA(twihs0Obj.writeBuffer[writeCount]);
                            writeCount++;
                            TWIHS0_MM_InitiateRead();
                        }
                            // Write Last byte and then issue STOP condition
                        else if (writeCount == (twihs0Obj.writeSize - 1U)) {
                            // Load last byte in transmit register, issue stop condition
                            // Generate TXCOMP interrupt after STOP condition has been sent
                            TWIHS0_REGS->TWIHS_THR = TWIHS_THR_TXDATA(twihs0Obj.writeBuffer[writeCount]);
                            writeCount++;
                            TWIHS0_REGS->TWIHS_CR = TWIHS_CR_STOP_Msk;
                            TWIHS0_REGS->TWIHS_IDR = TWIHS_IDR_TXRDY_Msk;

                            /* Check TXCOMP to confirm if STOP condition has been sent, otherwise wait for TXCOMP interrupt */
                            status = TWIHS0_REGS->TWIHS_SR;

                            if ((status & TWIHS_SR_TXCOMP_Msk) != 0U) {
                                twihs0Obj.state = TWIHS_MM_STATE_TRANSFER_DONE;
                            } else {
                                twihs0Obj.state = TWIHS_MM_STATE_WAIT_FOR_TXCOMP;
                            }
                        }
                            // Write next byte
                        else {
                            TWIHS0_REGS->TWIHS_THR = TWIHS_THR_TXDATA(twihs0Obj.writeBuffer[writeCount]);
                            writeCount++;
                        }

                        twihs0Obj.writeCount = writeCount;

                        // Dummy read to ensure that TXRDY bit is cleared
                        status = TWIHS0_REGS->TWIHS_SR;
                        (void) status;
                    }

                    break;
                }

                case TWIHS_MM_STATE_TRANSFER_READ: {
                    /* checks if master has received the data */
                    if ((status & TWIHS_SR_RXRDY_Msk) != 0U) {
                        size_t readCount = twihs0Obj.readCount;

                        // Set the STOP (or START) bit before reading the TWIHS_RHR on the next-to-last access
                        if (readCount == (twihs0Obj.readSize - 2U)) {
                            TWIHS0_REGS->TWIHS_CR = TWIHS_CR_STOP_Msk;
                        }

                        /* read the received data */
                        twihs0Obj.readBuffer[readCount] = (uint8_t) (TWIHS0_REGS->TWIHS_RHR & TWIHS_RHR_RXDATA_Msk);
                        readCount++;

                        /* checks if transmission has reached at the end */
                        if (readCount == twihs0Obj.readSize) {
                            /* Disable the RXRDY interrupt*/
                            TWIHS0_REGS->TWIHS_IDR = TWIHS_IDR_RXRDY_Msk;

                            /* Check TXCOMP to confirm if STOP condition has been sent, otherwise wait for TXCOMP interrupt */
                            status = TWIHS0_REGS->TWIHS_SR;
                            if ((status & TWIHS_SR_TXCOMP_Msk) != 0U) {
                                twihs0Obj.state = TWIHS_MM_STATE_TRANSFER_DONE;
                            } else {
                                twihs0Obj.state = TWIHS_MM_STATE_WAIT_FOR_TXCOMP;
                            }
                        }

                        twihs0Obj.readCount = readCount;
                    }
                    break;
                }

                case TWIHS_MM_STATE_WAIT_FOR_TXCOMP: {
                    if ((status & TWIHS_SR_TXCOMP_Msk) != 0U) {
                        twihs0Obj.state = TWIHS_MM_STATE_TRANSFER_DONE;
                    }
                    break;
                }

                default: {
                    /* Do Nothing */
                    break;
                }
            }
        }
        if (twihs0Obj.state == TWIHS_MM_STATE_ERROR) {
            // NACK is received,
            twihs0Obj.state = TWIHS_MM_STATE_IDLE;
            TWIHS0_REGS->TWIHS_IDR = TWIHS_IDR_TXCOMP_Msk | TWIHS_IDR_TXRDY_Msk | TWIHS_IDR_RXRDY_Msk;

            // Disable and Enable I2C Master
            TWIHS0_REGS->TWIHS_CR = TWIHS_CR_MSDIS_Msk;
            TWIHS0_REGS->TWIHS_CR = TWIHS_CR_MSEN_Msk;

            if (twihs0Obj.callback != NULL) {
                twihs0Obj.callback(TWIHS_MM_TRANSFER_EVENT_NONE, context);
            }
        }
        // check for completion of transfer
        if (twihs0Obj.state == TWIHS_MM_STATE_TRANSFER_DONE) {
            twihs0Obj.error = TWIHS_MM_ERROR_NONE;

            // Reset the PLib objects and Interrupts
            twihs0Obj.state = TWIHS_MM_STATE_IDLE;
            TWIHS0_REGS->TWIHS_IDR = TWIHS_IDR_TXCOMP_Msk | TWIHS_IDR_TXRDY_Msk | TWIHS_IDR_RXRDY_Msk;

            // Disable and Enable I2C Master
            TWIHS0_REGS->TWIHS_CR = TWIHS_CR_MSDIS_Msk;
            TWIHS0_REGS->TWIHS_CR = TWIHS_CR_MSEN_Msk;

            if (twihs0Obj.callback != NULL) {
                twihs0Obj.callback(TWIHS_MM_TRANSFER_EVENT_NONE, context);
            }
        }
    }
    return;
}