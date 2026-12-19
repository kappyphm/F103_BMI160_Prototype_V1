#pragma once

/*
 * rc.h — hợp đồng bộ thu chung (SDD §6.4, REQ-002, TK-03).
 * Triển khai hiện tại: rc_ibus.c (sở hữu USART3). Thêm giao thức mới
 * (SBUS/ELRS) chỉ thêm file triển khai, biên dịch một file tại một thời điểm.
 */
#include <stdbool.h>

#include "common/fc_types.h"

bool rc_init(void);
void rc_poll(void); /* rút vòng đệm, parse khi đủ frame */
bool rc_get_latest(rc_frame_t *out); /* sao chép frame hợp lệ gần nhất */
