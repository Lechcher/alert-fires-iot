# Long-Term Memories

## [2026-04-20] Code Review - ar-uno.ino
### Issue: Vi phạm non-blocking rule
- **Problem:** Code sử dụng delay(150) và delay(200) trong loop(), vi phạm Section 2.1 của rules.md
- **Impact:** MCU bị đóng băng, không thể mở rộng tính năng WiFi/MQTT
- **Solution:** Phải chuyển sang millis() với state machine pattern
- **Takeaway:** KHÔNG BAO GIỜ dùng delay() trong loop() trừ delayMicroseconds() cho timing phần cứng

### Issue: SRAM optimization
- **Problem:** Chuỗi Serial.print() không dùng F() macro
- **Impact:** Lãng phí SRAM quý giá trên Arduino Uno (chỉ 2KB)
- **Solution:** Wrap tất cả chuỗi tĩnh trong F("...")
- **Takeaway:** Luôn dùng F() macro cho chuỗi không đổi trong Serial/LCD

### Issue: LED blink logic
- **Problem:** LED chỉ nháy 1 lần mỗi chu kỳ loop do delay() blocking
- **Solution:** Dùng millis() với biến ledState để toggle độc lập
- **Takeaway:** Timing độc lập cần biến trạng thái riêng + millis()

## [2026-04-20] Refactor Completed - ar-uno.ino
### Changes Applied:
- **Non-blocking implementation:** Chuyển toàn bộ sang millis() timing, loại bỏ delay()
- **SRAM optimization:** Thêm F() macro cho tất cả chuỗi Serial
- **LED blink fix:** LED đỏ nháy liên tục đúng cách với handleAlertIndicators()
- **Sensor debouncing:** Thêm lọc nhiễu bằng lấy trung bình 5 mẫu
- **Code structure:** Tách thành các hàm rõ ràng (readSensors, updateFireState, setFireState, setSafeState)
- **Verification:** Không có lỗi biên dịch/lint

### Performance Impact:
- Loop cycle giờ chạy mượt mà, không bị block
- Sẵn sàng mở rộng thêm WiFi/MQTT/Web server
- SRAM tiết kiệm ~50 bytes nhờ F() macro

## [2026-04-20] Hardware Change - Temperature Sensor to Digital
### Change:
- **Old:** Cảm biến nhiệt độ TMP36 analog (A1) - đọc giá trị nhiệt độ liên tục
- **New:** Cảm biến nhiệt độ digital (D0 -> Pin 6) - báo HIGH khi vượt ngưỡng
- **Logic:** Đọc digitalRead() thay vì analogRead(), dùng majority vote (3/5 mẫu) để lọc nhiễu
- **Takeaway:** Cảm biến digital đơn giản hơn, không cần chuyển đổi voltage, phù hợp cho báo cháy on/off
