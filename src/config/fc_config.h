#pragma once

/*
 * fc_config.h — mọi tham số bay do người dùng chỉnh (REQ-063, SDD §8.1).
 * Đổi tham số không sửa logic. Giá trị mặc định theo Phụ lục B của
 * FC-FW-SRS-001 và bảng chốt ở SDD §8.2; bổ sung theo từng hạng mục
 * trên branch riêng, không thêm dồn một lần ở giai đoạn base.
 */

/* Nhịp vòng lặp điều khiển cố định 400 Hz (SDD §2.3, TK-01). */
#define LOOP_PERIOD_US 2500u
