#include <AccelStepper.h>
#include <MultiStepper.h>

// =========================================================================
// KHAI BÁO CHÂN VÀ THÔNG SỐ CẤU HÌNH ĐỘNG CƠ BƯỚC
// =========================================================================
#define tep_left 1    // Chân PUL/STEP bên trái
#define dir_left 2    // Chân DIR bên trái
#define tep_right 41  // Chân PUL/STEP bên phải
#define dir_right 42  // Chân DIR bên phải

#define SPEED_LIFT 500       // Tốc độ di chuyển: 500 steps/s
#define ACCEL_LIFT 200       // Gia tốc nâng hạ

// Bảng chiều cao các mức pallet (đơn vị: steps)
int height_pallet[5] = {
  0,     // Mức 0: Đặt pallet xuống sàn
  200,   // Mức 1: Chuẩn bị xúc tầng 1
  300,   // Mức 2: Nâng di chuyển tầng 1
  600,  // Mức 3: Chuẩn bị xúc tầng 2
  700   // Mức 4: Nâng di chuyển tầng 2
};

AccelStepper step_left(AccelStepper::DRIVER, tep_left, dir_left);
AccelStepper step_right(AccelStepper::DRIVER, tep_right, dir_right);
MultiStepper steppers;

// =========================================================================
// CÁC HÀM ĐIỀU KHIỂN ĐỘNG CƠ BƯỚC
// =========================================================================

// Nâng/hạ đồng thời cả 2 càng tới vị trí mục tiêu (đồng bộ bước)
void lift_both(long pos_left, long pos_right) {
  long targets[2] = {pos_left, pos_right};
  steppers.moveTo(targets);
  steppers.runSpeedToPosition(); // Chạy đồng tốc hai động cơ cho đến khi tới đích
  delay(10);
}

// Hạ/nâng chỉ bên TRÁI, bên PHẢI giữ nguyên tọa độ hiện tại
void lift_single_left(long pos) {
  long targets[2] = {pos, step_right.currentPosition()};
  steppers.moveTo(targets);
  steppers.runSpeedToPosition(); // MultiStepper tự động lặp vòng while bên trong
  delay(10);
}

// Hạ/nâng chỉ bên PHẢI, bên TRÁI giữ nguyên tọa độ hiện tại
void lift_single_right(long pos) {
  long targets[2] = {step_left.currentPosition(), pos};
  steppers.moveTo(targets);
  steppers.runSpeedToPosition(); // MultiStepper tự động lặp vòng while bên trong
  delay(10);
}

// =========================================================================
// SETUP
// =========================================================================
void setup() {
  Serial.begin(115200);
  Serial.println("--- TEST HE THONG DONG CO BUOC NANG HA ---");

  // Đảm bảo độ rộng xung kích đủ dài cho ESP32-S3 điều khiển driver bước
  step_left.setMinPulseWidth(25);
  step_right.setMinPulseWidth(25);

  // Đảo chiều chân động cơ bên phải theo thiết kế đối xứng phần cứng
  step_right.setPinsInverted(true, false, false);
  step_left.setPinsInverted(true, false, false);

  step_left.setMaxSpeed(SPEED_LIFT);
  step_left.setAcceleration(ACCEL_LIFT);
  step_right.setMaxSpeed(SPEED_LIFT);
  step_right.setAcceleration(ACCEL_LIFT);

  // Đặt mốc 0 tại vị trí ban đầu của 2 càng
  step_left.setCurrentPosition(0);
  step_right.setCurrentPosition(0);

  steppers.addStepper(step_left);
  steppers.addStepper(step_right);

  Serial.println("Khoi tao dong co buoc hoan tat!");
  delay(1000);
}

// =========================================================================
// LOOP: CHU TRÌNH TEST NÂNG HẠ TỰ ĐỘNG
// =========================================================================
void loop() {
  // 1. Nâng cả 2 càng lên mức xúc tầng 1 (400 steps)
  Serial.println(">> Nang ca 2 ben: Muc 1 (400 steps)");
  lift_both(height_pallet[1], height_pallet[1]);
  delay(1500);

  // 2. Nâng tiếp lên mức di chuyển tầng 1 (600 steps)
  Serial.println(">> Nang ca 2 ben: Muc 2 (600 steps)");
  lift_both(height_pallet[2], height_pallet[2]);
  delay(1500);

  // 3. Test hạ riêng càng trái xuống sàn (như lúc đặt kiện hàng bên trái)
  Serial.println(">> Ha rieng ben trai xuong muc 0");
  lift_single_left(height_pallet[0]);
  delay(1500);

  // 4. Test hạ tiếp càng phải xuống sàn (như lúc đặt kiện hàng bên phải)
  Serial.println(">> Ha rieng ben phai xuong muc 0");
  lift_single_right(height_pallet[0]);
  delay(1500);

  // 5. Nâng cả 2 càng lên mức tầng 2 (1400 steps)
  Serial.println(">> Nang ca 2 ben: Muc 4 (1400 steps)");
  lift_both(height_pallet[3], height_pallet[3]);
  delay(2000);

  
  // 5. Nâng cả 2 càng lên mức tầng 2 (1400 steps)
  Serial.println(">> Nang ca 2 ben: Muc 4 (1400 steps)");
  lift_both(height_pallet[4], height_pallet[4]);
  delay(2000);

  // 6. Hạ toàn bộ 2 càng về lại mặt sàn (0 steps)
  Serial.println(">> Ha ca 2 ben ve mat san (0 steps)");
  lift_both(height_pallet[0], height_pallet[0]);
  delay(2000);
}