#pragma once

/* RC contract. Impl rc_ibus.c owns USART3 (SDD 6.4). */
#include <stdbool.h>

#include "common/fc_types.h"

bool rc_init(void);
void rc_poll(void);
bool rc_get_latest(rc_frame_t *out);
