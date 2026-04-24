/******************************************************************************
 * File Name:   main.c
 *
 * Description: Example of how to use the PACSS OCD (Over Current Detection)
 *              self-test mode. This demonstrates how to configure the OCD,
 *              select a self-test mode via UART, and monitor the OCD
 *              comparator outputs, glitch filter, and interrupt behavior.
 *
 * Related Document: See README.md
 *
 ******************************************************************************
 * (c) 2026, Infineon Technologies AG, or an affiliate of Infineon
 * Technologies AG. All rights reserved.
 * This software, associated documentation and materials ("Software") is
 * owned by Infineon Technologies AG or one of its affiliates ("Infineon")
 * and is protected by and subject to worldwide patent protection, worldwide
 * copyright laws, and international treaty provisions. Therefore, you may use
 * this Software only as provided in the license agreement accompanying the
 * software package from which you obtained this Software. If no license
 * agreement applies, then any use, reproduction, modification, translation, or
 * compilation of this Software is prohibited without the express written
 * permission of Infineon.
 *
 * Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
 * IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
 * THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
 * SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
 * Infineon reserves the right to make changes to the Software without notice.
 * You are responsible for properly designing, programming, and testing the
 * functionality and safety of your intended application of the Software, as
 * well as complying with any legal requirements related to its use. Infineon
 * does not guarantee that the Software will be free from intrusion, data theft
 * or loss, or other breaches ("Security Breaches"), and Infineon shall have
 * no liability arising out of any Security Breaches. Unless otherwise
 * explicitly approved by Infineon, the Software may not be used in any
 * application where a failure of the Product or any consequences of the use
 * thereof can reasonably be expected to result in personal injury.
 *****************************************************************************/

/******************************************************************************
 * Include header files
 *****************************************************************************/
#include "cy_pdl.h"
#include "cybsp.h"
#include "cy_retarget_io.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/******************************************************************************
 * Macros
 *****************************************************************************/
/* 25 degrees Celsius as room temperature represented in 12.20 fixed point */
#define ROOM_TEMPERATURE (0x01900000)

/* VREFH is HPBGR = 1.2 [V]
 * Please measure VREFH by ADC if more precise value is needed
 */
#define VREFH_VOLTAGE (1.2F)

/* Shunt resistance on the evaluation kit is 4.02 [Ohm] */
#define SHUNT_RESISTANCE (4.02F)

/* OCD0 instance */
#define OCD0 (0u)

/* ANSI escape code to clear screen and move cursor to home position */
const char clear_screen_sequence[] = "\x1b[2J\x1b[H";

/* Bit shift to position test mode in upper byte for switch case combination */
#define TEST_MODE_BIT_SHIFT (8u)

/* Delay time for printf output */
#define WAIT_1000_MS (1000u)
#define WAIT_2000_MS (2000u)

/******************************************************************************
 * Global Variables
 *****************************************************************************/
/* ADC data valid flag */
static volatile bool g_currentDataValid = false;

/* OCD interrupt flags  */
static volatile bool g_ocd0Trigger = false;
static volatile bool g_ocd0Unfiltered = false;
static volatile bool g_ocd0Fault = false;

/* Glitch filter count at the time of unfiltered interrupt */
static volatile int16_t g_glitchFilterCountUnfilteredIntr;

/* OCD self-test mode status */
static volatile cy_en_dsadc_ocd_test_mode_t g_ocd0TestMode = CY_DSADC_OCD_TST_DISABLED;

/* DCHAN interrupt configuration structure */
cy_stc_sysint_t dchan0IntrConfig =
{
    .intrSrc = (IRQn_Type)pacss_interrupts_dch_0_IRQn,
    .intrPriority = 2U,
};

/* WDT interrupt configuration structure */
cy_stc_sysint_t wdtIntrConfig =
{
    .intrSrc = (IRQn_Type)srss_wdt_irq_IRQn,
    .intrPriority = 1U,
};

/* OCD interrupt configuration structure */
cy_stc_sysint_t ocdIntrConfig =
{
    .intrSrc = (IRQn_Type)pacss_interrupt_mmio_IRQn,
    .intrPriority = 0U,
};

/******************************************************************************
 * Function Prototypes
 *****************************************************************************/
static void Init_UART_For_Debug();
static void Dchan0_ISR(void);
static void Enable_DSADC_Data_Valid_Intr(void);
static void OCD0_ISR(void);
static void Enable_OCD0_Intr(void);
static void Validate_OCD0(void);
static void Diagnose_OCD_Init(uint8_t ocdNumber, const cy_stc_dsadc_ocd_config_t config);
static void Calibrate_Gain_Level_All(uint32_t onDieTemp);
static void Settle_FIR_filter(void);
static void Get_Current_Result(float *acquiredVoltage, float *current);
static void Check_OCD0_Status(void);
static void Select_OCD0_Test_Mode(void);
static void Print_OCD0_Test_Mode(void);
static void Print_OCD0_Threshold(void);
static void Print_Glitch_Filter_Count(uint32_t ocdStatus);
static void Print_OCD_Comparator_Status(uint32_t ocdStatus);
static void Print_OCD_Output_Status(uint32_t ocdStatus);
static void Print_OCD0_Intr_Status(uint32_t ocdStatus);

/******************************************************************************
 * Function Definitions
 *****************************************************************************/

/******************************************************************************
 * Function Name: main
 ******************************************************************************
 * Summary:
 *  Main function for PACSS OCD self-test mode example.
 *  Demonstrates how to configure the OCD, allow the user to select a
 *  self-test mode interactively via UART, and continuously monitor the
 *  OCD status (comparator outputs, glitch filter, interrupts).
 *
 * Parameters:
 *  none
 *
 * Return:
 *  int
 *
 *****************************************************************************/
int main(void)
{
    cy_rslt_t result;

    float millivoltsAcrossShunt = 0.0F;
    float shuntResistorCurrent = 0.0F;

    /* Enable global interrupts */
    __enable_irq();

    /* Initialize the device and board peripherals */
    result = cybsp_init();
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Init UART for retarget-io to show ADC results on terminal */
    Init_UART_For_Debug();

    printf(clear_screen_sequence);
    printf("****************** PACSS OCD Self-Test Example ******************\r\n\n");
    printf("This example demonstrates how to use the PACSS OCD in self-test mode.\r\n");

    /* Validate OCD0 configuration */
    Validate_OCD0();

    /* Enable PACSS DCHAN0 data valid interrupt for ADC result acquisition */
    Enable_DSADC_Data_Valid_Intr();

    /* Calibrate all gain levels at room temperature */
    Calibrate_Gain_Level_All(ROOM_TEMPERATURE);

    /* Start conversion for current measurement */
    Cy_DSADC_StartConversionAchan(PACSS_ACHAN0);

    /* Ignore ADC result until Finite Impulse Response (FIR) filters are settled */
    Settle_FIR_filter();

    for (;;)
    {
        if (true == g_currentDataValid)
        {
            g_currentDataValid = false;

            /* Get the shunt voltage and calculate the current across shunt */
            Get_Current_Result(&millivoltsAcrossShunt, &shuntResistorCurrent);
            printf("Input voltage: %.2f [mV]\r\n", millivoltsAcrossShunt);
            printf("Current value: %.2f [mA]\r\n", shuntResistorCurrent);
        }

        Check_OCD0_Status();

        Cy_SysLib_Delay(WAIT_1000_MS);
    }
}

/******************************************************************************
 * Function Name: Init_UART_For_Debug
 ******************************************************************************
 * Summary:
 *  Initializes the UART for retarget-io.
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 ******************************************************************************/
static void Init_UART_For_Debug()
{
    cy_stc_scb_uart_context_t uartContext;
    Cy_SCB_UART_Init(CYBSP_UART_HW, &CYBSP_UART_config, &uartContext);
    Cy_SCB_UART_Enable(CYBSP_UART_HW);
    cy_retarget_io_init(CYBSP_UART_HW);
}

/******************************************************************************
 * Function Name: Dchan0_ISR
 ******************************************************************************
 * Summary:
 *  Updates flag to indicate that new data is valid in the current channel
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 ******************************************************************************/
static void Dchan0_ISR(void)
{
    uint32_t intrStatusDchan0 = Cy_DSADC_GetInterruptStatus(PACSS_DCHAN0);
    if (CY_DSADC_DCHAN_INTR_DATA_VAL == (CY_DSADC_DCHAN_INTR_DATA_VAL & intrStatusDchan0))
    {
        g_currentDataValid = true;
    }

    Cy_DSADC_ClearInterrupt(PACSS_DCHAN0, CY_DSADC_INTR_MASK);
}

/******************************************************************************
 * Function Name: Enable_DSADC_Data_Valid_Intr
 ******************************************************************************
 * Summary:
 *  Enables the DSADC data valid interrupt
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Enable_DSADC_Data_Valid_Intr(void)
{
    Cy_SysInt_Init(&dchan0IntrConfig, Dchan0_ISR);
    NVIC_EnableIRQ(dchan0IntrConfig.intrSrc);
    Cy_DSADC_SetInterruptMask(PACSS_DCHAN0, CY_DSADC_DCHAN_INTR_DATA_VAL);
}

/******************************************************************************
 * Function Name: OCD0_ISR
 ******************************************************************************
 * Summary:
 *  Updates flags based on OCD0 interrupt status
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void OCD0_ISR(void)
{
    /* Get OCD0 interrupt status */
    uint32_t intrStatusOCD0 = Cy_DSADC_OcdGetInterruptStatus(PACSS_MMIO);

    /* Update flags based on interrupt status */
    if (CY_DSADC_OCD0_INTR_TRIGGER == (CY_DSADC_OCD0_INTR_TRIGGER & intrStatusOCD0))
    {
        g_ocd0Trigger = true;
    }

    if (CY_DSADC_OCD0_INTR_UNFILTERED == (CY_DSADC_OCD0_INTR_UNFILTERED & intrStatusOCD0))
    {
        g_glitchFilterCountUnfilteredIntr = ((Cy_DSADC_OcdGetStatus(PACSS_MMIO, OCD0) &
                                              CY_DSADC_OCD_STATUS_GLITCH_FILTER_COUNT) >> PACSS_MMIO_OCD_STRUCT_OCD_STATUS_GLITCH_FILTER_COUNT_Pos);
        g_ocd0Unfiltered = true;
    }

    if (CY_DSADC_OCD0_INTR_FAULT == (CY_DSADC_OCD0_INTR_FAULT & intrStatusOCD0))
    {
        g_ocd0Fault = true;
    }

    /* Clear the interrupt */
    Cy_DSADC_OcdClearInterrupt(PACSS_MMIO, intrStatusOCD0);
}

/******************************************************************************
 * Function Name: Enable_OCD0_Intr
 ******************************************************************************
 * Summary:
 *  Enables the DSADC OCD0 interrupt
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Enable_OCD0_Intr(void)
{
    /* Initialize and enable OCD0 interrupt */
    Cy_SysInt_Init(&ocdIntrConfig, OCD0_ISR);

    /* Enable OCD0 interrupt in NVIC */
    NVIC_EnableIRQ(ocdIntrConfig.intrSrc);

    /* Enable OCD fault/unfiltered/trigger interrupts in PACSS MMIO */
    Cy_DSADC_OcdSetInterruptMask(PACSS_MMIO, CY_DSADC_OCD_INTR_MASK);
}

/******************************************************************************
 * Function Name: Validate_OCD0
 ******************************************************************************
 * Summary:
 *  Validates the OCD0 configuration by initializing, reading back, and
 *  enabling the OCD0.
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Validate_OCD0(void)
{
    /* Initialize OCD0 with the configuration */
    Cy_DSADC_OcdInit(PACSS_MMIO, OCD0, &OCD0_config);

    /* Check if the initialization is done properly */
    Diagnose_OCD_Init(OCD0, OCD0_config);

    /* Allow user to select OCD0 self-test mode and output type */
    Select_OCD0_Test_Mode();

    /* Set the output mode to default; OCD0 output doesn't depend on OCD1 event */
    Cy_DSADC_OcdSetOutputMode(PACSS_MMIO, CY_DSADC_OCD_OUTPUT_MODE_DEFAULT);

    /* Clear any existing OCD0 hold status before enabling */
    Cy_DSADC_OcdClearHoldStatus(PACSS_MMIO, OCD0);

    Cy_DSADC_OcdEnable(PACSS_MMIO, OCD0);

    Enable_OCD0_Intr();
}

/******************************************************************************
 * Function Name: Calibrate_Gain_Level_All
 ******************************************************************************
 * Summary:
 *  Calibrates the gain and the offset correction values for every gain level
 *
 * Parameters:
 *  uint32_t onDieTemp
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Calibrate_Gain_Level_All(uint32_t onDieTemp)
{
    /* Calibrate AGC gain level */
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_2X,   0, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_4X,   1, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_8X,   2, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_16X,  3, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_32X,  4, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_64X,  5, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_128X, 6, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_256X, 7, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_512X, 8, onDieTemp);
}

/******************************************************************************
 * Function Name: Settle_FIR_filter
 ******************************************************************************
 * Summary:
 *  Discards first several (number of FIR taps) measurements to settle FIR filter
 *  for DCHAN0
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Settle_FIR_filter(void)
{
    uint32_t currentFilterSettle = 0U;

    /* Check if FIR is configured for DCHAN0 */
    if (NULL != DCHAN0_channel_config.fir)
    {
        /* ADC results are incorrect and discarded until FIR filter is settled */
        while (currentFilterSettle < DCHAN0_channel_config.fir->numTaps + 1u)
        {
            if (g_currentDataValid)
            {
                g_currentDataValid = false;
                currentFilterSettle++;
            }
        }
    }
}

/******************************************************************************
 * Function Name: Get_Current_Result
 ******************************************************************************
 * Summary:
 *  Returns acquired voltage value from current channel (ACHAN0/DCHAN0)
 *  and calculates current value across shunt resistor.
 *
 * Parameters:
 *  float *acquiredVoltage
 *  float *current
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Get_Current_Result(float *acquiredVoltage, float *current)
{
    /* Get raw ADC result */
    int32_t currentChannelResult = Cy_DSADC_GetResult(PACSS_DCHAN0);

    /* Convert to millivolts */
    *acquiredVoltage = (float)Cy_DSADC_CountsTo_mVolts(currentChannelResult,
                                                       VREFH_VOLTAGE,
                                                       CY_DSADC_ANALOG_GAIN_DCHAN0,
                                                       &DCHAN0_channel_config);

    /* Derivation of current value across shunt resistor */
    *current = (float)((*acquiredVoltage) / SHUNT_RESISTANCE);
}

/******************************************************************************
 * Function Name: Check_OCD0_Status
 ******************************************************************************
 * Summary:
 *  Checks the OCD status and prints messages if any abnormality is detected.
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Check_OCD0_Status(void)
{
    /* Print OCD0 test mode selected */
    Print_OCD0_Test_Mode();

    /* Print the current OCD0 threshold configured */
    Print_OCD0_Threshold();

    /* Get OCD0 trigger/comparator/glitch filter counter status */
    uint32_t ocd0Status = Cy_DSADC_OcdGetStatus(PACSS_MMIO, OCD0);

    /* Print current glitch filter count */
    Print_Glitch_Filter_Count(ocd0Status);

    /* Print whether positive/negative comparator is exceeding OCD0 threshold */
    Print_OCD_Comparator_Status(ocd0Status);

    /* Print whether OCD0 output is asserted */
    Print_OCD_Output_Status(ocd0Status);

    /* Print which OCD0 interrupt occurred */
    Print_OCD0_Intr_Status(ocd0Status);

    /* Clear held status of OCD0 positive/negative comparator triggered */
    Cy_DSADC_OcdClearHoldStatus(PACSS_MMIO, OCD0);
}

/******************************************************************************
 * Function Name: Diagnose_OCD_Init
 ******************************************************************************
 * Summary:
 *  Diagnoses the OCD initialization by reading back the configuration and
 *  comparing it with the initial configuration.
 *
 * Parameters:
 *  uint8_t ocdNumber
 *  const cy_stc_dsadc_ocd_config_t config
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Diagnose_OCD_Init(uint8_t ocdNumber, const cy_stc_dsadc_ocd_config_t config)
{
    /* Read back the configuration of OCD */
    cy_stc_dsadc_ocd_config_t OCD_diag_config;
    Cy_DSADC_OcdGetConfig(PACSS_MMIO, ocdNumber, &OCD_diag_config);

    /* Check if the read back configuration matches the expected configuration */
    bool checkConfig = false;
    checkConfig = ((OCD_diag_config.negativeLimit            == config.negativeLimit) &&
                   (OCD_diag_config.positiveLimit            == config.positiveLimit) &&
                   (OCD_diag_config.ocdThreshold             == config.ocdThreshold) &&
                   (OCD_diag_config.clockDivision            == config.clockDivision) &&
                   (OCD_diag_config.clockEdge                == config.clockEdge) &&
                   (OCD_diag_config.glitchFilterMode         == config.glitchFilterMode) &&
                   (OCD_diag_config.ioPolarity               == config.ioPolarity) &&
                   (OCD_diag_config.enableNegativeComparator == config.enableNegativeComparator) &&
                   (OCD_diag_config.enablePositiveComparator == config.enablePositiveComparator));
    if (true != checkConfig)
    {
        printf("\r\nCD initialization failed\r\n");
        printf("Operation aborted\r\n");
        CY_ASSERT(0);
    }
    else
    {
        printf("\r\nOCD configuration successful\r\n");
    }
}

/******************************************************************************
 * Function Name: Select_OCD0_Test_Mode
 ******************************************************************************
 * Summary:
 *  Allows user to select OCD0 self-test mode and output type via UART.
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Select_OCD0_Test_Mode(void)
{
    /* Show self-test mode selection menu */
    printf("\r\n________________________________________________________________\r\n\r\n");
    printf("Please select self-test mode\r\n");
    printf("Mode 0: self-test is disabled; OCD0 operates normally \r\n");
    printf("Mode 1: self-test is enabled and triggers, interrupts, and outputs are also enabled\r\n");
    printf("Mode 2: self-test is enabled but triggers, interrupts, and outputs are disabled\r\n");
    printf("Output pin state is controlled by OCD. For mode 0 and 1, it asserts low until OCD threshold\r\n");
    printf(" - Press '0' to disable self-test modes\r\n");
    printf(" - Press '1' to set Mode 1\r\n");
    printf(" - Press '2' to set Mode 2\r\n");
    printf("\r\n *Please reset device if you try changing the mode once you have selected it\r\n");

    /* Check if there is a received character from user console */
    while (0UL == Cy_SCB_UART_GetNumInRxFifo(CYBSP_UART_HW))
    {
        /* Wait for user input */
    }

    /* Get selected test mode */
    uint32_t numTestMode = Cy_SCB_UART_Get(CYBSP_UART_HW);

    /* Show output type selection menu */
    uint32_t numOutputType;
    if (('1' == numTestMode) || ('2' == numTestMode))
    {
        printf("_ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _ _\r\n");
        printf("\r\nPlease select output type of ocd_pos_out/ocd_neg_out\r\n");
        printf(" - Press '1' to set (ocd_pos_out, ocd_neg_out) = (high, high)\r\n");
        printf(" - Press '2' to set (ocd_pos_out, ocd_neg_out) = (high, low)\r\n");
        printf(" - Press '3' to set (ocd_pos_out, ocd_neg_out) = (low, high)\r\n");
        printf(" - Press '4' to set (ocd_pos_out, ocd_neg_out) = (low, low)\r\n");
        printf("________________________________________________________________\r\n");

        /* Check if there is a received character from user console */
        while (0UL == Cy_SCB_UART_GetNumInRxFifo(CYBSP_UART_HW))
        {
            /* Wait for user input */
        }

        /* Get selected output type */
        numOutputType = Cy_SCB_UART_Get(CYBSP_UART_HW);
    }
    else
    {
        /* Set output type to disable self-test modes if it's not Mode 1 or Mode 2 */
        numOutputType = '0';
    }

    /* Determine OCD0 self-test mode based on user selection */
    switch ((numTestMode << TEST_MODE_BIT_SHIFT) | numOutputType)
    {
    case (('1' << TEST_MODE_BIT_SHIFT) | '1'):
        printf("\r\nSelected Mode 1 with (ocd_pos_out, ocd_neg_out) = (high, high)\r\n");
        g_ocd0TestMode = CY_DSADC_OCD_TST_PH_NH;
        break;

    case (('1' << TEST_MODE_BIT_SHIFT) | '2'):
        printf("\r\nSelected Mode 1 with (ocd_pos_out, ocd_neg_out) = (high, low)\r\n");
        g_ocd0TestMode = CY_DSADC_OCD_TST_PH_NL;
        break;

    case (('1' << TEST_MODE_BIT_SHIFT) | '3'):
        printf("\r\nSelected Mode 1 with (ocd_pos_out, ocd_neg_out) = (low, high)\r\n");
        g_ocd0TestMode = CY_DSADC_OCD_TST_PL_NH;
        break;

    case (('1' << TEST_MODE_BIT_SHIFT) | '4'):
        printf("\r\nSelected Mode 1 with (ocd_pos_out, ocd_neg_out) = (low, low)\r\n");
        g_ocd0TestMode = CY_DSADC_OCD_TST_PL_NL;
        break;

    case (('2' << TEST_MODE_BIT_SHIFT) | '1'):
        printf("\r\nSelected Mode 2 with (ocd_pos_out, ocd_neg_out) = (high, high)\r\n");
        g_ocd0TestMode = CY_DSADC_OCD_TST_PH_NH_NO_OUT;
        break;

    case (('2' << TEST_MODE_BIT_SHIFT) | '2'):
        printf("\r\nSelected Mode 2 with (ocd_pos_out, ocd_neg_out) = (high, low)\r\n");
        g_ocd0TestMode = CY_DSADC_OCD_TST_PH_NL_NO_OUT;
        break;

    case (('2' << TEST_MODE_BIT_SHIFT) | '3'):
        printf("\r\nSelected Mode 2 with (ocd_pos_out, ocd_neg_out) = (low, high)\r\n");
        g_ocd0TestMode = CY_DSADC_OCD_TST_PL_NH_NO_OUT;
        break;

    case (('2' << TEST_MODE_BIT_SHIFT) | '4'):
        printf("\r\nSelected Mode 2 with (ocd_pos_out, ocd_neg_out) = (low, low)\r\n");
        g_ocd0TestMode = CY_DSADC_OCD_TST_PL_NL_NO_OUT;
        break;

    case (('0' << TEST_MODE_BIT_SHIFT) | '0'):
        printf("\r\nSelected Mode 0: self-test mode is disabled\r\n");
        g_ocd0TestMode = CY_DSADC_OCD_TST_DISABLED;
        break;

    default:
        printf("Invalid selection, self-test mode is disabled!!\r\n");
        g_ocd0TestMode = CY_DSADC_OCD_TST_DISABLED;
        break;
    }

    /* Set the OCD0 self-test mode */
    Cy_DSADC_OcdSetTestMode(PACSS_MMIO, OCD0, g_ocd0TestMode);

    printf("________________________________________________________________\r\n");

    /* Wait for 2 seconds to indicate which setting is enabled */
    Cy_SysLib_Delay(WAIT_2000_MS);
}

/******************************************************************************
 * Function Name: Print_OCD0_Test_Mode
 ******************************************************************************
 * Summary:
 *  Converts macro to semantic context of the current OCD0 self-test mode.
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Print_OCD0_Test_Mode(void)
{
    printf("OCD0 Self-test Mode: ");

    /* Print the current OCD0 self-test mode */
    switch (g_ocd0TestMode)
    {
    case CY_DSADC_OCD_TST_PH_NH:
        printf("Mode 1 with (ocd_pos_out, ocd_neg_out) = (high, high)\r\n");
        break;
    case CY_DSADC_OCD_TST_PH_NL:
        printf("Mode 1 with (ocd_pos_out, ocd_neg_out) = (high, low)\r\n");
        break;
    case CY_DSADC_OCD_TST_PL_NH:
        printf("Mode 1 with (ocd_pos_out, ocd_neg_out) = (low, high)\r\n");
        break;
    case CY_DSADC_OCD_TST_PL_NL:
        printf("Mode 1 with (ocd_pos_out, ocd_neg_out) = (low, low)\r\n");
        break;
    case CY_DSADC_OCD_TST_PH_NH_NO_OUT:
        printf("Mode 2 with (ocd_pos_out, ocd_neg_out) = (high, high)\r\n");
        break;
    case CY_DSADC_OCD_TST_PH_NL_NO_OUT:
        printf("Mode 2 with (ocd_pos_out, ocd_neg_out) = (high, low)\r\n");
        break;
    case CY_DSADC_OCD_TST_PL_NH_NO_OUT:
        printf("Mode 2 with (ocd_pos_out, ocd_neg_out) = (low, high)\r\n");
        break;
    case CY_DSADC_OCD_TST_PL_NL_NO_OUT:
        printf("Mode 2 with (ocd_pos_out, ocd_neg_out) = (low, low)\r\n");
        break;
    case CY_DSADC_OCD_TST_DISABLED:
        printf("Mode0; self-test mode disabled\r\n");
        break;
    default:
        /* Should not reach here */
        printf("Unknown mode detected!!\r\n");
        printf("Operation aborted\r\n");
        CY_ASSERT(0);
        break;
    }
}

/******************************************************************************
 * Function Name: Print_OCD0_Threshold
 ******************************************************************************
 * Summary:
 *  Converts macro to semantic context of the current OCD0 threshold setting.
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Print_OCD0_Threshold(void)
{
    /* Print the current OCD0 threshold */
    switch (OCD0_config.ocdThreshold)
    {
    case CY_DSADC_OCD_THRESH_37_5MV:
        printf("OCD0 Threshold: 37.5 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_40_0MV:
        printf("OCD0 Threshold: 40 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_42_5MV:
        printf("OCD0 Threshold: 42.5 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_45_0MV:
        printf("OCD0 Threshold: 45 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_47_5MV:
        printf("OCD0 Threshold: 47.5 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_50_0MV:
    case CY_DSADC_OCD_THRESH_50_0MV_A:
    case CY_DSADC_OCD_THRESH_50_0MV_B:
        printf("OCD0 Threshold: 50 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_75_0MV:
        printf("OCD0 Threshold: 75 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_80_0MV:
        printf("OCD0 Threshold: 80 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_85_0MV:
        printf("OCD0 Threshold: 85 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_90_0MV:
        printf("OCD0 Threshold: 90 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_95_0MV:
        printf("OCD0 Threshold: 95 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_100MV:
    case CY_DSADC_OCD_THRESH_100MV_A:
    case CY_DSADC_OCD_THRESH_100MV_B:
        printf("OCD0 Threshold: 100 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_150MV:
        printf("OCD0 Threshold: 150 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_160MV:
        printf("OCD0 Threshold: 160 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_170MV:
        printf("OCD0 Threshold: 170 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_180MV:
        printf("OCD0 Threshold: 180 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_190MV:
        printf("OCD0 Threshold: 190 [mV]\r\n");
        break;
    case CY_DSADC_OCD_THRESH_200MV:
    case CY_DSADC_OCD_THRESH_200MV_A:
    case CY_DSADC_OCD_THRESH_200MV_B:
    case CY_DSADC_OCD_THRESH_200MV_C:
        printf("OCD0 Threshold: 200 [mV]\r\n");
        break;
    default:
        printf("OCD0 Threshold: Unknown\r\n");
        break;
    }
}

/******************************************************************************
 * Function Name: Print_Glitch_Filter_Count
 ******************************************************************************
 * Summary:
 *  Prints the current glitch filter count from OCD status.
 *
 * Parameters:
 *  uint32_t ocdStatus
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Print_Glitch_Filter_Count(uint32_t ocdStatus)
{
    int16_t glitchFilterCount = (int16_t)((ocdStatus & CY_DSADC_OCD_STATUS_GLITCH_FILTER_COUNT)
                                >> PACSS_MMIO_OCD_STRUCT_OCD_STATUS_GLITCH_FILTER_COUNT_Pos);
    printf("Glitch filter counter: %d\r\n", glitchFilterCount);
}

/******************************************************************************
 * Function Name: Print_OCD_Comparator_Status
 ******************************************************************************
 * Summary:
 *  Prints the comparator status from OCD status.
 *
 * Parameters:
 *  uint32_t ocdStatus
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Print_OCD_Comparator_Status(uint32_t ocdStatus)
{
    printf("Negative comparator: ");
    if (CY_DSADC_OCD_STATUS_OCD_NEG_COMP == (ocdStatus & CY_DSADC_OCD_STATUS_OCD_NEG_COMP))
    {
        printf("Exceeding OCD threshold with ocd_neg_out asserted\r\n");
    }
    else
    {
        printf("Within OCD threshold\r\n");
    }

    printf("Positive comparator: ");
    if (CY_DSADC_OCD_STATUS_OCD_POS_COMP == (ocdStatus & CY_DSADC_OCD_STATUS_OCD_POS_COMP))
    {
        printf("Exceeding OCD threshold with ocd_pos_out asserted\r\n");
    }
    else
    {
        printf("Within OCD threshold\r\n");
    }
}

/******************************************************************************
 * Function Name: Print_OCD_Output_Status
 ******************************************************************************
 * Summary:
 *  Prints the OCD0 output status from OCD status.
 *
 * Parameters:
 *  uint32_t ocdStatus
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Print_OCD_Output_Status(uint32_t ocdStatus)
{
    printf("OCD Output (ocd_out): ");
    if (CY_DSADC_OCD_STATUS_OCD == (ocdStatus & CY_DSADC_OCD_STATUS_OCD))
    {
        printf("Asserted \r\n");
    }
    else
    {
        printf("Not asserted \r\n");
    }
}

/******************************************************************************
 * Function Name: Print_OCD0_Intr_Status
 ******************************************************************************
 * Summary:
 *  Prints which OCD0 interrupt flags are set and their details.
 *
 * Parameters:
 *  uint32_t ocdStatus
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Print_OCD0_Intr_Status(uint32_t ocdStatus)
{
    if (g_ocd0Trigger || g_ocd0Unfiltered || g_ocd0Fault)
    {
        printf("OCD0 Interrupt Status:\r\n");
    }

    if (true == g_ocd0Trigger)
    {
        g_ocd0Trigger = false;
        printf("\r\n    - OCD0 Trigger Interrupt occurred!!\r\n");
        if (CY_DSADC_OCD_STATUS_OCD_NEG_HELD == (ocdStatus & CY_DSADC_OCD_STATUS_OCD_NEG_HELD))
        {
            printf("      Glitch filter counter exceeds Negative Limit\r\n");
        }
        if (CY_DSADC_OCD_STATUS_OCD_POS_HELD == (ocdStatus & CY_DSADC_OCD_STATUS_OCD_POS_HELD))
        {
            printf("      Glitch filter counter exceeds Positive Limit\r\n");
        }
        printf("      OCD0 output (ocd_out) is asserted to invert GPIO polarity; LED is turned off\r\n");
    }

    if (true == g_ocd0Unfiltered)
    {
        g_ocd0Unfiltered = false;
        printf("\r\n    - OCD0 Unfiltered Interrupt occurred!!\r\n");
        printf("      OCD0 threshold is exceeded\r\n");
        printf("      Glitch filter count at the time interrupt occurred: %d\r\n", g_glitchFilterCountUnfilteredIntr);
    }

    if (true == g_ocd0Fault)
    {
        g_ocd0Fault = false;
        printf("\r\n    - OCD0 Fault Interrupt occurred!!\r\n");
        printf("      Operation aborted\r\n");
        CY_ASSERT(0);
    }

    printf("________________________________________________________________\r\n\r\n");
}

/* [] END OF FILE */
