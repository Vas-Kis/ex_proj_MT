/*******************************************************************************
* File Name: Pin_DIO.h  
* Version 2.20
*
* Description:
*  This file contains Pin function prototypes and register defines
*
********************************************************************************
* Copyright 2008-2015, Cypress Semiconductor Corporation.  All rights reserved.
* You may use this file only in accordance with the license, terms, conditions, 
* disclaimers, and limitations in the end user license agreement accompanying 
* the software package with which this file was provided.
*******************************************************************************/

#if !defined(CY_PINS_Pin_DIO_H) /* Pins Pin_DIO_H */
#define CY_PINS_Pin_DIO_H

#include "cytypes.h"
#include "cyfitter.h"
#include "Pin_DIO_aliases.h"


/***************************************
*     Data Struct Definitions
***************************************/

/**
* \addtogroup group_structures
* @{
*/
    
/* Structure for sleep mode support */
typedef struct
{
    uint32 pcState; /**< State of the port control register */
    uint32 sioState; /**< State of the SIO configuration */
    uint32 usbState; /**< State of the USBIO regulator */
} Pin_DIO_BACKUP_STRUCT;

/** @} structures */


/***************************************
*        Function Prototypes             
***************************************/
/**
* \addtogroup group_general
* @{
*/
uint8   Pin_DIO_Read(void);
void    Pin_DIO_Write(uint8 value);
uint8   Pin_DIO_ReadDataReg(void);
#if defined(Pin_DIO__PC) || (CY_PSOC4_4200L) 
    void    Pin_DIO_SetDriveMode(uint8 mode);
#endif
void    Pin_DIO_SetInterruptMode(uint16 position, uint16 mode);
uint8   Pin_DIO_ClearInterrupt(void);
/** @} general */

/**
* \addtogroup group_power
* @{
*/
void Pin_DIO_Sleep(void); 
void Pin_DIO_Wakeup(void);
/** @} power */


/***************************************
*           API Constants        
***************************************/
#if defined(Pin_DIO__PC) || (CY_PSOC4_4200L) 
    /* Drive Modes */
    #define Pin_DIO_DRIVE_MODE_BITS        (3)
    #define Pin_DIO_DRIVE_MODE_IND_MASK    (0xFFFFFFFFu >> (32 - Pin_DIO_DRIVE_MODE_BITS))

    /**
    * \addtogroup group_constants
    * @{
    */
        /** \addtogroup driveMode Drive mode constants
         * \brief Constants to be passed as "mode" parameter in the Pin_DIO_SetDriveMode() function.
         *  @{
         */
        #define Pin_DIO_DM_ALG_HIZ         (0x00u) /**< \brief High Impedance Analog   */
        #define Pin_DIO_DM_DIG_HIZ         (0x01u) /**< \brief High Impedance Digital  */
        #define Pin_DIO_DM_RES_UP          (0x02u) /**< \brief Resistive Pull Up       */
        #define Pin_DIO_DM_RES_DWN         (0x03u) /**< \brief Resistive Pull Down     */
        #define Pin_DIO_DM_OD_LO           (0x04u) /**< \brief Open Drain, Drives Low  */
        #define Pin_DIO_DM_OD_HI           (0x05u) /**< \brief Open Drain, Drives High */
        #define Pin_DIO_DM_STRONG          (0x06u) /**< \brief Strong Drive            */
        #define Pin_DIO_DM_RES_UPDWN       (0x07u) /**< \brief Resistive Pull Up/Down  */
        /** @} driveMode */
    /** @} group_constants */
#endif

/* Digital Port Constants */
#define Pin_DIO_MASK               Pin_DIO__MASK
#define Pin_DIO_SHIFT              Pin_DIO__SHIFT
#define Pin_DIO_WIDTH              1u

/**
* \addtogroup group_constants
* @{
*/
    /** \addtogroup intrMode Interrupt constants
     * \brief Constants to be passed as "mode" parameter in Pin_DIO_SetInterruptMode() function.
     *  @{
     */
        #define Pin_DIO_INTR_NONE      ((uint16)(0x0000u)) /**< \brief Disabled             */
        #define Pin_DIO_INTR_RISING    ((uint16)(0x5555u)) /**< \brief Rising edge trigger  */
        #define Pin_DIO_INTR_FALLING   ((uint16)(0xaaaau)) /**< \brief Falling edge trigger */
        #define Pin_DIO_INTR_BOTH      ((uint16)(0xffffu)) /**< \brief Both edge trigger    */
    /** @} intrMode */
/** @} group_constants */

/* SIO LPM definition */
#if defined(Pin_DIO__SIO)
    #define Pin_DIO_SIO_LPM_MASK       (0x03u)
#endif

/* USBIO definitions */
#if !defined(Pin_DIO__PC) && (CY_PSOC4_4200L)
    #define Pin_DIO_USBIO_ENABLE               ((uint32)0x80000000u)
    #define Pin_DIO_USBIO_DISABLE              ((uint32)(~Pin_DIO_USBIO_ENABLE))
    #define Pin_DIO_USBIO_SUSPEND_SHIFT        CYFLD_USBDEVv2_USB_SUSPEND__OFFSET
    #define Pin_DIO_USBIO_SUSPEND_DEL_SHIFT    CYFLD_USBDEVv2_USB_SUSPEND_DEL__OFFSET
    #define Pin_DIO_USBIO_ENTER_SLEEP          ((uint32)((1u << Pin_DIO_USBIO_SUSPEND_SHIFT) \
                                                        | (1u << Pin_DIO_USBIO_SUSPEND_DEL_SHIFT)))
    #define Pin_DIO_USBIO_EXIT_SLEEP_PH1       ((uint32)~((uint32)(1u << Pin_DIO_USBIO_SUSPEND_SHIFT)))
    #define Pin_DIO_USBIO_EXIT_SLEEP_PH2       ((uint32)~((uint32)(1u << Pin_DIO_USBIO_SUSPEND_DEL_SHIFT)))
    #define Pin_DIO_USBIO_CR1_OFF              ((uint32)0xfffffffeu)
#endif


/***************************************
*             Registers        
***************************************/
/* Main Port Registers */
#if defined(Pin_DIO__PC)
    /* Port Configuration */
    #define Pin_DIO_PC                 (* (reg32 *) Pin_DIO__PC)
#endif
/* Pin State */
#define Pin_DIO_PS                     (* (reg32 *) Pin_DIO__PS)
/* Data Register */
#define Pin_DIO_DR                     (* (reg32 *) Pin_DIO__DR)
/* Input Buffer Disable Override */
#define Pin_DIO_INP_DIS                (* (reg32 *) Pin_DIO__PC2)

/* Interrupt configuration Registers */
#define Pin_DIO_INTCFG                 (* (reg32 *) Pin_DIO__INTCFG)
#define Pin_DIO_INTSTAT                (* (reg32 *) Pin_DIO__INTSTAT)

/* "Interrupt cause" register for Combined Port Interrupt (AllPortInt) in GSRef component */
#if defined (CYREG_GPIO_INTR_CAUSE)
    #define Pin_DIO_INTR_CAUSE         (* (reg32 *) CYREG_GPIO_INTR_CAUSE)
#endif

/* SIO register */
#if defined(Pin_DIO__SIO)
    #define Pin_DIO_SIO_REG            (* (reg32 *) Pin_DIO__SIO)
#endif /* (Pin_DIO__SIO_CFG) */

/* USBIO registers */
#if !defined(Pin_DIO__PC) && (CY_PSOC4_4200L)
    #define Pin_DIO_USB_POWER_REG       (* (reg32 *) CYREG_USBDEVv2_USB_POWER_CTRL)
    #define Pin_DIO_CR1_REG             (* (reg32 *) CYREG_USBDEVv2_CR1)
    #define Pin_DIO_USBIO_CTRL_REG      (* (reg32 *) CYREG_USBDEVv2_USB_USBIO_CTRL)
#endif    
    
    
/***************************************
* The following code is DEPRECATED and 
* must not be used in new designs.
***************************************/
/**
* \addtogroup group_deprecated
* @{
*/
#define Pin_DIO_DRIVE_MODE_SHIFT       (0x00u)
#define Pin_DIO_DRIVE_MODE_MASK        (0x07u << Pin_DIO_DRIVE_MODE_SHIFT)
/** @} deprecated */

#endif /* End Pins Pin_DIO_H */


/* [] END OF FILE */
