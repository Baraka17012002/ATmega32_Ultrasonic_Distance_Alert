## Distance Thresholds & System Behaviors

The system evaluates distance measurements and categorizes them into three zones:
|    Distance                                   |      Action
|* **Safe Zone (Distance > 50 cm):              | ** Green LED turns ON. LCD prints `Status: Safe`.
|* **Warning Zone (20 cm ≤ Distance ≤ 50 cm):  | ** Yellow LED turns ON. LCD prints `Status: Warning`.
|* **Danger Zone (Distance < 20 cm):            | ** Red LED turns ON and the Active Buzzer triggers continuously. LCD prints `Status: Danger`.
|* **Out of Range / Timeout:                    | ** If no echo returns within the safety window, the system clears all indicators and displays `OUT OF                                 RANGE`.
