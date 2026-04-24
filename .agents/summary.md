# Alert Fires - Fire Detection System

## Project Name & Goal
Hệ thống phát hiện và cảnh báo cháy tự động sử dụng Arduino Uno với khả năng kích hoạt van nước khi phát hiện nguy hiểm.

## Hardware Stack
- **MCU:** Arduino Uno
- **Sensors:**
  - Cảm biến khói (MQ-2 hoặc tương tự) - Analog A0
  - Cảm biến nhiệt độ digital (ngõ D0) - Digital Pin 6
- **Actuators:**
  - LED đỏ (cảnh báo) - Digital Pin 3
  - LED xanh (trạng thái bình thường) - Digital Pin 4
  - Còi báo (Buzzer) - Digital Pin 5
  - Động cơ Servo (điều khiển van nước) - Digital Pin 2
  - Máy bơm mini (vòi chữa cháy) - Digital Pin 7

## Pin Mapping
| Component | Pin | Type |
|-----------|-----|------|
| Smoke Sensor | A0 | Analog Input |
| Temperature Sensor (D0) | 6 | Digital Input |
| Red LED | 3 | Digital Output |
| Green LED | 4 | Digital Output |
| Buzzer | 5 | Digital Output |
| Servo Motor | 2 | Digital PWM |
| Mini Pump | 7 | Digital Output |
| ESP32 Notify | 8 | Digital Output |

## ESP32 Integration (Fire Notification)
- ESP32 kết nối với Sinric Pro để gửi thông báo cháy qua cloud
- Giao tiếp Arduino ↔ ESP32: Arduino D8 → ESP32 D1
- Khi phát hiện cháy: Arduino đặt D8 HIGH → ESP32 nhận tín hiệu và gửi cảnh báo lên Sinric Pro
- Người dùng nhận cảnh báo từ xa trên điện thoại qua app Sinric Pro

## Current Status
### ✅ Hoàn thành:
- Kết nối phần cứng cơ bản
- Logic non-blocking bằng `millis()`
- Logic nhiệt độ đã chuyển sang digital input (D0 -> D6)
- Logic báo cháy dùng OR: chỉ cần cảm biến khói HOẶC cảm biến nhiệt kích hoạt
- Cảnh báo bằng LED và còi
- Khi báo cháy: Servo mở van + Máy bơm phun nước dập lửa
- Điều khiển servo mở van nước
- Tối ưu SRAM với `F()` macro
- Debouncing cơ bản cho cảm biến (majority vote)
- Tích hợp ESP32 + Sinric Pro để gửi thông báo cháy từ xa

### 📋 Đang chờ:
- Test thực tế với ngưỡng cảnh báo khói
- Hiệu chỉnh ngưỡng khói theo môi trường triển khai
- Test thực tế luồng Arduino D8 → ESP32 D1 → Sinric Pro
