# CLAUDE.md - Ecoit USCUV-G030F6 Project Guide

## Project Overview

This is an embedded systems firmware project for the **Ecoit USCUV** device - a portable UV and ultrasonic cleaning system with integrated battery charging management. The device is built on the STM32G030F6 microcontroller (ARM Cortex-M0+, TSSOP20 package).

**Device Features:**
- UV-C sterilization with Hall sensor-based lid detection
- Ultrasonic cleaning (USC) with frequency scanning
- Li-ion battery charging management with status indication
- Low-power standby mode
- Button-controlled operation with debouncing
- Multiple LED indicators for status feedback

**Current Version:** v0.4.0

---

## Repository Structure

```
clnee_file/
├── Core/
│   ├── Inc/                    # Header files
│   │   ├── main.h              # Main application header, GPIO pin definitions
│   │   ├── bsp.h               # Board Support Package interface
│   │   ├── task.h              # Task state machines definitions
│   │   ├── acio_driver.h       # ACIO library driver interface
│   │   ├── adc.h, dma.h, gpio.h, tim.h  # Peripheral drivers
│   │   └── stm32g0xx_*.h       # HAL and IT handlers
│   ├── Src/                    # Source files
│   │   ├── main.c              # Main application entry point
│   │   ├── bsp.c               # Hardware abstraction functions
│   │   ├── task.c              # State machine implementations
│   │   ├── acio_driver.c       # Button input handling
│   │   └── *.c                 # Peripheral initialization
│   └── Startup/
│       └── startup_stm32g030f6px.s  # Startup assembly code
├── Drivers/
│   ├── CMSIS/                  # ARM CMSIS headers
│   └── STM32G0xx_HAL_Driver/   # STM32 HAL library
├── ACIO/                       # Git submodule for input controller library
├── uploader/                   # Production programming scripts
│   ├── Ecoit-USCUV-G030F6.hex  # Compiled binary for flashing
│   └── single_auto_lock.ps1    # PowerShell flashing automation
├── Ecoit-USCUV-G030F6.ioc      # STM32CubeMX configuration file
├── STM32G030F6PX_FLASH.ld      # Linker script
└── .cproject, .project, .mxproject  # IDE project files
```

---

## Hardware Configuration

### Microcontroller: STM32G030F6Px
- **Core:** ARM Cortex-M0+ @ 16 MHz (HSI oscillator)
- **Flash:** 32 KB
- **RAM:** 8 KB
- **Package:** TSSOP20
- **Clock:** 16 MHz (no PLL, running on HSI)

### Pin Configuration

#### Analog Inputs (ADC1)
- **PA4 (ADC_IN4)** - `VBAT_DIV`: Battery voltage divider (÷2)
- **PA5 (ADC_IN5)** - `ISENSE`: Ultrasonic current sense
- **PA12 (ADC_IN16)** - `NTC`: Temperature sensor (NTC thermistor)
- **Internal** - Temperature sensor and Vref for calibration

#### Digital Inputs
- **PA0** - `BUTTON`: User button (pulled down)
- **PA1** - `CHRG_STAT_1`: Charge IC status (pulled up)
- **PA2** - `VUSB_DIV`: USB power detection
- **PB7** - `H_SENSE`: Hall sensor input (pulled down)

#### Digital Outputs
- **PA3** - `CHRG_CTRL`: Charge enable (open-drain with pull-up)
- **PA11** - `UV_EN`: UV-C lamp enable
- **PC15** - `H_EN`: Hall sensor power enable

#### PWM Outputs (Timers)
- **PA8 (TIM1_CH1)** - `PH`: Ultrasonic high-side driver
- **PA7 (TIM1_CH1N)** - `PL`: Ultrasonic low-side driver (complementary)
- **PA6 (TIM3_CH1)** - `STAT_IND`: Status LED brightness
- **PB5 (TIM3_CH2)** - `UV_IND`: UV indicator LED (active low)
- **PB9 (TIM17_CH1)** - `CHRG_LED`: Charging LED brightness

#### Debug Interface
- **PA13** - `SWDIO`: Serial Wire Debug data
- **PA14** - `SWCLK`: Serial Wire Debug clock

### Peripherals Configuration

#### ADC1
- **Mode:** Discontinuous conversion, triggered manually
- **DMA:** Channel 1, circular buffer of 5 values
- **Sampling:** 39.5 ADC cycles per channel
- **Channels:** VBAT, ISENSE, Temp, Vref, NTC

#### TIM1 (Ultrasonic PWM)
- **Frequency:** Variable 40-42 kHz (frequency scanning)
- **Mode:** Complementary PWM with deadtime
- **Duty Cycle:** 50%
- **Deadtime:** 1 count (~62.5 ns)
- **Auto-reload:** 381-401 (adjustable for frequency tuning)

#### TIM3 (LED Indicators)
- **Frequency:** 16 kHz
- **Channels:** STAT_IND (CH1), UV_IND (CH2, inverted polarity)
- **Period:** 1000 counts

#### TIM14 (System Tick for Freq Changer)
- **Frequency:** 100 Hz
- **Period:** 10,000 counts with prescaler 16

#### TIM17 (Charge LED)
- **Frequency:** 16 kHz
- **Period:** 1000 counts

#### DMA1
- **Channel 1:** ADC1 → Memory (5x 16-bit values)

---

## Software Architecture

### Main Loop Design
The firmware uses an **interrupt-driven, cooperative multitasking** architecture:
- `TIM14` ISR calls frequency changer at 100 Hz
- Main loop is empty (all work done in state machines called from ACIO update)
- Low power standby mode entered when idle

### Task State Machines

#### 1. Task_Charger (`task.c:29`)
**States:** INIT → IDLE/CHARGING/STANDBY

**Purpose:** Manages charging LED animation based on charger status

**Inputs:**
- `charger_state`: From CHRG_STAT_1 pin (0=charging, 1=complete)
- `vusb_state`: From VUSB_DIV pin (USB power detection)

**Behavior:**
- **IDLE:** LED off, no USB power
- **CHARGING:** Breathing animation (LED fades in/out)
- **STANDBY:** LED fully on (charging complete)

#### 2. Task_Cleaner (`task.c:85`)
**States:** INIT → IDLE → CLEAN_ENTRY → (CLEAN_UV | CLEAN_USC) → CLEAN_DONE

**Purpose:** Main cleaning operation controller

**Inputs:**
- `button_short_wait`: Short press detected
- `button_long_wait`: Long press detected (>1s)
- `hall_state`: Lid closed/open
- `vusb_state`: USB connected
- ADC values: Battery voltage, NTC temperature, current sense

**Modes:**
- **UV Cleaning:** Activated when Hall sensor detects closed lid
  - Duration: Up to 5 minutes
  - Exits on: Button press, timer expire, lid open, low battery (<3.5V)

- **USC Cleaning:** Activated when USB connected and sufficient battery
  - Duration: Up to 5 minutes (uses cost counter)
  - Exits on: Over-temperature (NTC < 0.8V), button press, USB disconnect
  - Uses `Update_USC()` for current-based feedback control
  - Frequency scanning via `Task_Freq_Changer()`

**Safety Features:**
- Disables charging during USC operation
- Temperature monitoring via NTC
- Battery voltage monitoring
- Cost tracking to prevent over-use

#### 3. Task_Power (`task.c:215`)
**States:** INIT → WFIDLE → STANDBY

**Purpose:** Power management and low-power mode

**Behavior:**
- Monitors system idle state for 10 seconds
- Enters STM32 STANDBY mode if no activity
- Wakeup on: Button press (PA0) or USB connect (PA2)

#### 4. Task_Freq_Changer (`task.c:242`)
**Purpose:** Ultrasonic frequency scanning for optimal efficiency

**Behavior:**
- Scans from 381 to 401 ARR value (~40-42 kHz)
- Triangle wave pattern: rising → falling → rising
- Called at 100 Hz from TIM14 ISR
- Improves cleaning by finding resonance frequency

### ACIO Library Integration

**ACIO (Abstract Controller Input/Output)** is a git submodule providing debouncing and gesture detection.

**Location:** `https://github.com/factoryal/ACIO.git`

**Usage in this project:** (`acio_driver.c`)
- `NthInputController`: Detects single/double clicks and long press
- Debounce time: 30 ms
- Long press threshold: 1 second (100 × 10ms)
- Callbacks trigger `button_short_wait` and `button_long_wait` flags

**Key Functions:**
- `ACIO_Init()`: Initializes button controller
- `ACIO_Update()`: Called every 1ms from `Tick_Update()`
- Callbacks set flags checked by Task_Cleaner

### ADC and Calibration

**ADC Conversion:** (`main.c:194`)
- Triggered via DMA in `Tick_Update()` every 1ms
- Conversion complete callback calculates voltages:
  - Uses internal Vref for calibration: `VREFINT_CAL_VREF / VREFINT_CAL_ADDR`
  - Battery voltage scaled by 2× divider
  - Temperature: `(V_sense - 0.76V) / 2.5mV/°C + 30°C`

**ADC Value Indices:**
```c
#define ADC_VAL_IDX_VBAT_DIV 0  // Battery voltage ÷ 2
#define ADC_VAL_IDX_ISENSE   1  // USC current sense
#define ADC_VAL_IDX_TEMP     2  // Internal temp sensor
#define ADC_VAL_IDX_VREF     3  // Internal Vref (calibration)
#define ADC_VAL_IDX_NTC      4  // External NTC thermistor
```

### BSP (Board Support Package) - `bsp.c`

Abstraction layer for hardware control:

| Function | Purpose |
|----------|---------|
| `Set_Stat_LED(brightness)` | Status LED brightness (0-999) |
| `Set_Chrg_LED(brightness)` | Charge LED brightness (0-999) |
| `Set_UV_C(enable)` | UV lamp on/off |
| `Set_UV_IND(brightness)` | UV indicator LED (0-999) |
| `Set_USC(enable)` | Ultrasonic transducer on/off |
| `Set_USC_Freq(period)` | Set USC frequency (ARR value) |
| `Update_USC(current)` | Current-feedback control with hysteresis |
| `Set_Charge_Enable(enable)` | Enable/disable battery charging |
| `Set_Hall_Power(enable)` | Power Hall sensor |
| `Read_Button()`, `Read_Hall()`, `Read_VUSB()` | Input readings |
| `Standby_Mode()` | Enter low-power standby |

**USC Control Logic:**
- Hysteresis: High threshold 20mA, Low threshold 8mA
- Prevents oscillation by using state-based switching
- Automatically disables USC if overcurrent detected

---

## Development Workflow

### Prerequisites

1. **STM32CubeIDE** (or compatible ARM GCC toolchain)
2. **STM32CubeMX** (for hardware configuration)
3. **STM32CubeProgrammer** (for flashing)
4. **ST-Link/V2 debugger** (SWD interface)
5. **Git** with submodule support

### Initial Setup

```bash
# Clone repository
git clone <repository-url>
cd clnee_file

# Initialize ACIO submodule
git submodule init
git submodule update
```

### Building the Project

**Using STM32CubeIDE:**
1. Import project: File → Import → Existing Projects into Workspace
2. Select `clnee_file` directory
3. Build: Project → Build All (Ctrl+B)
4. Output: `Debug/Ecoit-USCUV-G030F6.elf` or `Release/...`

**Command Line (if Makefile exists):**
```bash
make clean
make all
```

### Flashing Firmware

**Method 1: STM32CubeProgrammer GUI**
1. Connect ST-Link to target board (SWDIO, SWCLK, GND, 3.3V)
2. Open STM32CubeProgrammer
3. Connect via SWD
4. Load `uploader/Ecoit-USCUV-G030F6.hex`
5. Program and verify

**Method 2: Production Script (PowerShell)**
```powershell
cd uploader
.\single_auto_lock.ps1 [stlink_index]
```

This script automates:
1. Wait for ST-Link connection
2. Unlock read protection (RDP)
3. Mass erase flash
4. Program HEX file
5. Lock with RDP level 1 (0xBB) for code protection
6. Beep on completion, repeat for next device

**Note:** RDP Level 1 prevents flash readback but allows debugging. Use carefully in production.

---

## Key Constants and Configuration

```c
// PWM frequency for USC
#define PRELOAD_VALUE 400  // Base ARR for ~40kHz

// USC cost limit (5 minutes)
#define USC_COST (5 * 60 * 1000)  // 5 minutes in milliseconds

// Update_USC thresholds
const float th_h = 0.020;  // 20mA high threshold
const float th_l = 0.008;  // 8mA low threshold

// NTC temperature conversion
#define NTC_TO_TEMP(x) (9.72763 * (3.1022 - x))

// Battery voltage limits
#define LOW_BATTERY_THRESHOLD 3.5V  // Task_Cleaner exits below this

// Power management
#define IDLE_TIMEOUT 10000  // 10 seconds to standby
```

---

## AI Assistant Guidelines

### When Modifying Code

1. **Preserve STM32CubeMX Sections**
   - NEVER modify code between `/* USER CODE BEGIN [tag] */` and `/* USER CODE END [tag] */` unless explicitly asked
   - Changes outside these blocks will be overwritten by STM32CubeMX regeneration
   - If you need to change peripheral configuration, recommend updating the `.ioc` file in STM32CubeMX

2. **Follow Existing Code Style**
   - Use `snake_case` for functions and variables
   - Use `SCREAMING_SNAKE_CASE` for macros and constants
   - Use `typedef enum` with `TASK_STATE_*` prefix for state machines
   - Keep HAL driver calls (e.g., `HAL_GPIO_WritePin`, `HAL_TIM_PWM_Start`)

3. **State Machine Modifications**
   - When adding states, update the enum in corresponding `.h` file
   - Follow pattern: STATE_ENTRY → STATE → next transition
   - Always consider safety exits (battery low, overheating, user abort)

4. **Hardware Changes**
   - Update both GPIO defines in `main.h` and usage in code
   - Consider whether change requires `.ioc` regeneration
   - Document pin changes in this file

5. **Testing Considerations**
   - This is safety-critical code (UV exposure, battery charging)
   - Always test edge cases: low battery, overheating, lid open during operation
   - Verify ADC calibration after changes to voltage readings
   - Test power consumption in standby mode

### When Adding Features

1. **New Task/State Machine**
   ```c
   // In task.h
   typedef enum {
       TASK_NEWFEATURE_INIT,
       TASK_NEWFEATURE_IDLE,
       TASK_NEWFEATURE_ACTIVE
   } TASK_STATE_NEWFEATURE;

   void Task_NewFeature();

   // In task.c
   TASK_STATE_NEWFEATURE s_new = TASK_NEWFEATURE_INIT;
   void Task_NewFeature() { /* implementation */ }

   // In main.c, Tick_Update()
   Task_NewFeature();  // Add to update loop
   ```

2. **New BSP Function**
   - Declare in `bsp.h`
   - Implement in `bsp.c`
   - Use existing HAL patterns
   - Abstract hardware details from application logic

3. **New ADC Channel**
   - Update `.ioc` in STM32CubeMX
   - Regenerate code
   - Add index to ADC_VAL_IDX defines in `bsp.h`
   - Update DMA buffer size in `main.c`
   - Update conversion callback

### Debugging Tips

1. **LED Indicators for Debugging**
   - Status LED (PA6): Can be used for heartbeat or error codes
   - Charge LED (PB9): Can indicate debug states
   - UV indicator (PB5): Available for signaling

2. **Common Issues**
   - **Device not waking from standby:** Check wakeup pin configuration
   - **ADC readings incorrect:** Verify Vref calibration, check divider ratios
   - **USC not starting:** Check hall_state, vusb_state, and usc_cost counter
   - **Timers not working:** Verify clock configuration, check MOE bit for TIM1

3. **Watchdog**
   - Currently not enabled
   - Consider adding IWDG for production robustness

4. **Debug Interface**
   - SWD available on PA13/PA14
   - No printf/SWV configured (could add if needed)
   - Use breakpoints and watch variables

### Build Optimization

**Current Settings:**
- Compiler: GCC
- Optimization: Level 6 (ProjectManager.CompilerOptimize=6 in .ioc)
- This is likely `-O3` or `-Ofast`

**Memory Usage:**
- Heap: 0x200 (512 bytes)
- Stack: 0x400 (1024 bytes)
- Flash: 32 KB total
- RAM: 8 KB total

**If running low on memory:**
- Reduce ADC DMA buffer if less channels needed
- Optimize state machine variable sizes
- Consider moving constants to flash with `const`

---

## Git Workflow

### Branch Strategy
- **Main branch:** `main` (stable releases)
- **Development:** Feature branches with descriptive names
- Current branch: `claude/claude-md-mj9vx040wuags57b-WTVNp`

### Commit Message Style
Based on git history:
- Descriptive, imperative mood
- Examples: "STANDBY CHRG_CTL Pull-up", "vdd calculation", "hw0.0.1 functional"
- Include version tags for releases: "v0.4.0"

### Submodule Management
```bash
# Update ACIO library
cd ACIO
git pull origin main
cd ..
git add ACIO
git commit -m "Update ACIO library"

# Clone with submodules
git clone --recurse-submodules <repo-url>
```

---

## Production Checklist

Before releasing firmware:

- [ ] All features tested on hardware
- [ ] Battery charging tested at various SOC levels
- [ ] UV safety: Verified lid detection prevents exposure
- [ ] Temperature limits tested with NTC
- [ ] Standby mode current consumption verified (<10 µA)
- [ ] RDP protection enabled (0xBB) for code security
- [ ] LED indicators working correctly in all states
- [ ] Button gestures (short/long press) working
- [ ] Frequency scanning optimized for USC efficiency
- [ ] Updated `uploader/Ecoit-USCUV-G030F6.hex` with latest build
- [ ] Version number incremented in git tag
- [ ] CHANGELOG.md updated (if exists)

---

## Safety Notes

**UV-C Exposure:**
- UV lamp MUST NOT operate with lid open
- Hall sensor provides hardware interlock
- Double-check `Task_Cleaner` UV_EN control logic
- Consider adding redundant safety checks

**Battery Charging:**
- CHRG_CTRL open-drain with pull-up for safety
- Charge disabled during high-current USC operation
- Monitor NTC for over-temperature protection
- Low battery cutoff at 3.5V

**Ultrasonic Current:**
- Hysteresis control prevents damage
- Current sensing with automatic shutoff
- Frequency scanning prevents resonance damage

---

## Troubleshooting Guide

| Symptom | Possible Cause | Solution |
|---------|---------------|----------|
| Device won't power on | Battery depleted | Charge via USB |
| UV lamp doesn't turn on | Hall sensor not detecting closed lid | Check H_SENSE pin, verify Hall sensor power |
| USC doesn't start | Insufficient battery or USB not connected | Check vusb_state and battery voltage >3.5V |
| Device stuck in standby | Wakeup pins not configured | Verify PWR_WAKEUP_PIN1/4 setup in `Standby_Mode()` |
| LEDs not working | Timer not started or wrong channel | Check TIM3/TIM17 initialization in `main.c` |
| ADC values wrong | Calibration not run or wrong Vref | Call `HAL_ADCEx_Calibration_Start()` on init |
| Frequency scanning not working | TIM14 not started | Verify `HAL_TIM_Base_Start_IT(&htim14)` called |
| Charge LED not animating | Task_Charger states wrong | Debug charger_state and vusb_state readings |

---

## References

- [STM32G030F6 Datasheet](https://www.st.com/resource/en/datasheet/stm32g030f6.pdf)
- [STM32G0 HAL User Manual](https://www.st.com/resource/en/user_manual/um2319-stm32g0-hal-and-lowlayer-drivers-stmicroelectronics.pdf)
- [STM32CubeMX User Guide](https://www.st.com/resource/en/user_manual/um1718-stm32cubemx-for-stm32-configuration-and-initialization-c-code-generation-stmicroelectronics.pdf)
- [ACIO Library](https://github.com/factoryal/ACIO.git)

---

## Contact and Maintenance

**Last Updated:** 2025-12-17
**Firmware Version:** v0.4.0
**Hardware Revision:** hw0.0.1

For questions or contributions, follow standard git pull request workflow on the repository.

---

## Changelog

### v0.4.0 (2024-xx-xx)
- STANDBY mode with CHRG_CTL pull-up configuration
- VDD calculation improvements
- Hardware v0.0.1 functional validation

### v0.3.0 (Earlier)
- Hardware v0.0.0 initial functional firmware
- ACIO submodule integration
- Initial BSP and task implementation

---

**End of Documentation**
