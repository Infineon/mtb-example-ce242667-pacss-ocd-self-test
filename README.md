# PSOC&trade; 4 HV: PACSS OCD self-test

This code example demonstrates the overcurrent detection (OCD) self-test mode in the PSOC&trade; 4 HVPA family PACSS block.

The self-test mode allows software to force specific comparator output states without actual overcurrent input, enabling verification that the OCD comparators, glitch filter, interrupt path, and output pin logic operate correctly. When you select a self-test mode via UART, the application displays the resulting OCD status in real time.

[View this README on GitHub.](https://github.com/Infineon/mtb-example-ce242667-pacss-ocd-self-test)

[Provide feedback on this code example.](https://yourvoice.infineon.com/jfe/form/SV_1NTns53sK2yiljn?Q_EED=eyJVbmlxdWUgRG9jIElkIjoiQ0UyNDI2NjciLCJTcGVjIE51bWJlciI6IjAwMi00MjY2NyIsIkRvYyBUaXRsZSI6IlBTT0MmdHJhZGU7IDQgSFY6IFBBQ1NTIE9DRCBzZWxmLXRlc3QiLCJyaWQiOiJzb3JhLnNhdG9AaW5maW5lb24uY29tIiwiRG9jIHZlcnNpb24iOiIxLjAuMCIsIkRvYyBMYW5ndWFnZSI6IkVuZ2xpc2giLCJEb2MgRGl2aXNpb24iOiJNQ0QiLCJEb2MgQlUiOiJBVVRPIiwiRG9jIEZhbWlseSI6IkFVVE8gUFNPQyJ9)


## Requirements

- [ModusToolbox&trade;](https://www.infineon.com/modustoolbox) v3.7 or later (tested with v3.7)
- Board support package (BSP) minimum required version: 3.1.0
- Programming language: C
- Associated parts: [PSOC&trade; 4 HV MCU](https://www.infineon.com/products/microcontroller/32-bit-psoc-arm-cortex/psoc-4-hv-m0)


## Supported toolchains (make variable 'TOOLCHAIN')

- GNU Arm&reg; Embedded Compiler v14.2.1 (`GCC_ARM`) – Default value of `TOOLCHAIN`
- Arm&reg; Compiler v6.22 (`ARM`)
- IAR C/C++ Compiler v9.50.2 (`IAR`)


## Supported kits (make variable 'TARGET')

- [PSOC&trade; 4 HVPA-SPM 1.0 Evaluation Kit](https://www.infineon.com/design-resources/finder-selection-tools/evaluation-board) (`KIT_PSOC-HVPA-SPM1_LITE`) – Default value of `TARGET`


## Hardware setup

This code example requires a jumper wire connection between the OCD output pin P3[2] and the LED pin P2[6] on the board to visualize the OCD output state via the onboard LED.

> **Note:** Some of the PSOC&trade; 4 HV kits ship with KitProg2 installed. ModusToolbox&trade; requires KitProg3. Before using this code example, make sure that the board is upgraded to KitProg3. The tool and instructions are available in the [Firmware Loader](https://github.com/Infineon/Firmware-loader) GitHub repository. If you do not upgrade, you will see an error like "unable to find CMSIS-DAP device" or "KitProg firmware is out of date".


## Software setup

See the [ModusToolbox&trade; tools package installation guide](https://www.infineon.com/ModusToolboxInstallguide) for information about installing and configuring the tools package.

Install a terminal emulator if you do not have one. Instructions in this document use [Tera Term](https://teratermproject.github.io/index-en.html).

This example requires no additional software or tools.


## Using the code example


### Create the project

The ModusToolbox&trade; tools package provides the Project Creator as both a GUI tool and a command line tool.

<details><summary><b>Use Project Creator GUI</b></summary>

1. Open the Project Creator GUI tool

   There are several ways to do this, including launching it from the dashboard or from inside the Eclipse IDE. For more details, see the [Project Creator user guide](https://www.infineon.com/ModusToolboxProjectCreator) (locally available at *{ModusToolbox&trade; install directory}/tools_{version}/project-creator/docs/project-creator.pdf*)

2. On the **Choose Board Support Package (BSP)** page, select a kit supported by this code example. See [Supported kits](#supported-kits-make-variable-target)

   > **Note:** To use this code example for a kit not listed here, you may need to update the source files. If the kit does not have the required resources, the application may not work

3. On the **Select Application** page:

   a. Select the **Applications(s) Root Path** and the **Target IDE**

      > **Note:** Depending on how you open the Project Creator tool, these fields may be pre-selected for you

   b. Select this code example from the list by enabling its check box

      > **Note:** You can narrow the list of displayed examples by typing in the filter box

   c. (Optional) Change the suggested **New Application Name** and **New BSP Name**

   d. Click **Create** to complete the application creation process

</details>


<details><summary><b>Use Project Creator CLI</b></summary>

The 'project-creator-cli' tool can be used to create applications from a CLI terminal or from within batch files or shell scripts. This tool is available in the *{ModusToolbox&trade; install directory}/tools_{version}/project-creator/* directory.

Use a CLI terminal to invoke the 'project-creator-cli' tool. On Windows, use the command-line 'modus-shell' program provided in the ModusToolbox&trade; installation instead of a standard Windows command-line application. This shell provides access to all ModusToolbox&trade; tools. You can access it by typing "modus-shell" in the search box in the Windows menu. In Linux and macOS, you can use any terminal application.

The following example clones the "[PACSS OCD self-test](https://github.com/Infineon/mtb-example-ce242667-pacss-ocd-self-test)" application with the desired name "PACSS_OCD_self_test" configured for the *KIT_PSOC-HVPA-SPM1_LITE* BSP into the specified working directory, *C:/mtb_projects*:

   ```
   project-creator-cli --board-id KIT_PSOC-HVPA-SPM1_LITE --app-id mtb-example-ce242667-pacss-ocd-self-test --user-app-name PACSS_OCD_self_test --target-dir "C:/mtb_projects"
   ```

The 'project-creator-cli' tool has the following arguments:

Argument | Description | Required/optional
---------|-------------|-----------
`--board-id` | Defined in the <id> field of the [BSP](https://github.com/Infineon?q=bsp-manifest&type=&language=&sort=) manifest | Required
`--app-id`   | Defined in the <id> field of the [CE](https://github.com/Infineon?q=ce-manifest&type=&language=&sort=) manifest | Required
`--target-dir`| Specify the directory in which the application is to be created if you prefer not to use the default current working directory | Optional
`--user-app-name`| Specify the name of the application if you prefer to have a name other than the example's default name | Optional

<br>

> **Note:** The project-creator-cli tool uses the `git clone` and `make getlibs` commands to fetch the repository and import the required libraries. For details, see the "Project creator tools" section of the [ModusToolbox&trade; tools package user guide](https://www.infineon.com/ModusToolboxUserGuide) (locally available at {ModusToolbox&trade; install directory}/docs_{version}/mtb_user_guide.pdf).

</details>


### Open the project

After the project has been created, you can open it in your preferred development environment.


<details><summary><b>Eclipse IDE</b></summary>

If you opened the Project Creator tool from the included Eclipse IDE, the project will open in Eclipse automatically.

For more details, see the [Eclipse IDE for ModusToolbox&trade; user guide](https://www.infineon.com/MTBEclipseIDEUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_ide_user_guide.pdf*).

</details>


<details><summary><b>Visual Studio (VS) Code</b></summary>

Launch VS Code manually, and then open the generated *{project-name}.code-workspace* file located in the project directory.

For more details, see the [Visual Studio Code for ModusToolbox&trade; user guide](https://www.infineon.com/MTBVSCodeUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_vscode_user_guide.pdf*).

</details>


<details><summary><b>Arm&reg; Keil&reg; µVision&reg;</b></summary>

Double-click the generated *{project-name}.cprj* file to launch the Keil&reg; µVision&reg; IDE.

For more details, see the [Arm&reg; Keil&reg; µVision&reg; for ModusToolbox&trade; user guide](https://www.infineon.com/MTBuVisionUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_uvision_user_guide.pdf*).

</details>


<details><summary><b>IAR Embedded Workbench</b></summary>

Open IAR Embedded Workbench manually, and create a new project. Then select the generated *{project-name}.ipcf* file located in the project directory.

For more details, see the [IAR Embedded Workbench for ModusToolbox&trade; user guide](https://www.infineon.com/MTBIARUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_iar_user_guide.pdf*).

</details>


<details><summary><b>Command line</b></summary>

If you prefer to use the CLI, open the appropriate terminal, and navigate to the project directory. On Windows, use the command-line 'modus-shell' program; on Linux and macOS, you can use any terminal application. From there, you can run various `make` commands.

For more details, see the [ModusToolbox&trade; tools package user guide](https://www.infineon.com/ModusToolboxUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mtb_user_guide.pdf*).

</details>


## Operation

1. Connect the board to your PC using the provided USB cable through the KitProg3 USB connector

2. Open a terminal program and select the KitProg3 COM port. Set the serial port parameters to 8N1 and 115200 baud

3. Program the board using one of the following:

   <details><summary><b>Using Eclipse IDE</b></summary>

      1. Select the application project in the Project Explorer

      2. In the **Quick Panel**, scroll down, and click **\<Application Name> Program (KitProg3_MiniProg4)**
   </details>


   <details><summary><b>In other IDEs</b></summary>

   Follow the instructions in your preferred IDE.

   </details>


   <details><summary><b>Using CLI</b></summary>

     From the terminal, execute the `make program` command to build and program the application using the default toolchain to the default target. The default toolchain is specified in the application's Makefile but you can override this value manually:
      ```
      make program TOOLCHAIN=<toolchain>
      ```

      Example:
      ```
      make program TOOLCHAIN=GCC_ARM
      ```
   </details>

4. After programming, the application starts automatically. The terminal first displays an interactive menu to select the OCD self-test mode

   **Figure 1. Self-test menu**

   ![](images/terminal_ocd_selftest_menu.png)

   Select a mode by pressing the corresponding key:
   - **'0'**: Self-test disabled; OCD operates normally using actual analog input
   - **'1'**: Self-test Mode 1; comparator outputs are forced to the selected state and triggers, interrupts, and the OCD output pin are enabled
   - **'2'**: Self-test Mode 2, same as Mode 1, but triggers, interrupts, and the OCD output pin are disabled (comparator status remain visible in the status register)

   For Mode 1 and Mode 2, a second menu allows you choose the forced comparator output combination:
   - (ocd_pos_out, ocd_neg_out) = (high, high), (high, low), (low, high), or (low, low)

5. After selection, the terminal continuously displays OCD status, including the current ADC measurement, threshold voltage, glitch filter counter, comparator outputs, OCD output state, and any OCD interrupts

   **Figure 2. Terminal output**

   ![](images/terminal_ocd_selftest_result.png)

6. Verify the expected behavior for each self-test mode as described in the [Expected behavior per self-test mode](#expected-behavior-per-self-test-mode) table in the Design and implementation section


## Debugging

You can debug the example to step through the code.


<details><summary><b>In Eclipse IDE</b></summary>

Use the **\<Application Name> Debug (KitProg3_MiniProg4)** configuration in the **Quick Panel**. For details, see the "Program and debug" section in the [Eclipse IDE for ModusToolbox&trade; user guide](https://www.infineon.com/MTBEclipseIDEUserGuide).

</details>


<details><summary><b>In other IDEs</b></summary>

Follow the instructions in your preferred IDE.

</details>


## Design and implementation

### Overview

The OCD self-test mode is a diagnostic feature that allows software to verify the OCD signal path without requiring an actual overcurrent condition on the analog inputs. This is essential in safety-critical battery management systems that required periodic functional testing of protection mechanisms.

In self-test mode, the OCD comparator outputs (`ocd_pos_out`/`ocd_neg_out`) are forced to user-selected logic levels by firmware, bypassing the actual analog comparison. This allows verification of the downstream logic, including glitch filter counting, interrupt generation, and output pin assertion.


### Self-test modes

The OCD supports three self-test configurations, set via the `Cy_DSADC_OcdSetTestMode()` function:

**Table 1. Self-test modes**

Mode | ST_MODE | Description
:--- | :------ | :----------
Mode 0 (Disabled) | 0 | Normal operation; comparator outputs are driven by actual analog input
Mode 1 | 1 | Self-test with full signal path; forced comparator outputs propagate through glitch filter, generate interrupts, and assert OCD output pin
Mode 2 | 2 | Self-test with output suppressed; forced comparator outputs propagate through glitch filter only; triggers, interrupts, and OCD output pin are disabled

<br>

For Mode 1 and Mode 2, the forced output state of each comparator is independently configurable:

**Table 2. Forced comparator output combinations**

Combination | ocd_pos_out | ocd_neg_out
:---------- | :---------- | :----------
PH_NH | High | High
PH_NL | High | Low
PL_NH | Low | High
PL_NL | Low | Low

<br>

**Figure 3. Software flowchart**

![](images/pacss_self_test_flowchart.png)

- At startup, the application initializes the PACSS block (including OCD) via `cybsp_init()` initialization, which calls `Cy_DSADC_Init()` with the required startup sequence. Then `Cy_DSADC_OcdInit()` configures OCD0 with threshold, glitch filter, and comparator settings from the Device Configurator.
<br>

- The OCD configuration is verified by reading it back using `Cy_DSADC_OcdGetConfig()` and comparing each field with the original. If any mismatch is detected, the application halts
<br>

- You are prompted via UART to select a self-test mode (Mode 0/1/2). For Mode 1 and 2, select a forced comparator output combination. The selection is applied using `Cy_DSADC_OcdSetTestMode()`
<br>

- After applying the self-test mode, the OCD output mode is set, hold status is cleared, and OCD is enabled. Three OCD interrupt types are registered:
  - **Trigger:** Glitch filter count reached the positive or negative limit
  - **Unfiltered:** OCD threshold exceeded (before glitch filtering)
  - **Fault:** OCD operation error
<br>

- The ADC conversion on ACHAN0/DCHAN0 runs continuously to measure the actual shunt current alongside the OCD self-test status. After the FIR filter settles, ADC results are displayed
<br>

- In the main loop, the application reads and displays the complete OCD status every second, including the active self-test mode, glitch filter counter, positive/negative comparator output states, OCD combined output (ocd_out), and any interrupt events


### Expected behavior per self-test mode

**Table 3** summarizes the expected behavior for each combination of self-test mode and forced comparator output state.

**Table 3. Expected behavior per self-test mode and output combination**

Mode | Output combination | Pos comparator | Neg comparator | Glitch filter counter | Unfiltered interrupt | Trigger interrupt | OCD output (ocd_out)
:--- | :----------------- | :------------- | :------------- | :-------------------- | :------------------- | :---------------- | :-------------------
Mode 0 | *(N/A — actual input)* | Follows analog input | Follows analog input | Follows analog input | Follows analog input | Follows analog input | Follows analog input
Mode 1 | PH_NH (high, high) | Exceeding | Exceeding | No change | Fires once at start | Does not fire | Not asserted
Mode 1 | PH_NL (high, low) | Exceeding | Within | Counts up (positive) | Fires once at start | Fires when count reaches Positive Limit | Asserted
Mode 1 | PL_NH (low, high) | Within | Exceeding | Counts down (negative) | Fires once at start | Fires when count reaches Negative Limit | Asserted
Mode 1 | PL_NL (low, low) | Within | Within | No change | Does not fire | Does not fire | Not asserted
Mode 2 | PH_NH (high, high) | Exceeding | Exceeding | No change | Does not fire | Does not fire | Not asserted
Mode 2 | PH_NL (high, low) | Exceeding | Within | Counts up (positive) | Does not fire | Does not fire | Not asserted
Mode 2 | PL_NH (low, high) | Within | Exceeding | Counts down (negative) | Does not fire | Does not fire | Not asserted
Mode 2 | PL_NL (low, low) | Within | Within | No change | Does not fire | Does not fire | Not asserted

<br>

> **Note:** When both comparators are forced high (PH_NH), their effects on the glitch filter counter cancel each other out, resulting in no net change. Consequently, the counter never reaches either limit, so the trigger interrupt does not fire and the OCD output is not asserted.


### OCD output pin behavior

The OCD output is routed to a GPIO pin and controls an onboard LED. Its behavior depends on the I/O polarity configuration and the current OCD state:

- The I/O polarity is configured via the `ioPolarity` field in the OCD configuration. When set to **Assert High**, the pin is driven low while OCD is not triggered, and driven high when OCD output is asserted; the inverse applies for **Assert Low**
- **Before a self-test mode is selected** (i.e., during the startup menu), and **in Mode 2**, the OCD output pin is in a **High-Z (high-impedance)** state. Because the pin is not actively driven, the onboard LED may appear dimly lit due to the floating input
- In **Mode 0** and **Mode 1**, the OCD actively drives the pin according to the I/O polarity and OCD output state


### OCD configuration parameters

**Table 4. OCD configuration parameters**

Parameter | Default value | Description
:-------- | :------------ | :----------
OCD Threshold | 37.5 mV | Differential voltage threshold for overcurrent detection
Positive Limit | 500 | Glitch filter count limit for positive (discharge) overcurrent
Negative Limit | 500 | Glitch filter count limit for negative (charge) overcurrent
Glitch Filter Mode | Continuous | Filter mode (Continuous or Single-shot)
Clock Division | /2 | OCD sampling clock divider

<br>


### Resources and settings

**Table 5. Application resources**

Resource |  Alias/object     |    Purpose
:------- | :------------    | :------------
UART     | CYBSP_UART | UART object used for self-test mode selection and status display
PACSS    | PACSS | ADC for shunt voltage measurement and OCD for overcurrent detection
OCD      | OCD0 | Overcurrent detector instance under self-test

<br>


## Related resources

Resources  | Links
-----------|----------------------------------
Application notes  | [AN230264](https://documentation.infineon.com/psoc4atv/docs/ygz1669348171791) – Getting started with PSOC&trade; HVPA family <br>[AN230370](https://documentation.infineon.com/psoc4atv/docs/ukh1669348716746) – Precision analog channel subsystem in PSOC&trade; 4 HVPA family <br> [AN0034](https://www.infineon.com/row/public/documents/10/42/infineon-an0034-getting-started-with-psoc-4-hv-ms-mcus-in-modustoolbox-applicationnotes-en.pdf) – Getting started with PSOC&trade; 4 HVMS and PSOC&trade; 4 HVPA MCUs in ModusToolbox&trade;
Code examples | [Using ModusToolbox&trade;](https://github.com/Infineon/Code-Examples-for-ModusToolbox-Software) on GitHub
Device documentation | [PSOC&trade; 4 HVPA datasheets](https://documentation.infineon.com/psoc4atv/docs/rsd1669346756301) <br> [PSOC&trade; 4 HVPA MCU reference manuals](https://documentation.infineon.com/psoc4atv/docs/vkg1670389100008)
Development kits | Select your kits from the [Evaluation board finder](https://www.infineon.com/cms/en/design-support/finder-selection-tools/product-finder/evaluation-board)
Libraries on GitHub | [mtb-pdl-cat2](https://github.com/Infineon/mtb-pdl-cat2) – PSOC&trade; 4 Peripheral Driver Library (PDL)<br> [mtb-hal-cat2](https://github.com/Infineon/mtb-hal-cat2) – Hardware Abstraction Layer (HAL) library
Tools  | [ModusToolbox&trade;](https://www.infineon.com/modustoolbox) – ModusToolbox&trade; software is a collection of easy-to-use libraries and tools enabling rapid development with Infineon MCUs for applications ranging from wireless and cloud-connected systems, edge AI/ML, embedded sense and control, to wired USB connectivity using PSOC&trade; Industrial/IoT MCUs, AIROC&trade; Wi-Fi and Bluetooth&reg; connectivity devices, XMC&trade; Industrial MCUs, and EZ-USB&trade;/EZ-PD&trade; wired connectivity controllers. ModusToolbox&trade; incorporates a comprehensive set of BSPs, HAL, libraries, configuration tools, and provides support for industry-standard IDEs to fast-track your embedded application development

<br>


## Other resources

Infineon provides a wealth of data at [www.infineon.com](https://www.infineon.com) to help you select the right device, and quickly and effectively integrate it into your design.


## Document history

Document title: *CE242667* – *PSOC&trade; 4 HV: PACSS OCD self-test*

 Version | Description of change
 ------- | ---------------------
 1.0.0   | New code example

<br>

All referenced product or service names and trademarks are the property of their respective owners.

The Bluetooth&reg; word mark and logos are registered trademarks owned by Bluetooth SIG, Inc., and any use of such marks by Infineon is under license.

PSOC&trade;, formerly known as PSoC&trade;, is a trademark of Infineon Technologies. Any references to PSoC&trade; in this document or others shall be deemed to refer to PSOC&trade;.

---------------------------------------------------------

(c) 2026, Infineon Technologies AG, or an affiliate of Infineon Technologies AG. All rights reserved.
This software, associated documentation and materials ("Software") is owned by Infineon Technologies AG or one of its affiliates ("Infineon") and is protected by and subject to worldwide patent protection, worldwide copyright laws, and international treaty provisions. Therefore, you may use this Software only as provided in the license agreement accompanying the software package from which you obtained this Software. If no license agreement applies, then any use, reproduction, modification, translation, or compilation of this Software is prohibited without the express written permission of Infineon.
<br>
Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A SPECIFIC USE/PURPOSE OR MERCHANTABILITY. Infineon reserves the right to make changes to the Software without notice. You are responsible for properly designing, programming, and testing the functionality and safety of your intended application of the Software, as well as complying with any legal requirements related to its use. Infineon does not guarantee that the Software will be free from intrusion, data theft or loss, or other breaches (“Security Breaches”), and Infineon shall have no liability arising out of any Security Breaches. Unless otherwise explicitly approved by Infineon, the Software may not be used in any application where a failure of the Product or any consequences of the use thereof can reasonably be expected to result in personal injury.
