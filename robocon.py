from ultralytics import YOLO
import cv2
import serial

# ser = serial.Serial('/dev/ttyTHS1', 115200, timeout=1)

# Load model
model = YOLO("best (1).pt")

# Bảng quy đổi class ID sang số theo yêu cầu: 0->1, 1->2, 2->3, 4->4
CLASS_MAP = {0: 1, 1: 2, 2: 3, 4: 4}

# Mở webcam
# cap = cv2.VideoCapture(1, cv2.CAP_DSHOW) # Windows nên dùng CAP_DSHOW
cap = cv2.VideoCapture(0)

while cap.isOpened():
    if ser.in_waiting:
        msg = ser.readline().decode('utf-8', errors='ignore').strip()
        print("ESP gui:", msg)

        if msg != "G": continue

        ret, frame = cap.read()
        if not ret:
            break

        # Lật ảnh và lấy kích thước khung hình
        frame = cv2.flip(frame, 1)
        h, w, _ = frame.shape
        mid_x = w // 2  # Tọa độ chia đôi Trái - Phải

        # Nhận diện (chỉ lấy 4 lớp 0, 1, 2, 4)
        results = model.predict(frame, conf=0.55, classes=[0, 1, 2, 4], verbose=False)

        left_best = None   # Lưu 1 vật tốt nhất bên trái
        right_best = None  # Lưu 1 vật tốt nhất bên phải

        # Lọc qua các vật nhận diện được
        for box in results[0].boxes:
            x1, y1, x2, y2 = map(int, box.xyxy[0])
            conf = float(box.conf[0])
            cls_id = int(box.cls[0])
            center_x = (x1 + x2) // 2

            # Phân loại Trái / Phải và chỉ giữ vật có conf cao nhất
            if center_x < mid_x:
                if left_best is None or conf > left_best['conf']:
                    left_best = {'box': (x1, y1, x2, y2), 'conf': conf, 'cls': cls_id}
            else:
                if right_best is None or conf > right_best['conf']:
                    right_best = {'box': (x1, y1, x2, y2), 'conf': conf, 'cls': cls_id}

        # Vẽ đường kẻ chia đôi màn hình
        cv2.line(frame, (mid_x, 0), (mid_x, h), (255, 255, 0), 2)

        # Vẽ tối đa 1 vật bên trái (Xanh lá) và 1 vật bên phải (Đỏ)
        for side, obj, color in [("TRAI", left_best, (0, 255, 0)), ("PHAI", right_best, (0, 0, 255))]:
            if obj is not None:
                x1, y1, x2, y2 = obj['box']
                mapped_num = CLASS_MAP.get(obj['cls'], 0)
                label = f"{side}: So {mapped_num} ({obj['conf']:.2f})"
                cv2.rectangle(frame, (x1, y1), (x2, y2), color, 2)
                cv2.putText(frame, label, (x1, y1 - 10), cv2.FONT_HERSHEY_SIMPLEX, 0.6, color, 2)

        # Quy đổi kết quả sang 1, 2, 3, 4 (nếu không có vật thì trả về 0)
        left_val = CLASS_MAP[left_best['cls']] if left_best is not None else 0
        right_val = CLASS_MAP[right_best['cls']] if right_best is not None else 0

        # In ra theo đúng cú pháp: <vật bên trái>|<vật bên phải>
        output_str = f"{left_val}|{right_val}"
        print(output_str)

        # cv2.imshow("YOLO Webcam", frame)

        if cv2.waitKey(1) & 0xFF == ord("q"):
            break

        # Gửi chuỗi kết quả này sang ESP32 khi cần
        ser.write((output_str + "\n").encode('utf-8'))
        time.sleep(0.01)

cap.release()
cv2.destroyAllWindows()
