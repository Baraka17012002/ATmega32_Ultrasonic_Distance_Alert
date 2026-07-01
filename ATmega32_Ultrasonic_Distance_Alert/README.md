# Project 17: Ultrasonic Distance Measurement and Obstacle Alert System
# Group number: 17
# Participants Names & their Registration Numbers.
|   Names                                    | Registration Number
|**`BARAKA MARWA MWITA`**                    |**`T23-03-13655`**
|**`PILLI ALLY`**                            |**`T23-03-09253`**
|**`CHARLES LAURIAN`**                       |**`T23-03-11428`**
|**`BEATRICE FORTUNATUS`**                   |**`T23-03-10762`**

---

This repository contains the complete design, firmware, and simulation assets for an automated distance measurement and obstacle warning system built using the **ATmega32 microcontroller**. The system utilizes an ultrasonic sensor to dynamically calculate object proximity and drives visual, audible, and textual (LCD) indicators based on distinct safety thresholds.

---

## System Pin Mapping

The hardware connections are mapped to optimize peripheral functions while avoiding internal hardware resource conflicts (such as JTAG or ADC constraints).

| ATmega32 Resource | Pin Direction  | Connected Peripheral / Function |
| :---              | :---           | :---                            |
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

---

## Distance Thresholds & System Behaviors

The system evaluates distance measurements and categorizes them into three zones:
|    Distance                                   |      Action
|* **Safe Zone (Distance > 50 cm):              | ** Green LED turns ON. LCD prints `Status: Safe`.
|* **Warning Zone (20 cm ≤ Distance ≤ 50 cm):  | ** Yellow LED turns ON. LCD prints `Status: Warning`.
|* **Danger Zone (Distance < 20 cm):            | ** Red LED turns ON and the Active Buzzer triggers continuously. LCD prints `Status: Danger`.
|* **Out of Range / Timeout:                    | ** If no echo returns within the safety window, the system clears all indicators and displays `OUT OF                                 RANGE`.

---

## Hardware Circuit Notes

### 1. Port C JTAG Precaution
Pins `PC2`-`PC5` are shared with the factory-enabled JTAG interface on the ATmega32. Because the LCD data lines utilize `PC4` and `PC5`, the firmware explicitly disables JTAG in software by executing a time-critical double-write sequence to the `MCUCSR` register at initialization.

### 2. Buzzer Driver Circuit
An ATmega32 I/O pin cannot directly source the current required by an electromagnetic buzzer. To prevent pin damage, `PB4` is wired to a $1\text{ k}\Omega$ base resistor driving a **2N2222 (or BC547) NPN transistor** configuration acting as a low-side switch, paired with a parallel **1N4148 flyback diode** to suppress inductive voltage spikes.

---

## System Flowchart

```mermaid
graph TD
    Start([START]) --> Init[System Initialization:<br>- Disable JTAG<br>- Configure Ports A, B, C, D Directions<br>- Initialize 16x2 LCD into 4-bit Mode<br>- Clear Indicators]
    Init --> DispActive[Display on LCD:<br>"SYSTEM ACTIVE"]
    
    DispActive --> CheckReset{Is Reset Button Pressed?<br>Pin PA0 == 0?}
    
    CheckReset -- Yes --> ClearOut[Clear Hardware Outputs<br>Display 'RESETTING...' on LCD]
    ClearOut --> CheckReset
    
    CheckReset -- No --> GenTrig[Send 10us Trigger Pulse<br>on Pin PB0]
    GenTrig --> MeasEcho[Measure Echo Width<br>Using Timer1 Capture<br>Pin PD6 / ICP1]
    
    MeasEcho --> CheckTimeout{Did Timeout Occur?<br>No Echo Pulse Detected?}
    
    CheckTimeout -- Yes --> DispOR[Display 'OUT OF RANGE'<br>Turn All Indicator Outputs OFF]
    DispOR --> LoopDelay
    
    CheckTimeout -- No --> CalcDist[Calculate Distance:<br>Dist = Timer1 Counts / 933]
    CalcDist --> DispDist[Display Distance on<br>LCD Line 1]
    
    DispDist --> EvalThresh{Evaluate Distance Thresholds}
    
    EvalThresh -- Dist > 50 --► Safe[Status: Safe<br>- LCD: 'Safe'<br>- Green LED PB1 ON<br>- Others OFF]
    EvalThresh -- 20 <= Dist <= 50 --► Warn[Status: Warning<br>- LCD: 'Warning'<br>- Yellow LED PB2 ON<br>- Others OFF]
    EvalThresh -- Dist < 20 --► Danger[Status: Danger<br>- LCD: 'Danger'<br>- Red LED PB3 ON<br>- Buzzer PB4 ON<br>- Others OFF]
    
    Safe --> LoopDelay[Delay 250ms Loop<br>Refresh Pacing]
    Warn --> LoopDelay
    Danger --> LoopDelay
    
    LoopDelay --> CheckReset