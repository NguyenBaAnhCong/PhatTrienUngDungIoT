/*
 * CSE3069 - TH02 - BẢN A: chờ bằng delay()
 * -----------------------------------------------------------------
 * Cảm biến : DHT11 (nhiệt độ - độ ẩm)
 * Bo       : Arduino UNO (ATmega328) trên mô hình nhà kính
 * Chân nối : D8  (net DATA_RH2, connector J19 trên sơ đồ)
 * Chu kỳ   : 1 mẫu / 2 giây
 *
 * Đầu ra Serial (9600 baud), mỗi dòng một mẫu (CSV):
 *   timestamp,raw_value,converted_value,unit,valid
 *   - timestamp : millis() tại thời điểm bắt đầu đọc
 *   - lỗi       : in NULL (KHÔNG thay bằng 0), valid = 0
 *
 * Đo độ trễ phản hồi: nhấn nút ở D2 (nối xuống GND) -> board in
 *   ">> BTN,press=<ms>,resp=<ms>,latency_ms=<ms>"
 * (gõ ký tự qua Serial Monitor vẫn cho dòng ">> RESP,<millis>").
 *
 * Bản A và bản B chỉ khác nhau ở cách chờ giữa hai lần đọc.
 */

#include <DHT.h>

#define DHTPIN   8       // D8 thực tế trên mô hình của nhóm
#define DHTTYPE  DHT11

const unsigned long SAMPLE_INTERVAL_MS = 2000;
const float TEMP_MIN_C = 0.0;    // dải đo DHT11: 0..50 °C
const float TEMP_MAX_C = 50.0;

DHT dht(DHTPIN, DHTTYPE);

// ---- Nút nhấn đo độ trễ phản hồi: nối nút giữa D2 và GND (hoặc chạm dây D2 vào GND) ----
#define BUTTON_PIN 2                 // D2 = ngắt ngoài INT0 trên UNO
volatile unsigned long pressMs = 0;  // thời điểm bấm (millis) do ngắt ghi lại
volatile bool pressPending = false;

void onPress() {
  unsigned long now = millis();
  if (!pressPending && (now - pressMs > 200)) {   // chống rung phím 200 ms
    pressMs = now;
    pressPending = true;
  }
}

// In một mẫu theo định dạng CSV của đề bài.
void printSample(unsigned long ts, float t) {
  Serial.print(ts);
  Serial.print(',');
  if (isnan(t)) {
    Serial.println(F("NULL,NULL,C,0"));
    return;
  }
  bool valid = (t >= TEMP_MIN_C && t <= TEMP_MAX_C);
  Serial.print(t, 1);
  Serial.print(',');
  Serial.print(t, 1);
  Serial.print(F(",C,"));
  Serial.println(valid ? 1 : 0);
}

// Phản hồi lệnh Serial và nút nhấn (đo độ trễ).
void handleEvents() {
  if (Serial.available() > 0) {
    while (Serial.available() > 0) Serial.read();   // bỏ hết ký tự (kể cả 
)
    Serial.print(F(">> RESP,"));
    Serial.println(millis());
  }
  if (pressPending) {
    noInterrupts();
    unsigned long p = pressMs;
    interrupts();
    unsigned long r = millis();
    Serial.print(F(">> BTN,press="));
    Serial.print(p);
    Serial.print(F(",resp="));
    Serial.print(r);
    Serial.print(F(",latency_ms="));
    Serial.println(r - p);
    pressPending = false;
  }
}

void setup() {
  Serial.begin(9600);
  dht.begin();
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), onPress, FALLING);
  delay(1000);                                       // DHT11 cần ~1 s ổn định
  Serial.println(F("timestamp,raw_value,converted_value,unit,valid"));
}

void loop() {
  handleEvents();                             // chỉ được kiểm tra 1 lần / vòng

  unsigned long ts = millis();
  float t = dht.readTemperature(false, true);        // force=true: luôn đọc thật
  printSample(ts, t);

  delay(SAMPLE_INTERVAL_MS);                         // CPU "đứng im" 2 giây
}
