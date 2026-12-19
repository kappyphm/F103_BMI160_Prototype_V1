# Quy ước dự án cho AI và người sửa tài liệu — FC-FW-SRS-001

File này là cấu hình hướng dẫn làm việc của dự án (cho AI coding assistant
và người sửa tài liệu). Đây **không** phải nội dung đặc tả sản phẩm: các quy
tắc dưới đây không được chép vào thân tài liệu SRS trong `docs/requirement/`.

## 1. Ngôn ngữ chuẩn mực

- Mọi phát biểu chuẩn mực trong SRS dùng cấu trúc "Firmware phải …"
  ("shall"); đoạn nào không có từ "phải" là thông tin nền, không phải yêu cầu.
- Giá trị mặc định của tham số chỉ nằm ở Phụ lục B
  (`docs/requirement/v1.0.0/APPENDIX-B_PARAMETER_DEFAULTS.md`), không nằm trong
  thân yêu cầu.
- Văn xuôi bằng tiếng Việt; mã định danh và tên define bằng ASCII/tiếng Anh.
- Thuật ngữ tiếng Anh để trong ngoặc ở lần dùng đầu; một khái niệm dùng một
  thuật ngữ tiếng Việt chuẩn duy nhất theo Phụ lục C
  (`docs/requirement/v1.0.0/APPENDIX-C_TERMINOLOGY_GLOSSARY.md`).

## 2. Hệ thống định danh

- Tiền tố: `DEC` = quyết định thiết kế, `HW` = ràng buộc phần cứng,
  `REQ` = yêu cầu, `VER` = tiêu chí/phương pháp kiểm chứng.
- Định dạng: tiền tố + số thập phân chèn đệm 0 (`DEC-NN`, `HW-NN`,
  `REQ-NNN`, `VER-NN`).
- Mã ổn định, duy nhất, không tái sử dụng số đã cấp. Thêm nội dung mới thì
  cấp số tiếp theo; không đánh lại số khi sắp xếp lại tài liệu.
- Khi thêm/đổi/xóa REQ hay DEC phải cập nhật Phụ lục A
  (`docs/requirement/v1.0.0/APPENDIX-A_TRACEABILITY_MATRIX.md`) trong cùng lần sửa.

## 3. Cách viết yêu cầu

- Mỗi REQ đúng một phát biểu chuẩn mực; tách các mệnh đề gộp nhiều ý thành
  nhiều REQ (VD: hành vi, ngưỡng cấu hình được, và chống kích hoạt giả là
  ba REQ riêng).
- Phần lý do/nền tảng tách khỏi phát biểu chuẩn mực.
- Yêu cầu phải kiểm chứng được: gắn ngưỡng đo được hoặc ghi rõ giá trị là
  define (giá trị mặc định tra Phụ lục B). Không dùng tính từ mơ hồ không
  đo được ("mượt", "ổn định") nếu không kèm tiêu chí kiểm chứng.
- Không để câu đuôi hoãn việc ("thuộc bước thiết kế", "chốt ở thiết kế")
  trong thân REQ; chi tiết số học chờ thiết kế chỉ thể hiện qua cột trạng
  thái của Phụ lục B.
- Tham chiếu chéo bằng mã (`REQ-…`, `DEC-…`, `HW-…`), không tham chiếu bằng
  "mục trên/mục dưới".

## 4. Phương pháp kiểm chứng

Các chữ dùng trong cột kiểm chứng của bảng REQ/VER khi soạn thảo nội bộ:

- **T** — kiểm thử có đo (test)
- **D** — biểu diễn vận hành (demo)
- **A** — phân tích (analysis)
- **I** — kiểm tra tài liệu/mã (inspection)

Trong thân SRS đã phát hành, viết chữ đầy đủ thay cho mã một chữ cái để
bảng tự đọc hiểu mà không cần chú thích.

## 5. Bố cục thư mục tài liệu

- Mỗi phiên bản nằm trong thư mục riêng `docs/requirement/v<X.Y.Z>/`, chứa
  file chính `FIRMWARE_REQUIREMENTS_V<X.Y.Z>.md` và đầy đủ phụ lục của
  phiên bản đó. Hiện hành: `docs/requirement/v1.0.0/`.
- Phụ lục tách file riêng trong thư mục của phiên bản: A truy vết, B tham
  số mặc định, C thuật ngữ, D lộ trình (thông tin, không phải yêu cầu).
- File này (`AGENTS.md`) ở thư mục gốc chứa mọi quy tắc biên soạn/guideline;
  không chép guideline vào SRS hay phụ lục.

## 6. Phiên bản và lịch sử thay đổi

- Mỗi phiên bản phát hành trong thư mục riêng
  `docs/requirement/v<X.Y.Z>/` gồm file chính kèm hậu tố
  `V<X.Y.Z>` và đầy đủ phụ lục A–D của phiên bản đó. Không sửa file của
  phiên bản đã chốt; thay đổi thì phát hành phiên bản mới.
- Bảng phiên bản nằm ở đầu file chính của từng thư mục phiên bản, ghi mọi
  phiên bản tính đến thời điểm đó; phát hành phiên bản mới thì thêm đúng
  một dòng. ID `DEC/REQ/HW/VER` không đổi giữa các phiên bản.

## 7. Thuật ngữ, đơn vị, định dạng

- Thuật ngữ chuẩn và nguồn định nghĩa: Phụ lục C. Thuật ngữ hệ thống/phần
  mềm theo ISO/IEC/IEEE 24765; thuật ngữ hàng không theo FAA Pilot's
  Handbook; thuật ngữ cảm biến theo datasheet nhà sản xuất.
- Chuẩn cấu trúc SRS (bố cục, thuộc tính yêu cầu, truy vết) theo hướng
  ISO/IEC/IEEE 29148 ở mức lite.
- Đơn vị: µs, ms, °; dải số viết dạng "a–b". Bảng Markdown có dòng tiêu đề;
  đơn vị đặt trong tiêu đề cột khi áp dụng.
- Từ viết tắt (RC, TX, RX, ESC, PID, IMU, PWM, SPI, LED, SWD…) phải được
  định nghĩa trong Phụ lục C trước khi dùng.

## 8. Workflow phát triển code, git và nghiệm thu bench

Quy tắc mục này áp dụng cho mã nguồn firmware (`src/`, `test/`), tách khỏi
quy tắc biên soạn SRS ở các mục trên; không chép mục này vào thân SRS.

### 8.1 Git (local, không remote)

- Repo dùng **git local, không remote**; không tự thêm remote hay push khi
  chưa được yêu cầu rõ.
- Nhánh `main` luôn ở trạng thái đã nghiệm thu trên bench thật và phải
  build/nạp được. Mọi phát triển mới tách nhánh ngắn từ `main`:
  `feat/<module>-<việc-ngắn>` (vd `feat/clock-led`, `feat/servo-s1-pwm`),
  sửa lỗi trên nhánh hạng mục đang mở dùng tiền tố `fix(<module>): …`
  cho commit tương ứng.
- Commit theo mẫu `<type>(<module>): <mô tả ngắn>` (type: `feat`, `fix`,
  `docs`, `chore`, `test`), kèm mã `REQ-…`/`VER-…` liên quan trong thân
  commit khi áp dụng.
- Một hạng mục = một nhánh = tối đa một lần merge vào `main` bằng merge
  commit. Không dùng nhánh tích hợp dài hạn; không nhân tiện làm nhiều
  hạng mục trong một nhánh.

### 8.2 Phát triển từng hạng mục nhỏ, không dựng toàn hệ thống

- Không xây dựng toàn bộ hệ thống một lần. Mỗi hạng mục phải có phạm vi
  hẹp, tự đứng được (build + nạp + quan sát được trên bench với linh kiện
  hiện có) trước khi xét hạng mục kế tiếp.
- Thứ tự hạng mục nền trước mắt: base cấu trúc → clock/LED/timebase →
  servo S1 → motor M2 → BMI160 SPI → iBus USART3 → các module `flight/`
  theo đúng thứ tự ưu tiên module ở SDD §11 khi được mở.
- Kiến trúc module, hợp đồng dữ liệu và quy ước mã nguồn tuân theo
  FC-FW-SDD-001 (mục 3–5): `flight/` không chạm thanh ghi, driver sở hữu
  trọn ngoại vi của mình, tham số bay tập trung ở `src/config/fc_config.h`.

### 8.3 Cổng nghiệm thu bench (bắt buộc trước merge)

- Hạng mục **chỉ được nghiệm thu khi đã test thực tế trên phần cứng thật**
  và đạt tiêu chí ghi trong hồ sơ bằng chứng ở `docs/bench/`
  (`docs/bench/README.md` mô tả quy ước; `docs/bench/BENCH_TEMPLATE.md`
  là mẫu). Build thành công trên máy tính **không** thay thế bench test.
- Không merge vào `main` khi hồ sơ bench chưa có hoặc kết luận là
  "Chưa đạt". Chưa đạt thì giữ nhánh, sửa và test lại, cập nhật chính
  hồ sơ đó (ghi rõ commit đã nạp tại lần test đạt).
- Hồ sơ bench phải ghi: commit hash đã nạp, dây nối/linh kiện thực tế
  (servo vào S1, ESC+motor vào M2…), nguồn cấp, các bước test, kết quả
  quan sát, và trạng thái an toàn khi test motor (**tháo cánh quạt**).
- Mỗi lần test motor/servo phải bảo đảm servo/ESC và board chung GND và
  không cấp đồng thời nhiều nguồn 5 V vào board (HW-10); nguồn 5 V riêng
  cho servo/ESC được phép, không nuôi chúng qua ổn áp 3.3V của board.
- Nạp và debug firmware trong giai đoạn hiện tại bằng ST-Link qua SWD
  (`upload_protocol`/`debug_tool` = `stlink` trong `platformio.ini`).

### 8.4 Quy tắc comment trong mã nguồn

- Không comment tràn lan và không cần comment đủ mọi hàm/đoạn. Chỉ comment
  ở chỗ thực sự cần giải thích hoặc cần note (ràng buộc phần cứng không
  thấy được từ mã, đơn vị/lý do chọn hằng số, ngoại lệ an toàn…); chỗ mã
  đã tự nói rõ thì không comment.
- `TODO` chỉ ghi ngắn việc còn lại phải làm, không diễn giải dài dòng và
  không gắn chặt vào mô tả hàm như một spec thay thế.
- Nếu có comment thì viết bằng **tiếng Anh, ngắn gọn, xúc tích**: một ý
  một dòng, không diễn giải vòng vo, không comment kiểu chắp vá kể lại
  từng bước mã. Tên hàm/biến và mã nguồn đã dùng tiếng Anh (SDD §5) thì
  comment cũng dùng tiếng Anh để đồng nhất.
