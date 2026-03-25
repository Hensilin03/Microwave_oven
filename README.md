# Microwave Oven System

## Overview
This project implements a **Microwave Oven Control System** using the **PIC16F877A microcontroller**.  
It supports multiple cooking modes, time/temperature control, and basic safety handling using a CLCD interface and keypad input.

---

## Hardware
- PIC16F877A  
- CLCD (16x2 / 20x4)  
- Matrix Keypad  
- Buzzer  
- Fan (output)  
- Door Switch  
- Timer2  

---

## Software
- MPLAB X IDE  
- XC8 Compiler  
- PICSimLab 

---

## Features
- Mode selection: Microwave, Grill, Convection  
- Time setting (MM:SS)  
- Temperature input (Convection mode)  
- Pre-heating (60 seconds)  
- Start / Pause / Resume / Stop  
- Door safety check  
- Buzzer alert on completion  
- Quick start (30 seconds)
- Dynamic time extension during operation (Add 30 sec)
- Pause and resume functionality

---

## System Flow
```
Power ON
↓
Main Menu
↓
User Action
├── 1/2/3 → Select Mode
│     ├── Micro / Grill → Set Time → # (Start) → Cooking → Time Up → Buzzer → Menu
│     └── Convection → Set Temp → Preheat → Set Time → # (Start) → Cooking → Time Up → Buzzer → Menu
│
└── 4 → Quick Start (30 sec cooking)
      ↓
   Cooking
      ↓
   (4 → Add Time / Resume, 5 → Pause, 6 → Stop)
      ↓
   Time Up → Buzzer → Menu
```

---

## Keypad Mapping
| Key | Function |
|-----|--------|
| 1 | Microwave |
| 2 | Grill |
| 3 | Convection |
| 4 | Quick Start / Add Time / Resume |
| 5 | Pause |
| 6 | Stop |
| * | Clear |
| # | Enter / Start |

---

## Display States

**Menu**
```

1. MICRO
2. GRILL
3. CONVECTION
4. START

```

**Set Time**
```
SET TIME [MM:SS]
TIME  00:00

* CLEAR   # ENTER
```

**Running**
```
TIME : MM:SS
4. START/RESUME
5. PAUSE
6. STOP

```

**Set Temperature**
```
SET TEMP <°C>
TEMP : 000
```

**Pre-heating**
```
PRE HEATING
TIME LEFT : XX s
```
**Completion**
```
TIME'S UP!
ENJOY YOUR MEAL
```

---

## Safety Behavior
- If door opens during operation:
  - Timer stops  
  - Fan OFF  
  - Buzzer ON  
  - Displays warning  
- Resumes only after door is closed  

---

## Core Logic
- State machine using `operation_mode`  
- Timer2 interrupt for countdown  
- Keypad-driven input handling  
- LCD updates based on current state  

---

## States
- NOT_PRESSED (Menu)
- MICRO / GRILL / CONVECTION (Setup)
- TIME_DISPLAY (Cooking)
- PAUSE
- STOP

---

## Author
Hensilin Rithista S  
Embedded Systems Project  
PIC16F877A

