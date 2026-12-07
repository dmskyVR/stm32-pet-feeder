## Current Progress

I've finished the basic firmware infrastructure, reorganized the project into separate modules, and started implementing more of the actual functionality of the feeder.

### Currently implemented:
- Bare-metal STM32 firmware using CMSIS (no HAL)
- USART2 communication at 115200 baud
- Polling-based UART transmission and reception with error handling
- UART command parsing with input validation and buffer overflow protection
- Signed 32-bit integer to ASCII conversion without standard library formatting functions
- Variable-length ASCII to integer conversion
- SysTick interrupts for millisecond timing
- Non-blocking state machine for controlling the servo
- GPIO external interrupts (EXTI) for button input
- TIM3 PWM generation for servo control
- I²C communication with the DS3231 real-time clock
- DS3231 time reading/writing with BCD conversion
- Python script (sync_time.py) for synchronizing the RTC with my computer's time over UART
- HX711 driver and periodic polling for reading raw load cell measurements (not yet hardware-tested)
- Automatic scheduled feeding using the DS3231 RTC
- Duplicate scheduled feeding prevention, including schedule changes within the same minute
- Runtime configuration of feeding times and target weight over UART
- Manual feeding through both the USER button and UART
- Rejection of additional feeding requests while the feeder is busy
- Modular application architecture with separate command, feeder, scheduler, and scale modules
- Private module state with public getter and setter functions
- Separate directories for application logic, peripheral drivers, headers, board support, startup code, and build artifacts
- Makefile-based build using the ARM GNU Toolchain

Currently, pressing the USER button on the STM32 triggers the servo to open, hold for five seconds, and close. This is handled through a simple state machine rather than blocking delays, so the rest of the application can continue running.

I've also implemented automatic feeding using the DS3231 RTC. The feeding time can be configured over UART without having to recompile and flash the firmware. The scheduler keeps track of when the last scheduled feeding occurred so that the feeder doesn't repeatedly dispense food throughout the scheduled minute.

I spent some time reorganizing the project and breaking up main.c into separate application modules. This brought main.c down from nearly 200 lines to around 30 and made adding additional functionality considerably easier. Each module is responsible for managing its own state, and the physical button, scheduler, and UART command handler all use the same interface to request feeding.

### Currently supported UART commands

| Command | Description |
|---|---|
| `TIME:HH:MM:SS` | Set the current RTC time |
| `SCHEDULE:HH:MM` | Configure the daily feeding time |
| `FEED` | Request manual feeding |
| `HELP` | Display available commands |
| `STATUS` | Display the feeding schedule, feeder state, and target weight |
| `WEIGHT:<grams>` | Configure the target weight (5–100 grams) |

I've also connected the DS3231 RTC over I²C. The STM32 reads the current time every second and prints it over UART. I wrote a small Python script using pyserial to synchronize the RTC with my computer's current time, since the module doesn't currently have a backup battery installed.

The HX711 driver and its application-level polling logic have been implemented, but I'm still waiting to solder and connect the hardware. The target weight can currently be configured and retrieved, but feeding is still based on time rather than weight.

The newly added application functionality compiles successfully but still needs to be tested on hardware.

### Planned Features
- HX711 load cell integration and hardware testing
- Load cell tare and calibration
- Weight measurement filtering
- Portion control based on measured bowl weight
- Multiple configurable daily feeding schedules
- Ability to enable and disable individual feeding schedules
- Emergency stop command
- Configurable UART telemetry
- Button debouncing
- Persistent configuration using the STM32's internal flash memory
- Saving and restoring feeding schedules and target weight across power cycles
- Jam detection and error handling
- Empty-container detection
- Sensor failure detection and maximum dispensing time protection
- Independent watchdog for firmware fault recovery
- Reset cause detection
- RTC validity checks after power loss
- Host-side unit testing of application logic
- Physical assembly of the dispensing mechanism

My plan is still to implement and test each component individually before putting everything together.
