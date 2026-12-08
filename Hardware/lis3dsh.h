#ifndef LIS3DSH_H
#define LIS3DSH_H

#include <stdint.h>

typedef struct {
    int16_t x;
    int16_t y;
    int16_t z;
} lis3dsh_raw_t;

/* Returns 0 on success, negative if WHO_AM_I is wrong, a register write did not
 * stick, or SPI fails. Call from the sensor task (it sleeps briefly). */
int lis3dsh_init(void);

/* Blocking read of X/Y/Z. Call from the sensor task only (single SPI1 user,
 * so no mutex is needed or wanted). Returns 0 on success. */
int lis3dsh_read_raw(lis3dsh_raw_t *out);

#endif /* LIS3DSH_H */
