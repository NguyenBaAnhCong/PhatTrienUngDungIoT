/*
 * CSE3069 - TH02 - BẢN B: chờ bằng mốc thời gian millis() (không chặn)
 * -----------------------------------------------------------------
 * Giống hệt bản A (cùng cảm biến, chân D8, định dạng CSV, hàm printSample),
 * CHỈ KHÁC cách chờ: không dùng delay(), loop() quay liên tục và
 * kiểm tra lệnh Serial ở mỗi vòng, tới kỳ mới đọc cảm biến.
 *
 * nextSample += INTERVAL (thay vì = now + INTERVAL) để chu kỳ trung bình
 * luôn đúng 2000 ms, không bị cộng dồn thời gian đọc cảm biến.
 */

#include <DHT.h>

#define DHTPIN   8       // D8 thực tế trên mô hình của nhóm
#define DHTTYPE  DHT11

const unsigned long SAMPLE_INTERVAL_MS = 2000;
const float TEMP_MIN_C = 0.0;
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
unsigned long nextSample = 0;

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
  delay(1000);                                       // chờ ổn định (chỉ 1 lần, ở setup)
  Serial.println(F("timestamp,raw_value,converted_value,unit,valid"));
  nextSample = millis();                             // mẫu đầu tiên đọc ngay
}

void loop() {
  handleEvents();                             // được kiểm tra MỖI vòng lặp

  unsigned long now = millis();
  if ((long)(now - nextSample) >= 0) {               // tới kỳ đọc (an toàn khi millis tràn)
    nextSample += SAMPLE_INTERVAL_MS;

    float t = dht.readTemperature(false, true);
    printSample(now, t);

    // Nếu bị trễ quá 1 chu kỳ (vd. đọc lỗi timeout) thì đồng bộ lại mốc
    if ((long)(millis() - nextSample) >= 0) {
      nextSample = millis() + SAMPLE_INTERVAL_MS;
    }
  }
}
