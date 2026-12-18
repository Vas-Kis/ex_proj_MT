/*******************************************************************************
* File Name: Clock_Timer.h
* Version 2.20
*
*  Description:
*   Provides the function and constant definitions for the clock component.
*
*  Note:
*
********************************************************************************
* Copyright 2008-2012, Cypress Semiconductor Corporation.  All rights reserved.
* You may use this file only in accordance with the license, terms, conditions, 
* disclaimers, and limitations in the end user license agreement accompanying 
* the software package with which this file was provided.
*******************************************************************************/

#if !defined(CY_CLOCK_Clock_Timer_H)
#define CY_CLOCK_Clock_Timer_H

#include <cytypes.h>
#include <cyfitter.h>


/***************************************
*        Function Prototypes
***************************************/
#if defined CYREG_PERI_DIV_CMD

void Clock_Timer_StartEx(uint32 alignClkDiv);
#define Clock_Timer_Start() \
    Clock_Timer_StartEx(Clock_Timer__PA_DIV_ID)

#else

void Clock_Timer_Start(void);

#endif/* CYREG_PERI_DIV_CMD */

void Clock_Timer_Stop(void);

void Clock_Timer_SetFractionalDividerRegister(uint16 clkDivider, uint8 clkFractional);

uint16 Clock_Timer_GetDividerRegister(void);
uint8  Clock_Timer_GetFractionalDividerRegister(void);

#define Clock_Timer_Enable()                         Clock_Timer_Start()
#define Clock_Timer_Disable()                        Clock_Timer_Stop()
#define Clock_Timer_SetDividerRegister(clkDivider, reset)  \
    Clock_Timer_SetFractionalDividerRegister((clkDivider), 0u)
#define Clock_Timer_SetDivider(clkDivider)           Clock_Timer_SetDividerRegister((clkDivider), 1u)
#define Clock_Timer_SetDividerValue(clkDivider)      Clock_Timer_SetDividerRegister((clkDivider) - 1u, 1u)


/***************************************
*             Registers
***************************************/
#if defined CYREG_PERI_DIV_CMD

#define Clock_Timer_DIV_ID     Clock_Timer__DIV_ID

#define Clock_Timer_CMD_REG    (*(reg32 *)CYREG_PERI_DIV_CMD)
#define Clock_Timer_CTRL_REG   (*(reg32 *)Clock_Timer__CTRL_REGISTER)
#define Clock_Timer_DIV_REG    (*(reg32 *)Clock_Timer__DIV_REGISTER)

#define Clock_Timer_CMD_DIV_SHIFT          (0u)
#define Clock_Timer_CMD_PA_DIV_SHIFT       (8u)
#define Clock_Timer_CMD_DISABLE_SHIFT      (30u)
#define Clock_Timer_CMD_ENABLE_SHIFT       (31u)

#define Clock_Timer_CMD_DISABLE_MASK       ((uint32)((uint32)1u << Clock_Timer_CMD_DISABLE_SHIFT))
#define Clock_Timer_CMD_ENABLE_MASK        ((uint32)((uint32)1u << Clock_Timer_CMD_ENABLE_SHIFT))

#define Clock_Timer_DIV_FRAC_MASK  (0x000000F8u)
#define Clock_Timer_DIV_FRAC_SHIFT (3u)
#define Clock_Timer_DIV_INT_MASK   (0xFFFFFF00u)
#define Clock_Timer_DIV_INT_SHIFT  (8u)

#else 

#define Clock_Timer_DIV_REG        (*(reg32 *)Clock_Timer__REGISTER)
#define Clock_Timer_ENABLE_REG     Clock_Timer_DIV_REG
#define Clock_Timer_DIV_FRAC_MASK  Clock_Timer__FRAC_MASK
#define Clock_Timer_DIV_FRAC_SHIFT (16u)
#define Clock_Timer_DIV_INT_MASK   Clock_Timer__DIVIDER_MASK
#define Clock_Timer_DIV_INT_SHIFT  (0u)

#endif/* CYREG_PERI_DIV_CMD */

#endif /* !defined(CY_CLOCK_Clock_Timer_H) */

/* [] END OF FILE */
