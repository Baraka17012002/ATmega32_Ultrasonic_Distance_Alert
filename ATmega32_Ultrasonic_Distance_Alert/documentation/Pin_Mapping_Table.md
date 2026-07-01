
## System Pin Mapping

The hardware connections are mapped to optimize peripheral functions while avoiding internal hardware resource conflicts (such as JTAG or ADC constraints).

| ATmega32 Resource | Pin Direction  | Connected Peripheral / Function |
| :--- | :--- | :--- |
| **`PB0`**         | Digital Output | Ultrasonic Sensor Trigger Pin |
| **`PD6 / ICP1`**  | Digital Input  | Ultrasonic Sensor Echo Pin (Timer1 Input Capture) |
| **`PB1`**         | Digital Output | Green LED (Safe Zone Status Indicator) |
| **`PB2`**         | Digital Output | Yellow LED (Warning Zone Status Indicator) |
| **`PB3`**         | Digital Output | Red LED (Danger Zone Status Indicator) |
| **`PB4`**         | Digital Output | 5V Active Buzzer (Proximity Alarm Switch) |
| **`PA0`**         | Digital Input  | Manual System Reset Push-Button (Internal Pull-Up) |
| **`PC0`**         | Digital Output | 16x2 LCD - Register Select (`RS`) |
| **`PC1`**         | Digital Output | 16x2 LCD - Enable (`EN`) |
| **`PC4`**         | Digital Output | 16x2 LCD - Data Line 4 (`D4`) |
| **`PC5`**         | Digital Output | 16x2 LCD - Data Line 5 (`D5`) |
| **`PC6`**         | Digital Output | 16x2 LCD - Data Line 6 (`D6`) |
| **`PC7`**         | Digital Output | 16x2 LCD - Data Line 7 (`D7`) |

