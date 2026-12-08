# Engine Sound Simulator (STM32F407 Discovery, Keil RTX5)

Tilt the board to drive a virtual car. Tilt forward for throttle, back for brake, press
the blue button to upshift (or tilt back and press to downshift). You hear a synthesized
engine through the headphone jack, and the four user LEDs act as shift lights.

<!-- TODO: add a photo or short video of the demo -->

## Build and flash

<!-- TODO: Keil version, packs (STM32F4xx_DFP, CMSIS + RTX5), how to open MDK-ARM/Engine_Sim.uvprojx,
     how to flash, what to plug in -->

## Controls

| Input | Action |
|---|---|
| Tilt forward | Throttle |
| Tilt back | Brake / engine braking |
| Blue button (B1) | Upshift (downshift if tilted back) |
| LEDs green / orange / red / blue | RPM; blue = shift now; all flash = rev limiter |

## Architecture

<!-- TODO: paste or draw the task / ISR / queue / mutex diagram -->

| Task | Priority | Wakes on | Job |
|---|---|---|---|
| audio | Realtime | DMA half/complete flag | refill the free half of the buffer |
| sensor | Above normal | 10 ms timer flag | read accelerometer, filter, publish throttle/brake |
| physics | Normal | event queue | engine model, shifting |
| led | Below normal | flag from physics | shift lights |

## Feature map

| Feature | Where | Why it is load-bearing |
|---|---|---|
| Multithreading | `App/app_rtos.c` | TODO |
| Interrupts (B1 EXTI0, audio DMA) | `App/hooks.c`, `Hardware/audio_out.c` | TODO |
| Signaling (thread flags, event queue) | TODO | TODO |
| Mutex (engine state) | `App/engine_state.c` | TODO |
| Software timers (tick, shift cut) | `App/app_rtos.c` | TODO |
| Accelerometer (LIS3DSH, SPI1) | `Hardware/lis3dsh.c` | TODO |
| Audio out (CS43L22, I2S3) | `Hardware/audio_out.c` | TODO |
| User button | `App/hooks.c` | TODO |
| FPU | `App/synth.c`, `App/physics_task.c` | TODO |

## Measured numbers

<!-- TODO: stack high-water marks per task, synth time per buffer vs 5.33 ms budget -->

## What I would improve with another week

<!-- TODO -->
