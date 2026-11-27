#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>
#include <stdint.h>
#include "params.h"

/* ============================================================
 * storage.h — Penyimpanan Params_t & kalibrasi ke Flash Sektor 7
 * Alamat: 0x08060000UL (128 KB, aman di STM32F411CEU6 512 KB).
 * Panggil Storage_Save() hanya saat motor STOP/IDLE.
 * ============================================================ */

bool Storage_Load(Params_t *p);
bool Storage_Save(Params_t *p);

#endif /* STORAGE_H */
