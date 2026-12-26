/* SPDX-License-Identifier: GPL-2.0-only
 * Which program the overlay runs in, as engine_report.h reads it and engine_ping.h reports it. */
#ifndef UFC6_ENGINE_IDENTITY_H
#define UFC6_ENGINE_IDENTITY_H
#include <stdint.h>
typedef struct {char program[81],version[40],sha256[65];uint64_t bytes;unsigned long built,image;} EngineIdentity;
#endif
