# LaserEscape
A real-time arcade game built on the TI MSPM0G3507 for ECE 319H (Embedded Systems) at UT Austin.
Partner project with Aayush Shah.

Dodge lasers, survive as long as you can. The game runs on bare-metal C with no OS, driven by interrupts and a finite state machine.

Demo

https://www.youtube.com/watch?si=gQQop4-LS_taAKMV&v=hFFWE7XpdWU&feature=youtu.be

Hardware
MCU: TI MSPM0G3507 (Arm Cortex-M0+)
Display: SPI LCD for game graphics
Input: Analog slidepot / joystick read through the ADC
Audio: DAC output for sound effects and music, timed by SysTick interrupts
PCB: Custom 2-layer board designed in KiCad, integrating the joystick, audio circuit, and display connections
How It Works

Game logic. The core game is a finite state machine that handles menus, active gameplay, and game-over states. Sprite positions, collisions, and scoring update on a fixed timer interrupt so gameplay stays consistent regardless of what else the processor is doing.

Input. The joystick's X and Y axes are sampled by the ADC. Readings are converted to player movement each frame.

Audio. Sound effects and background music are stored as sampled waveforms (see sounds.h) and streamed to the DAC inside a SysTick ISR, so audio plays without blocking the game loop.

Graphics. Sprites are drawn to the LCD over SPI, with dirty-rectangle style updates to keep frame times low.

Build and Run
Clone the repo
Open the project in Code Composer Studio (or your preferred TI toolchain)
Build and flash to the MSPM0G3507 LaunchPad
Connect the custom PCB (or breadboard equivalent: joystick to ADC pins, speaker to DAC output, LCD to SPI)
