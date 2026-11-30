# Bài 2 — Đọc và kiểm tra cảm biến

Họ tên: Nguyễn Bá Anh Công · MSSV: 22110107 · Nhóm: \[ĐIỀN TÊN NHÓM]

## File trong repo này

* sensor\_delay.ino — bản dùng delay()
* sensor\_millis.ino — bản dùng millis()
* data.csv — dữ liệu gốc 56 mẫu (timestamp, raw, converted, unit, valid) + cột filtered (trung bình trượt 5 mẫu)
* chart.png — biểu đồ trước/sau lọc của data.csv
* data\_disconnect.csv — lần chạy có mất cảm biến: 33 mẫu hợp lệ + 3 mẫu `NULL` (valid = 0), cột filtered = NULL
* data\_raw\_delay.csv, data\_raw\_millis.csv — dữ liệu gốc của hai bản lập lịch
* latency\_delay.txt, latency\_millis.txt — log Serial Monitor khi gửi lệnh để đo độ trễ phản hồi

## 4.1 Cấu hình (setup)

Cảm biến: DHT11 (nhiệt độ – độ ẩm), chương trình đọc nhiệt độ. Bộ điều khiển: Arduino UNO (ATmega328) trên mô hình nhà kính của nhóm. Chân nối: **D8** (net `DATA\_RH2`, connector J19 theo sơ đồ KiCad; dây tín hiệu qua R5 22 Ω, R6 3,3 kΩ kéo lên +5 V). Thư viện: DHT sensor library (Adafruit) phiên bản **\[ĐIỀN: xem trong Library Manager]**. Serial 9600 baud.

Chu kỳ đọc: **1 mẫu / 2 giây**. Datasheet DHT11 yêu cầu tối thiểu 1 giây giữa hai lần đọc (tối đa 1 Hz); chọn 2 giây để có biên an toàn gấp đôi so với mức tối thiểu, và phù hợp với khoảng đọc mặc định 2 giây của thư viện Adafruit. 30 mẫu tương ứng khoảng 60 giây liên tục. Dải đo DHT11 là 0–50 °C, sai số ±2 °C; mẫu ngoài dải này được đánh `valid = 0`. Datasheet ghi độ phân giải 1 °C, nhưng module trên mô hình trả về giá trị lẻ 0,1 °C (ví dụ 25,6 °C).

## 4.2 Cách báo lỗi

Khi dây DATA của DHT11 bị rút ra khỏi cảm biến, `dht.readTemperature()` trả về `NaN`; chương trình in `NULL` ở cột giá trị và `valid = 0` (không thay bằng 0). Cách thực hiện: **\[ĐIỀN: mô tả đúng cách đã làm, ví dụ có tắt nguồn trước khi rút dây hay không]**. Log thật từ Serial Monitor (bản millis; toàn bộ lần chạy nằm trong data\_disconnect.csv):

```
66999,NULL,NULL,C,0
```

## 4.3 Bộ lọc đã chọn

Trung bình trượt (moving average), **cửa sổ 5 mẫu**, chỉ tính trên các mẫu hợp lệ; 4 mẫu đầu lấy trung bình phần cửa sổ đang có.

Kết quả trên data.csv (56 mẫu, 110 giây): độ lệch chuẩn giảm từ **0,023 °C** xuống **0,011 °C** (giảm khoảng 54%, không tính 4 mẫu khởi động của bộ lọc). Trong chart.png, ba mẫu rơi xuống 25,5 °C (tại 30 s, 74 s và 80 s) bị làm nhẹ đi: ví dụ mẫu tại 30 s kéo đường lọc xuống 25,58 °C thay vì 25,5 °C, và hai mẫu gần nhau tại 74 s, 80 s kéo đường lọc xuống thấp nhất 25,56 °C.

Hạn chế: bộ lọc kéo ảnh hưởng của một mẫu lệch ra 5 mẫu (10 giây), và với tín hiệu thay đổi đều, đường lọc chậm hơn khoảng (5−1)/2 = 2 mẫu ≈ 4 giây. Trong lần đo này nhiệt độ gần như không đổi (chỉ dao động 0,1 °C), nên độ trễ 4 giây là giá trị lý thuyết chứ chưa được đo trên một lần nhiệt độ thay đổi thật. Ở lần chạy data\_disconnect.csv, dữ liệu hợp lệ luôn bằng 25,6 °C nên bộ lọc không làm thay đổi đường.

## 4.4 Kết quả thí nghiệm lập lịch

||Bản A (delay)|Bản B (millis)|
|-|-|-|
|Chu kỳ đọc trung bình thực tế|2023,2 ms (30 khoảng, từ 2022 đến 2025 ms)|2000,0 ms (55 khoảng, đều 2000 ms)|
|Độ lệch so với 2000 ms|+23,2 ms (1,2%), lệch lớn nhất 25 ms|0 ms|
|Độ trễ phản hồi lệnh Serial|**\[ĐIỀN: từ log chạy lại bản A, trung bình / lớn nhất]**|1 ms ở cả 6 lệnh (trung bình 1 ms, lớn nhất 1 ms; độ phân giải millis là 1 ms)|

Bản A lệch chu kỳ +23 ms vì mỗi vòng mất thêm thời gian đọc DHT11 trước khi chờ `delay(2000)`, và độ lệch này cộng dồn theo thời gian. Bản B dùng `nextSample += 2000` nên giữ đúng 2000 ms. Ở phiên đo sơ bộ bản A (latency\_delay.txt), mọi dòng `>> RESP` đều xuất hiện đúng lúc `delay()` kết thúc (ví dụ `>> RESP,21232` trùng timestamp mẫu 21232), tức lệnh phải chờ hết phần còn lại của chu kỳ 2 giây. Bản B kiểm tra lệnh ở mọi vòng lặp nên phản hồi gần như tức thời. 
**\[66999,NULL,NULL,C,0**

**68999,NULL,NULL,C,0**

**70999,NULL,NULL,C,0]**.

Lệnh được gửi bằng cách gõ ký tự trong Serial Monitor (thay cho nút nhấn); board tự ghi thời điểm ký tự tới chân RX. Mỗi lệnh trong latency\_millis.txt sinh thêm vài dòng `press=NA`: đó là các byte của cùng lệnh tới muộn hơn (do ký tự xuống dòng hoặc gõ nhiều ký tự), không có thời điểm bấm riêng nên không đưa vào số liệu.

## 4.5 Đóng góp cá nhân

\[ĐIỀN: việc em tự làm (kiểm tra dây DHT11 ở J19, nạp code, thu dữ liệu, thử mất cảm biến, lọc và vẽ đồ thị, viết README) kèm commit cụ thể từ `git log --oneline`. Phần được hỗ trợ: sketch Arduino và cách tính/vẽ đồ thị được viết với sự hỗ trợ của công cụ AI (Claude); em là người nạp, chạy, thu dữ liệu thật và kiểm tra kết quả.]

