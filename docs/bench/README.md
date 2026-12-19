# Bằng chứng bench (bench evidence)

Thư mục này chứa hồ sơ test thực tế trên phần cứng cho từng hạng mục,
theo `BENCH_TEMPLATE.md` kèm theo. Đây là **cổng nghiệm thu duy nhất**
trước khi merge nhánh hạng mục vào `main` (xem `AGENTS.md` §8):

- Chưa có file bằng chứng đạt trên bench → không merge.
- Kết luận "Chưa đạt" → giữ nhánh, sửa và test lại, cập nhật chính file đó.
- Đặt tên file theo thứ tự thời gian: `NN-ten-hang-muc.md` (NN đệm 0, vd `01-clock-led.md`).
- Ghi commit hash đã build/nạp đúng tại thời điểm test; servo/ESC cắm kênh nào,
  nguồn cấp ra sao, và trạng thái an toàn (tháo cánh quạt khi test motor) phải có trong hồ sơ.
