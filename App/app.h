#ifndef APP_H
#define APP_H

#include <stdint.h>
#include <stdbool.h>
#include "cmsis_os2.h"

/* ------------------------------------------------------------------ */
/* Build options                                                       */
/* ------------------------------------------------------------------ */

/* 0 = no audio (first bring-up: LEDs + tilt + button only).
 * 1 = enable the audio task. Needs the ST audio BSP files in the project
 *     (see FIRST_RUN.md, "Turning audio on"). */
#define ENABLE_AUDIO            1

/* 0 = shift lights (the real thing).
 * 1 = tilt/button debug view for bring-up:
 *       green = tilting forward, red = tilting back,
 *       orange = shift cut active (button works), blue = rev limiter. */
#define LED_MODE                1

/* Flip to -1.0f if tilting forward gives brake instead of throttle. */
#define TILT_SIGN               (1.0f)

/* ------------------------------------------------------------------ */
/* Tunables                                                            */
/* ------------------------------------------------------------------ */
#define PHYSICS_TICK_MS         10U     /* sensor sample + physics step period      */
#define SHIFT_CUT_MS            200U    /* throttle cut while "changing gear"       */
#define BUTTON_DEBOUNCE_MS      50U
#define EVT_QUEUE_DEPTH         16U     /* TODO: justify this number (interview!)   */

#define AUDIO_SAMPLE_RATE       48000U
#define AUDIO_FRAMES_PER_HALF   256U    /* 256 / 48000 = 5.33 ms deadline per half  */

#define ENGINE_IDLE_RPM         800.0f
#define ENGINE_REDLINE_RPM      7000.0f
#define ENGINE_LIMITER_RPM      7200.0f
#define NUM_GEARS               5U

/* ------------------------------------------------------------------ */
/* Thread flags. Each flag is private to the thread that waits on it,  */
/* so the same bit can be reused by different threads.                 */
/* ------------------------------------------------------------------ */
#define FLAG_SAMPLE             0x01U   /* tick timer -> sensor task  */
#define FLAG_LED_UPDATE         0x01U   /* physics    -> LED task     */
#define FLAG_DMA_HALF           0x01U   /* DMA ISR    -> audio task   */
#define FLAG_DMA_FULL           0x02U   /* DMA ISR    -> audio task   */

/* ------------------------------------------------------------------ */
/* Events carried by the queue into the physics task                   */
/* ------------------------------------------------------------------ */
typedef enum {
    EVT_TICK = 0,       /* from the periodic tick timer   */
    EVT_BUTTON,         /* from the B1 EXTI0 interrupt    */
    EVT_SHIFT_DONE      /* from the one-shot shift timer  */
} evt_type_t;

typedef struct {
    evt_type_t type;
    uint32_t   timestamp_ms;    /* kernel ticks; 1 tick = 1 ms with OS_TICK_FREQ = 1000 */
} app_evt_t;

/* ------------------------------------------------------------------ */
/* Fatal error codes, shown as a steady binary pattern on the LEDs:    */
/*   green = 1, orange = 2, red = 4, blue = 8                          */
/* ------------------------------------------------------------------ */
typedef enum {
    FATAL_NONE          = 0,
    FATAL_RTOS_CREATE   = 1,    /* green          : an RTOS object failed to create     */
    FATAL_ACCEL         = 2,    /* orange         : accelerometer init failed            */
    FATAL_AUDIO         = 3,    /* green + orange : audio start failed                   */
    FATAL_MUTEX         = 4     /* red            : mutex creation failed                */
} fatal_code_t;

/* ------------------------------------------------------------------ */
/* RTOS objects (created in app_rtos.c)                                */
/* ------------------------------------------------------------------ */
extern osMessageQueueId_t g_evtQueue;
extern osThreadId_t       g_sensorTid;
extern osThreadId_t       g_physicsTid;
extern osThreadId_t       g_audioTid;
extern osThreadId_t       g_ledTid;
extern osTimerId_t        g_tickTimer;
extern osTimerId_t        g_shiftTimer;

void app_init(void);                    /* call between osKernelInitialize() and osKernelStart() */
void app_fatal(fatal_code_t code);      /* unrecoverable error: stop and show the code on LEDs   */
void button_irq_enable(void);           /* enable the B1 interrupt once the RTOS is running      */

/* Thread entry points */
void sensor_task (void *arg);
void physics_task(void *arg);
void audio_task  (void *arg);
void led_task    (void *arg);

#endif /* APP_H */
