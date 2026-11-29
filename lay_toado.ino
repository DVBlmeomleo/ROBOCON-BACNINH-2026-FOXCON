#include <Arduino.h>

// =========================================================================
// 1. CẤU HÌNH PHẦN CỨNG (GIỮ NGUYÊN CHÂN PHẦN CỨNG BÊN TRÁI)
// =========================================================================
#define BUTTON 21       // Cảm biến chạm TTP223
#define RGB_LED 48      // WS2812 onboard ESP32-S3

#define TRIG_Y 10       // Sau xe
#define ECHO_Y 11       // (Qua cầu phân áp 5V -> 3.3V)
#define TRIG_X 12       // Trái xe
#define ECHO_X 13       // (Qua cầu phân áp 5V -> 3.3V)

// Struct dữ liệu siêu âm như file tham khảo bên phải
struct UltrasonicData {
    float sau;
    float trai;
};

// Biến lưu khoảng cách
float distanceSau = 0.0f;
float distanceTrai = 0.0f;

// Bộ đếm thời gian đọc cảm biến riêng biệt không gây treo máy
unsigned long lastReadSau = 0;
unsigned long lastReadTrai = 0;

// Mảng lưu danh sách tọa độ khi chạm nút
const int MAX_DIEM = 30;
float danh_sach_luu[MAX_DIEM][2];
int so_diem_da_luu = 0;

// Biến quản lý nút bấm TTP223
int buttonState = LOW;
int lastRawReading = LOW;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 60;
unsigned long setupDoneTime = 0;

void setRGB(uint8_t r, uint8_t g, uint8_t b) {
  neopixelWrite(RGB_LED, r, g, b);
}

// =========================================================================
// 2. HÀM ĐỌC SIÊU ÂM & BỘ LỌC SMOOTH (THEO CHUẨN FILE BÊN PHẢI)
// =========================================================================
float readDistance(int trigPin, int echoPin) {
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);

    long duration = pulseIn(echoPin, HIGH, 30000);
    if (duration == 0) return -1.0f;

    return duration * 0.0343f / 2.0f;
}

float smooth(float oldValue, float newValue) {
    if (oldValue <= 0) return newValue;
    return oldValue * 0.7f + newValue * 0.3f;
}

UltrasonicData getDistance() {
    // Đọc trục Sau mỗi 50ms
    if (millis() - lastReadSau >= 50) {
        lastReadSau = millis();
        float d = readDistance(TRIG_Y, ECHO_Y);
        if (d > 0) distanceSau = smooth(distanceSau, d);
    }

    // Đọc trục Trái mỗi 75ms (lệch pha hoàn toàn, triệt tiêu xung đột)
    if (millis() - lastReadTrai >= 75) {
        lastReadTrai = millis();
        float d = readDistance(TRIG_X, ECHO_X);
        if (d > 0) distanceTrai = smooth(distanceTrai, d);
    }

    return { distanceSau, distanceTrai };
}

// =========================================================================
// 3. QUÉT NÚT CHẠM TTP223 (BẮT CẠNH LÊN ĐỂ LƯU TỌA ĐỘ)
// =========================================================================
void checkTouchSensor() {
    if (millis() - setupDoneTime < 1000) {
        lastDebounceTime = millis();
        buttonState = digitalRead(BUTTON);
        lastRawReading = buttonState;
        return;
    }

    int rawReading = digitalRead(BUTTON);

    if (rawReading != lastRawReading) {
        lastDebounceTime = millis();
    }

    if ((millis() - lastDebounceTime) > debounceDelay) {
        if (rawReading != buttonState) {
            buttonState = rawReading;

            if (buttonState == HIGH) {
                if (so_diem_da_luu < MAX_DIEM && distanceTrai > 0 && distanceSau > 0) {
                    danh_sach_luu[so_diem_da_luu][0] = distanceTrai;
                    danh_sach_luu[so_diem_da_luu][1] = distanceSau;
                    so_diem_da_luu++;

                    setRGB(0, 255, 0); // Nháy xanh lá xác nhận lưu thành công
                }
            } else {
                setRGB(0, 0, 255);   // Buông tay: Xanh dương
            }
        }
    }

    lastRawReading = rawReading;
}

// =========================================================================
// 4. SETUP
// =========================================================================
void setup() {
    Serial.begin(115200);
    pinMode(BUTTON, INPUT);

    setRGB(255, 0, 0); // Đỏ khi đang setup

    pinMode(TRIG_Y, OUTPUT);
    pinMode(ECHO_Y, INPUT);
    pinMode(TRIG_X, OUTPUT);
    pinMode(ECHO_X, INPUT);

    digitalWrite(TRIG_Y, LOW);
    digitalWrite(TRIG_X, LOW);

    buttonState = digitalRead(BUTTON);
    lastRawReading = buttonState;
    lastDebounceTime = millis();
    setupDoneTime = millis();

    setRGB(0, 0, 255); // Xanh dương: Sẵn sàng
    Serial.println("\n--- HE THONG DO TOA DO ULTRASONIC SAN SANG ---");
}

// =========================================================================
// 5. LOOP
// =========================================================================
unsigned long lastPrintTime = 0;

void loop() {
    // 1. Cập nhật khoảng cách không đồng bộ
    UltrasonicData dis = getDistance();

    // 2. Kiểm tra thao tác chạm nút
    checkTouchSensor();

    // 3. In kết quả định kỳ ra Serial Monitor
    if (millis() - lastPrintTime >= 100) {
        lastPrintTime = millis();

        // DÒNG 1: Tọa độ đang đo theo thời gian thực
        Serial.print("DANG DO : X = ");
        if (dis.trai > 0) {
            Serial.print(dis.trai, 1);
        } else {
            Serial.print("---");
        }
        Serial.print(" cm  |  Y = ");
        if (dis.sau > 0) {
            Serial.print(dis.sau, 1);
        } else {
            Serial.print("---");
        }
        Serial.println(" cm");

        // DÒNG 2: Danh sách tọa độ đã lưu
        Serial.print("DA LUU  : ");
        if (so_diem_da_luu == 0) {
            Serial.println("(Chua co diem nao, cham Button de luu)");
        } else {
            for (int i = 0; i < so_diem_da_luu; i++) {
                Serial.print("{");
                Serial.print(danh_sach_luu[i][0], 1);
                Serial.print(", ");
                Serial.print(danh_sach_luu[i][1], 1);
                Serial.print("}");
                if (i < so_diem_da_luu - 1) {
                    Serial.print(", ");
                }
            }
            Serial.println();
        }

        Serial.println("------------------------------------------------------------------");
    }

    delay(2);
}