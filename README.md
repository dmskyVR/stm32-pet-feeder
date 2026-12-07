# STM32 Automatic Pet Feeder

I wanted to start working on something a little more involved than the smaller projects I've done so far with my embedded learning.

The goal is to build an automatic pet feeder using my STM32 NUCLEO-C031C6. I want it to dispense food at scheduled times, measure how much food has been dispensed using a load cell, and detect when something goes wrong, like a jam or an empty container.

I'm writing the firmware in C using CMSIS and working directly with the STM32 registers rather than relying on HAL. I do, however, plan to use HAL later.

## Current Progress

I've finished the basic firmware infrastructure, reorganized the project into separate modules, and started implementing more of the actual functionality of the feeder.

### Currently implemented:
- Bare-metal STM32 firmware using CMSIS (no HAL or RTOS)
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
- Python script (`scripts/sync_time.py`) for synchronizing the RTC with my computer's time over UART
- HX711 driver and periodic polling for reading raw load cell measurements (not yet hardware-tested)
- Automatic scheduled feeding using the DS3231 RTC
- Duplicate scheduled feeding prevention within the same minute, including schedule changes
- Runtime configuration of the feeding time and target weight over UART
- Manual feeding through both the USER button and UART
- Rejection of additional feeding requests while the feeder is busy
- Modular application architecture with separate command, feeder, scheduler, and scale modules
- Private module state with public getter and setter functions
- Separate directories for application logic, peripheral drivers, headers, board support, startup code, linker scripts, and build artifacts
- Makefile-based build using the ARM GNU Toolchain

Currently, pressing the USER button on the STM32 triggers the servo to open, hold for five seconds, and close. This is handled through a simple state machine rather than blocking delays, so the rest of the application can continue running.

I've also connected the DS3231 RTC over I²C. The STM32 reads the current time every second and prints it over UART. I wrote a small Python script using pyserial to synchronize the RTC with my computer's current time, since the module doesn't currently have a backup battery installed.

I've implemented automatic feeding using the DS3231 RTC. The feeding time can be configured over UART without having to recompile and flash the firmware. The scheduler keeps track of when the last scheduled feeding occurred so that the feeder doesn't repeatedly dispense food throughout the scheduled minute.

I spent some time reorganizing the project and breaking up `main.c` into separate application modules. This brought `main.c` down from nearly 200 lines to around 30 and made adding additional functionality considerably easier. Each module is responsible for managing its own state, and the physical button, scheduler, and UART command handler all use the same interface to request feeding.

### Currently supported UART commands

| Command | Description |
|---|---|
| `TIME:HH:MM:SS` | Set the current RTC time |
| `SCHEDULE:HH:MM` | Configure the daily feeding time |
| `FEED` | Request manual feeding |
| `HELP` | Display available commands |
| `STATUS` | Display the feeding schedule, feeder state, and target weight |
| `WEIGHT:<grams>` | Configure the target weight (5–100 grams) |

The HX711 driver and its application-level polling logic have been implemented, but I'm still waiting to solder and connect the hardware. The target weight can currently be configured and retrieved, but feeding is still based on time rather than weight.

The newly added application functionality still needs to be tested on hardware.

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

## Hardware

- STM32 NUCLEO-C031C6
- Servo motor
- HX711 amplifier and load cell
- DS3231 RTC module
- External 5V power supply for the servo
- Breadboard and jumper wires

## Debugging & Lessons Learned

I've spent most of the past year and a half studying security, particularly binary exploitation and vulnerability research. As a result, I've gotten pretty used to writing defensively. Check return values, validate inputs, don't trust data, etc.

While working on the DS3231, I started getting intermittent I²C failures. I spent some time in GDB inspecting registers, tracking down where transactions were failing, and eventually noticed that the STOP flag wasn't always being cleared before a new transaction. I made some changes to handle that, which improved things, although I still have some reliability testing to do.

Later, I started getting `RTC:Read failed` over and over again. I assumed I'd broken I²C.

I spent a while setting breakpoints in the I²C driver, but none of them were hitting. Eventually, I moved into the DS3231 driver and realized the I²C reads were actually succeeding. My validation checks were rejecting the returned time because the hours register contained `0x40`, which represents an invalid hour in 12-hour mode.

Turns out I unplugged the RTC earlier. Since I removed its backup battery, it had lost its valid time configuration.

So I spent all that time debugging a communication problem that wasn't actually a communication problem.

The defensive checks were doing exactly what they were supposed to do. The actual issue was that I used the same `RTC:Read failed` message for both communication failures and invalid time data.

Lesson learned: better error reporting, and maybe check whether I unplugged something before spending the whole day in GDB.

I also plan to add checks for the DS3231's oscillator-stop flag so the feeder won't rely on an invalid clock after losing power.

### Modularizing the application

As I started adding more functionality, `main.c` was becoming increasingly difficult to work with. I decided to reorganize the repository and separate the application into individual modules before continuing.

This ended up making a much bigger difference than I expected. When I implemented scheduled feeding, I only had to modify the scheduler. I didn't have to touch `main.c`, the servo state machine, or any of the peripheral drivers. The same thing happened when I added manual feeding over UART.

It was a good practical example of why separating responsibilities and designing proper interfaces matters, rather than just something I've read about.

## Third-Party Code

This project uses STMicroelectronics' CMSIS device headers, startup assembly, system initialization code, and linker configuration.

The original STMicroelectronics copyright notices have been preserved. The UART driver, board support code, and application logic are my own work.

## Status

Work in progress.
