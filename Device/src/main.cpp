#include <Arduino.h>
// #include <esp_now.h>  // ESP-NOW đã được comment - không sử dụng nữa
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <RTClib.h>
    
// Cấu trúc dữ liệu để gửi/nhận - ESP-NOW đã được comment
// typedef struct struct_message {
//     char text[32];
//     int value;
//     float floatValue;
// } struct_message;

// Tạo biến để lưu dữ liệu - ESP-NOW đã được comment
// struct_message myData;

// Web Server trên port 80
WebServer server(80);

// DNS Server cho Captive Portal (port 53)
DNSServer dnsServer;

// DS3231 RTC - I2C
RTC_DS3231 rtc;
#define DS3231_SDA 21  // GPIO21
#define DS3231_SCL 22  // GPIO22

// HC-SR04 Ultrasonic Sensor
#define HC_SR04_TRIG 16   // GPIO4 (D4)
#define HC_SR04_ECHO 17  // GPIO16 (D16)

// GPIO điều khiển thiết bị
#define FAN_GPIO 14     // GPIO14 - Quạt nước
#define PUMP_GPIO 27    // GPIO27 - Bơm nước

// Biến cấu hình ESP-NOW - Đã được comment vì không sử dụng nữa
// unsigned long sendInterval = 2000;  // Khoảng thời gian gửi (ms)
// char sendText[32] = "Hello từ Device";
// int minValue = 0;
// int maxValue = 100;
// float multiplier = 2.5;

// Biến cấu hình DS3231 và thiết bị
// Thời gian DS3231 (format: YYYY-MM-DD HH:MM:SS)
String ds3231DateTime = "";

// 3 khoảng thời gian kích hoạt quạt nước (GPIO14) - format: HH:MM:SS
String fanStart1 = "06:00:00";  // Khoảng 1: Bắt đầu
String fanEnd1 = "08:00:00";   // Khoảng 1: Kết thúc
String fanStart2 = "12:00:00"; // Khoảng 2: Bắt đầu
String fanEnd2 = "14:00:00";  // Khoảng 2: Kết thúc
String fanStart3 = "18:00:00"; // Khoảng 3: Bắt đầu
String fanEnd3 = "20:00:00";  // Khoảng 3: Kết thúc

// Giới hạn mực nước để kích hoạt bơm (GPIO27) - đơn vị: cm
float waterLevelLimit = 20.0;

// Chế độ điều khiển: "auto" (tự động) hoặc "manual" (thủ công)
String controlMode = "auto";

// SSID và Password cho WiFi AP
const char* ssid = "Device_Config";
const char* password = "";

// Callback khi dữ liệu được gửi - ESP-NOW đã được comment
// void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
//     Serial.print("\r\nTrạng thái gửi cuối cùng:\t");
//     Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Thành công" : "Thất bại");
// }

// Callback khi nhận dữ liệu - ESP-NOW đã được comment
// void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
//     memcpy(&myData, incomingData, sizeof(myData));
//     Serial.print("Bytes nhận được: ");
//     Serial.println(len);
//     Serial.print("Dữ liệu nhận từ Float: ");
//     Serial.println(myData.text);
//     Serial.print("Giá trị số nguyên: ");
//     Serial.println(myData.value);
//     Serial.print("Giá trị số thực: ");
//     Serial.println(myData.floatValue);
//     Serial.println();
// }
// Địa chỉ MAC của Float - ESP-NOW đã được comment
// uint8_t broadcastAddress[] = {0xD4, 0xE9, 0xF4, 0x8A, 0xD7, 0xEC}; // Broadcast address

// Tạo HTML trang config
String getHTML() {
    String html = "<!DOCTYPE html><html lang='vi'><head>";
    html += "<meta charset='UTF-8'>";
    html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
    html += "<title>Device Configuration</title>";
    html += "<style>";
    html += "body{font-family:Arial,sans-serif;margin:20px;background:#f0f0f0;}";
    html += ".container{background:white;padding:20px;border-radius:10px;max-width:500px;margin:0 auto;box-shadow:0 2px 10px rgba(0,0,0,0.1);}";
    html += "label{display:block;margin-top:10px;font-weight:bold;color:#333;}";
    html += "input{width:100%;padding:10px;margin:5px 0;box-sizing:border-box;border:1px solid #ddd;border-radius:4px;font-size:14px;}";
    html += "button{width:100%;padding:12px;margin:15px 0 5px 0;box-sizing:border-box;background:#4CAF50;color:white;border:none;cursor:pointer;font-size:16px;border-radius:4px;}";
    html += "button:hover{background:#45a049;}";
    html += "h1{color:#333;text-align:center;margin-bottom:20px;}";
    html += "h2{color:#555;margin-top:30px;border-top:2px solid #eee;padding-top:20px;}";
    html += ".info{background:#f9f9f9;padding:10px;border-radius:4px;margin:5px 0;}";
    html += "</style></head><body>";
    html += "<div class='container'>";
    html += "<h1>Device Configuration</h1>";
    html += "<form id='configForm' action='/save' method='POST'>";
    
    // Phần cấu hình ESP-NOW đã được comment - không sử dụng nữa
    // html += "<label>Text gửi:</label>";
    // html += "<input type='text' name='text' id='text' value='" + String(sendText) + "' required>";
    // html += "<label>Khoảng thời gian gửi (ms):</label>";
    // html += "<input type='number' name='interval' id='interval' value='" + String(sendInterval) + "' min='100' required>";
    // html += "<label>Giá trị min:</label>";
    // html += "<input type='number' name='min' id='min' value='" + String(minValue) + "' required>";
    // html += "<label>Giá trị max:</label>";
    // html += "<input type='number' name='max' id='max' value='" + String(maxValue) + "' required>";
    // html += "<label>Hệ số nhân:</label>";
    // html += "<input type='number' step='0.1' name='mult' id='mult' value='" + String(multiplier) + "' required>";
    
    html += "<h2>Cấu hình DS3231 - Đồng hồ thời gian thực</h2>";
    html += "<label>Thiết lập thời gian DS3231:</label>";
    // datetime-local cần format: YYYY-MM-DDTHH:MM
    String currentDateTime = "";
    if (ds3231DateTime.length() > 0) {
        currentDateTime = ds3231DateTime;
        currentDateTime.replace(" ", "T");
        if (currentDateTime.length() > 16) {
            currentDateTime = currentDateTime.substring(0, 16); // Cắt bỏ phần giây
        }
    }
    html += "<input type='datetime-local' name='ds3231_datetime' id='ds3231_datetime' value='" + currentDateTime + "'>";
    html += "<p style='color:#666;font-size:12px;margin-top:5px;'>Để trống nếu không muốn thay đổi thời gian</p>";
    
    html += "<h2>Cấu hình quạt nước (GPIO14) - 3 khoảng thời gian</h2>";
    html += "<p style='color:#666;font-size:14px;margin-bottom:15px;'>Thiết lập 3 khoảng thời gian kích hoạt quạt nước trong ngày:</p>";
    
    // Khoảng 1
    html += "<label>Khoảng 1:</label>";
    html += "<div style='display:flex;gap:10px;align-items:center;'>";
    html += "<input type='time' step='1' name='fan_start1' value='" + fanStart1 + "' style='flex:1;' required>";
    html += "<span style='padding:0 10px;'>đến</span>";
    html += "<input type='time' step='1' name='fan_end1' value='" + fanEnd1 + "' style='flex:1;' required>";
    html += "</div>";
    
    // Khoảng 2
    html += "<label>Khoảng 2:</label>";
    html += "<div style='display:flex;gap:10px;align-items:center;'>";
    html += "<input type='time' step='1' name='fan_start2' value='" + fanStart2 + "' style='flex:1;' required>";
    html += "<span style='padding:0 10px;'>đến</span>";
    html += "<input type='time' step='1' name='fan_end2' value='" + fanEnd2 + "' style='flex:1;' required>";
    html += "</div>";
    
    // Khoảng 3
    html += "<label>Khoảng 3:</label>";
    html += "<div style='display:flex;gap:10px;align-items:center;'>";
    html += "<input type='time' step='1' name='fan_start3' value='" + fanStart3 + "' style='flex:1;' required>";
    html += "<span style='padding:0 10px;'>đến</span>";
    html += "<input type='time' step='1' name='fan_end3' value='" + fanEnd3 + "' style='flex:1;' required>";
    html += "</div>";
    
    html += "<h2>Cấu hình bơm nước (GPIO27)</h2>";
    html += "<label>Giới hạn mực nước để kích hoạt bơm (cm):</label>";
    html += "<input type='number' step='0.1' name='water_level_limit' id='water_level_limit' value='" + String(waterLevelLimit) + "' min='0' required>";
    html += "<p style='color:#666;font-size:12px;margin-top:5px;'>Bơm sẽ kích hoạt khi mực nước < giới hạn này</p>";
    
    html += "<h2>Chế độ điều khiển</h2>";
    html += "<label>Chọn chế độ:</label>";
    html += "<select name='control_mode' id='control_mode' style='width:100%;padding:10px;font-size:16px;border:1px solid #ddd;border-radius:5px;'>";
    html += "<option value='auto'" + String(controlMode == "auto" ? " selected" : "") + ">Tự động</option>";
    html += "<option value='manual'" + String(controlMode == "manual" ? " selected" : "") + ">Thủ công</option>";
    html += "</select>";
    html += "<p style='color:#666;font-size:12px;margin-top:5px;'>";
    html += "<strong>Tự động:</strong> Quạt và bơm hoạt động theo điều kiện đã cấu hình<br>";
    html += "<strong>Thủ công:</strong> Điều khiển quạt và bơm bằng nút bấm trên web";
    html += "</p>";
    
    html += "<button type='submit'>Lưu cấu hình</button>";
    html += "</form>";
    
    // Phần điều khiển thủ công
    html += "<div style='margin-top:30px;padding:20px;background:#f9f9f9;border-radius:10px;'>";
    html += "<h2>Điều khiển thủ công</h2>";
    html += "<p style='color:#666;font-size:14px;margin-bottom:15px;'>Chỉ hoạt động khi chế độ là <strong>Thủ công</strong></p>";
    
    // Điều khiển quạt nước (GPIO14)
    html += "<div style='margin-bottom:20px;padding:15px;background:white;border-radius:8px;border:1px solid #ddd;'>";
    html += "<h3 style='margin-top:0;color:#333;'>Quạt nước (GPIO14)</h3>";
    html += "<div style='display:flex;gap:10px;align-items:center;'>";
    html += "<button type='button' onclick=\"controlGPIO(14, 1)\" style='flex:1;padding:12px;background:#4CAF50;color:white;border:none;border-radius:5px;font-size:16px;cursor:pointer;'>BẬT</button>";
    html += "<button type='button' onclick=\"controlGPIO(14, 0)\" style='flex:1;padding:12px;background:#f44336;color:white;border:none;border-radius:5px;font-size:16px;cursor:pointer;'>TẮT</button>";
    html += "<span id='gpio14_status' style='padding:10px;min-width:80px;text-align:center;background:#e0e0e0;border-radius:5px;font-weight:bold;'>-</span>";
    html += "</div></div>";
    
    // Điều khiển bơm nước (GPIO27)
    html += "<div style='margin-bottom:20px;padding:15px;background:white;border-radius:8px;border:1px solid #ddd;'>";
    html += "<h3 style='margin-top:0;color:#333;'>Bơm nước (GPIO27)</h3>";
    html += "<div style='display:flex;gap:10px;align-items:center;'>";
    html += "<button type='button' onclick=\"controlGPIO(27, 1)\" style='flex:1;padding:12px;background:#4CAF50;color:white;border:none;border-radius:5px;font-size:16px;cursor:pointer;'>BẬT</button>";
    html += "<button type='button' onclick=\"controlGPIO(27, 0)\" style='flex:1;padding:12px;background:#f44336;color:white;border:none;border-radius:5px;font-size:16px;cursor:pointer;'>TẮT</button>";
    html += "<span id='gpio27_status' style='padding:10px;min-width:80px;text-align:center;background:#e0e0e0;border-radius:5px;font-weight:bold;'>-</span>";
    html += "</div></div>";
    html += "</div>";
    
    // JavaScript để điều khiển GPIO và cập nhật trạng thái
    html += "<script>";
    html += "function controlGPIO(gpio, state) {";
    html += "  fetch('/control?gpio=' + gpio + '&state=' + state)";
    html += "    .then(response => response.json())";
    html += "    .then(data => {";
    html += "      if (data.success) {";
    html += "        const statusEl = document.getElementById('gpio' + gpio + '_status');";
    html += "        statusEl.textContent = data.state == 1 ? 'BẬT' : 'TẮT';";
    html += "        statusEl.style.background = data.state == 1 ? '#4CAF50' : '#f44336';";
    html += "        statusEl.style.color = 'white';";
    html += "      } else {";
    html += "        alert('Lỗi: ' + data.message);";
    html += "      }";
    html += "    })";
    html += "    .catch(error => {";
    html += "      alert('Lỗi kết nối: ' + error);";
    html += "    });";
    html += "}";
    html += "// Cập nhật trạng thái khi tải trang";
    html += "window.onload = function() {";
    html += "  fetch('/info')";
    html += "    .then(response => response.json())";
    html += "    .then(data => {";
    html += "      if (data.gpio14_state !== undefined) {";
    html += "        const el14 = document.getElementById('gpio14_status');";
    html += "        el14.textContent = data.gpio14_state == 1 ? 'BẬT' : 'TẮT';";
    html += "        el14.style.background = data.gpio14_state == 1 ? '#4CAF50' : '#f44336';";
    html += "        el14.style.color = 'white';";
    html += "      }";
    html += "      if (data.gpio27_state !== undefined) {";
    html += "        const el27 = document.getElementById('gpio27_status');";
    html += "        el27.textContent = data.gpio27_state == 1 ? 'BẬT' : 'TẮT';";
    html += "        el27.style.background = data.gpio27_state == 1 ? '#4CAF50' : '#f44336';";
    html += "        el27.style.color = 'white';";
    html += "      }";
    html += "    });";
    html += "};";
    html += "</script>";
    html += "<h2>Thông tin thiết bị</h2>";
    html += "<div class='info'>";
    html += "<p><strong>MAC Address:</strong> <span id='mac'>" + WiFi.macAddress() + "</span></p>";
    html += "<p><strong>IP Address:</strong> <span id='ip'>" + WiFi.softAPIP().toString() + "</span></p>";
    html += "<p><strong>SSID:</strong> Device_Config</p>";
    html += "</div></div></body></html>";
    return html;
}

// Xử lý trang chủ
void handleRoot() {
    server.sendHeader("Content-Type", "text/html; charset=utf-8");
    server.send(200, "text/html", getHTML());
}

// Xử lý các request không tồn tại - redirect về trang chủ (cho Captive Portal)
void handleNotFound() {
    String uri = server.uri();
    Serial.print("Request không tìm thấy: ");
    Serial.println(uri);
    
    // Trả về HTML với auto-refresh để trigger portal trên mọi thiết bị
    String html = "<!DOCTYPE html><html><head>";
    html += "<meta charset='UTF-8'>";
    html += "<meta http-equiv='refresh' content='0;url=/'>";
    html += "<script>window.location.href='/';</script>";
    html += "</head><body>";
    html += "<p>Redirecting...</p>";
    html += "<p><a href='/'>Click here if not redirected</a></p>";
    html += "</body></html>";
    
    server.sendHeader("Content-Type", "text/html; charset=utf-8");
    server.send(200, "text/html", html);
}

// Hàm đọc thời gian từ DS3231 và trả về format HH:MM
String getDS3231Time() {
    if (!rtc.begin()) {
        return "";
    }
    DateTime now = rtc.now();
    char timeStr[9];  // HH:MM:SS = 8 ký tự + null terminator
    sprintf(timeStr, "%02d:%02d:%02d", now.hour(), now.minute(), now.second());
    return String(timeStr);
}

// Hàm đọc DateTime từ DS3231 và trả về format YYYY-MM-DD HH:MM:SS
String getDS3231DateTime() {
    if (!rtc.begin()) {
        return "";
    }
    DateTime now = rtc.now();
    char dateTimeStr[20];
    sprintf(dateTimeStr, "%04d-%02d-%02d %02d:%02d:%02d", 
            now.year(), now.month(), now.day(), 
            now.hour(), now.minute(), now.second());
    return String(dateTimeStr);
}

// Hàm in thông tin thời gian chi tiết ra Serial Monitor
void printDS3231Time() {
    if (!rtc.begin()) {
        Serial.println("Lỗi: Không thể đọc DS3231!");
        return;
    }
    DateTime now = rtc.now();
    Serial.println("=== THÔNG TIN THỜI GIAN DS3231 ===");
    Serial.print("Năm: "); Serial.println(now.year());
    Serial.print("Tháng: "); Serial.println(now.month());
    Serial.print("Ngày: "); Serial.println(now.day());
    Serial.print("Giờ: "); Serial.println(now.hour());
    Serial.print("Phút: "); Serial.println(now.minute());
    Serial.print("Giây: "); Serial.println(now.second());
    Serial.print("Thứ trong tuần: "); Serial.println(now.dayOfTheWeek());
    Serial.print("Định dạng đầy đủ: ");
    Serial.print(now.year()); Serial.print("-");
    Serial.print(now.month() < 10 ? "0" : ""); Serial.print(now.month()); Serial.print("-");
    Serial.print(now.day() < 10 ? "0" : ""); Serial.print(now.day()); Serial.print(" ");
    Serial.print(now.hour() < 10 ? "0" : ""); Serial.print(now.hour()); Serial.print(":");
    Serial.print(now.minute() < 10 ? "0" : ""); Serial.print(now.minute()); Serial.print(":");
    Serial.print(now.second() < 10 ? "0" : ""); Serial.println(now.second());
    Serial.println("================================");
}

// Hàm cài đặt thời gian cho DS3231 từ string format: YYYY-MM-DD HH:MM:SS
bool setDS3231DateTime(String dateTimeStr) {
    if (!rtc.begin()) {
        Serial.println("Lỗi: Không tìm thấy DS3231!");
        return false;
    }
    
    // In thời gian hiện tại trước khi thay đổi
    DateTime now = rtc.now();
    Serial.println("=== THÔNG TIN THỜI GIAN DS3231 ===");
    Serial.print("Thời gian HIỆN TẠI: ");
    Serial.print(now.year()); Serial.print("-");
    Serial.print(now.month() < 10 ? "0" : ""); Serial.print(now.month()); Serial.print("-");
    Serial.print(now.day() < 10 ? "0" : ""); Serial.print(now.day()); Serial.print(" ");
    Serial.print(now.hour() < 10 ? "0" : ""); Serial.print(now.hour()); Serial.print(":");
    Serial.print(now.minute() < 10 ? "0" : ""); Serial.print(now.minute()); Serial.print(":");
    Serial.print(now.second() < 10 ? "0" : ""); Serial.println(now.second());
    
    // Parse string: "YYYY-MM-DD HH:MM:SS"
    int year = dateTimeStr.substring(0, 4).toInt();
    int month = dateTimeStr.substring(5, 7).toInt();
    int day = dateTimeStr.substring(8, 10).toInt();
    int hour = dateTimeStr.substring(11, 13).toInt();
    int minute = dateTimeStr.substring(14, 16).toInt();
    int second = dateTimeStr.substring(17, 19).toInt();
    
    Serial.println("--- Cài đặt thời gian MỚI ---");
    Serial.print("Năm: "); Serial.println(year);
    Serial.print("Tháng: "); Serial.println(month);
    Serial.print("Ngày: "); Serial.println(day);
    Serial.print("Giờ: "); Serial.println(hour);
    Serial.print("Phút: "); Serial.println(minute);
    Serial.print("Giây: "); Serial.println(second);
    Serial.print("Chuỗi thời gian: "); Serial.println(dateTimeStr);
    
    // Cài đặt thời gian mới
    rtc.adjust(DateTime(year, month, day, hour, minute, second));
    
    // Đọc lại để xác nhận
    delay(100);
    DateTime newTime = rtc.now();
    Serial.println("--- XÁC NHẬN sau khi cài đặt ---");
    Serial.print("Thời gian MỚI: ");
    Serial.print(newTime.year()); Serial.print("-");
    Serial.print(newTime.month() < 10 ? "0" : ""); Serial.print(newTime.month()); Serial.print("-");
    Serial.print(newTime.day() < 10 ? "0" : ""); Serial.print(newTime.day()); Serial.print(" ");
    Serial.print(newTime.hour() < 10 ? "0" : ""); Serial.print(newTime.hour()); Serial.print(":");
    Serial.print(newTime.minute() < 10 ? "0" : ""); Serial.print(newTime.minute()); Serial.print(":");
    Serial.print(newTime.second() < 10 ? "0" : ""); Serial.println(newTime.second());
    Serial.println("================================");
    
    return true;
}

// Hàm đọc mực nước từ HC-SR04 (đơn vị: cm)
float readWaterLevel() {
    // Gửi xung trigger
    digitalWrite(HC_SR04_TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(HC_SR04_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(HC_SR04_TRIG, LOW);
    
    // Đọc thời gian echo
    long duration = pulseIn(HC_SR04_ECHO, HIGH, 30000); // Timeout 30ms
    
    if (duration == 0) {
        Serial.println("Lỗi: Không nhận được tín hiệu từ HC-SR04");
        return -1; // Lỗi
    }
    
    // Tính khoảng cách (cm)
    // Vận tốc âm thanh = 343 m/s = 0.0343 cm/μs
    // Khoảng cách = (thời gian * vận tốc) / 2 (vì sóng đi và về)
    float distance = (duration * 0.0343) / 2.0;
    
    return distance;
}

// Hàm chuyển đổi thời gian HH:MM:SS sang số giây trong ngày để so sánh
int timeToSeconds(String timeStr) {
    // Format: HH:MM:SS hoặc HH:MM
    int hour = timeStr.substring(0, 2).toInt();
    int minute = timeStr.substring(3, 5).toInt();
    int second = 0;
    if (timeStr.length() >= 8) {  // Có giây
        second = timeStr.substring(6, 8).toInt();
    }
    return hour * 3600 + minute * 60 + second;
}

// Hàm chuẩn hóa format thời gian thành HH:MM:SS
String normalizeTime(String timeStr) {
    // Nếu chỉ có HH:MM (5 ký tự), thêm :00
    if (timeStr.length() == 5) {
        return timeStr + ":00";
    }
    // Nếu đã có HH:MM:SS (8 ký tự), giữ nguyên
    if (timeStr.length() == 8) {
        return timeStr;
    }
    // Trường hợp khác, trả về như cũ
    return timeStr;
}

// Hàm kiểm tra xem có trong khoảng thời gian kích hoạt quạt không
bool isFanTime(String currentTime) {
    // currentTime format: HH:MM:SS
    // Chuyển đổi sang số giây để so sánh chính xác
    int currentSeconds = timeToSeconds(currentTime);
    int start1Seconds = timeToSeconds(fanStart1);
    int end1Seconds = timeToSeconds(fanEnd1);
    int start2Seconds = timeToSeconds(fanStart2);
    int end2Seconds = timeToSeconds(fanEnd2);
    int start3Seconds = timeToSeconds(fanStart3);
    int end3Seconds = timeToSeconds(fanEnd3);
    
    // Kiểm tra xem có trong bất kỳ khoảng thời gian nào không
    if ((currentSeconds >= start1Seconds && currentSeconds <= end1Seconds) ||
        (currentSeconds >= start2Seconds && currentSeconds <= end2Seconds) ||
        (currentSeconds >= start3Seconds && currentSeconds <= end3Seconds)) {
        return true;
    }
    return false;
}

// Hàm kiểm tra và điều khiển bơm nước
void checkWaterPump(float waterLevel) {
    if (waterLevel < waterLevelLimit) {
        digitalWrite(PUMP_GPIO, LOW); // Kích hoạt bơm (GPIO27)
        Serial.print("Bơm nước đã kích hoạt! Mực nước: ");
        Serial.print(waterLevel);
        Serial.print(" cm < Giới hạn: ");
        Serial.print(waterLevelLimit);
        Serial.println(" cm");
    } else {
        digitalWrite(PUMP_GPIO, HIGH); // Tắt bơm
    }
}

// Xử lý lưu cấu hình - FIX: chỉ định HTTP_POST method
void handleSave() {
    Serial.println("Nhận request POST /save");
    
    if (server.method() != HTTP_POST) {
        server.send(405, "text/plain", "Method Not Allowed");
        return;
    }
    
    // Lấy dữ liệu từ form POST - Phần ESP-NOW đã được comment
    // if (server.hasArg("text")) {
    //     String textArg = server.arg("text");
    //     textArg.toCharArray(sendText, 32);
    //     Serial.print("Text: ");
    //     Serial.println(sendText);
    // }
    // if (server.hasArg("interval")) {
    //     sendInterval = server.arg("interval").toInt();
    //     Serial.print("Interval: ");
    //     Serial.println(sendInterval);
    // }
    // if (server.hasArg("min")) {
    //     minValue = server.arg("min").toInt();
    //     Serial.print("Min: ");
    //     Serial.println(minValue);
    // }
    // if (server.hasArg("max")) {
    //     maxValue = server.arg("max").toInt();
    //     Serial.print("Max: ");
    //     Serial.println(maxValue);
    // }
    // if (server.hasArg("mult")) {
    //     multiplier = server.arg("mult").toFloat();
    //     Serial.print("Multiplier: ");
    //     Serial.println(multiplier);
    // }
    
    // Lấy cấu hình DS3231
    if (server.hasArg("ds3231_datetime") && server.arg("ds3231_datetime").length() > 0) {
        ds3231DateTime = server.arg("ds3231_datetime");
        // Chuyển đổi từ datetime-local format (YYYY-MM-DDTHH:MM) sang format DS3231
        ds3231DateTime.replace("T", " ");
        ds3231DateTime += ":00"; // Thêm giây
        Serial.print("DS3231 DateTime: ");
        Serial.println(ds3231DateTime);
        // Cài đặt thời gian cho DS3231
        if (setDS3231DateTime(ds3231DateTime)) {
            Serial.println("DS3231 đã được cài đặt thành công!");
        } else {
            Serial.println("Lỗi cài đặt DS3231!");
        }
    }
    
    // Lấy cấu hình 3 khoảng thời gian quạt nước
    if (server.hasArg("fan_start1")) {
        fanStart1 = normalizeTime(server.arg("fan_start1"));
        Serial.print("Fan Start 1: ");
        Serial.println(fanStart1);
    }
    if (server.hasArg("fan_end1")) {
        fanEnd1 = normalizeTime(server.arg("fan_end1"));
        Serial.print("Fan End 1: ");
        Serial.println(fanEnd1);
    }
    if (server.hasArg("fan_start2")) {
        fanStart2 = normalizeTime(server.arg("fan_start2"));
        Serial.print("Fan Start 2: ");
        Serial.println(fanStart2);
    }
    if (server.hasArg("fan_end2")) {
        fanEnd2 = normalizeTime(server.arg("fan_end2"));
        Serial.print("Fan End 2: ");
        Serial.println(fanEnd2);
    }
    if (server.hasArg("fan_start3")) {
        fanStart3 = normalizeTime(server.arg("fan_start3"));
        Serial.print("Fan Start 3: ");
        Serial.println(fanStart3);
    }
    if (server.hasArg("fan_end3")) {
        fanEnd3 = normalizeTime(server.arg("fan_end3"));
        Serial.print("Fan End 3: ");
        Serial.println(fanEnd3);
    }
    
    // Lấy cấu hình giới hạn mực nước
    if (server.hasArg("water_level_limit")) {
        waterLevelLimit = server.arg("water_level_limit").toFloat();
        Serial.print("Water Level Limit: ");
        Serial.print(waterLevelLimit);
        Serial.println(" cm");
    }
    
    // Lấy chế độ điều khiển
    if (server.hasArg("control_mode")) {
        controlMode = server.arg("control_mode");
        Serial.print("Chế độ điều khiển: ");
        Serial.println(controlMode);
        if (controlMode == "manual") {
            Serial.println("Chế độ thủ công - Tự động điều khiển đã tắt");
        } else {
            Serial.println("Chế độ tự động - Tự động điều khiển đã bật");
        }
    }
    
    // Trả về trang thành công
    String response = "<!DOCTYPE html><html lang='vi'><head><meta charset='UTF-8'><meta http-equiv='refresh' content='2;url=/'></head>";
    response += "<body style='font-family:Arial;text-align:center;padding:50px;'>";
    response += "<h1 style='color:#4CAF50;'>Cấu hình đã được lưu!</h1>";
    response += "<p>Đang chuyển hướng...</p>";
    response += "<a href='/'>Quay lại</a>";
    response += "</body></html>";
    server.sendHeader("Content-Type", "text/html; charset=utf-8");
    server.send(200, "text/html", response);
    
    Serial.println("Cấu hình đã được cập nhật!");
}

// Xử lý điều khiển GPIO thủ công
void handleControl() {
    if (controlMode != "manual") {
        StaticJsonDocument<128> doc;
        doc["success"] = false;
        doc["message"] = "Chế độ hiện tại không phải thủ công. Vui lòng chuyển sang chế độ thủ công trước.";
        String response;
        serializeJson(doc, response);
        server.send(200, "application/json", response);
        return;
    }
    
    if (!server.hasArg("gpio") || !server.hasArg("state")) {
        StaticJsonDocument<128> doc;
        doc["success"] = false;
        doc["message"] = "Thiếu tham số gpio hoặc state";
        String response;
        serializeJson(doc, response);
        server.send(400, "application/json", response);
        return;
    }
    
    int gpio = server.arg("gpio").toInt();
    int state = server.arg("state").toInt();
    
    // Chỉ cho phép điều khiển GPIO14 và GPIO27
    if (gpio != FAN_GPIO && gpio != PUMP_GPIO) {
        StaticJsonDocument<128> doc;
        doc["success"] = false;
        doc["message"] = "Chỉ cho phép điều khiển GPIO14 và GPIO27";
        String response;
        serializeJson(doc, response);
        server.send(400, "application/json", response);
        return;
    }
    
    // Điều khiển GPIO - Với relay module: LOW = BẬT, HIGH = TẮT
    // state=1 từ web nghĩa là BẬT → digitalWrite LOW
    // state=0 từ web nghĩa là TẮT → digitalWrite HIGH
    int relayState = (state == 1) ? LOW : HIGH;
    digitalWrite(gpio, relayState);
    
    String deviceName = (gpio == FAN_GPIO) ? "Quạt nước" : "Bơm nước";
    Serial.print("[THỦ CÔNG] ");
    Serial.print(deviceName);
    Serial.print(" (GPIO");
    Serial.print(gpio);
    Serial.print(") đã được ");
    Serial.println(state == 1 ? "BẬT" : "TẮT");
    
    // Trả về JSON response (state từ web, không phải relay state)
    StaticJsonDocument<128> doc;
    doc["success"] = true;
    doc["gpio"] = gpio;
    doc["state"] = state; // Trả về state từ web (1=BẬT, 0=TẮT)
    doc["message"] = deviceName + " đã được " + String(state == 1 ? "BẬT" : "TẮT");
    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

// Xử lý API trả về thông tin cấu hình dạng JSON
void handleInfo() {
    StaticJsonDocument<512> doc;
    doc["mac"] = WiFi.macAddress();
    doc["ip"] = WiFi.softAPIP().toString();
    // Phần ESP-NOW đã được comment - không sử dụng nữa
    // doc["text"] = String(sendText);
    // doc["interval"] = sendInterval;
    // doc["min"] = minValue;
    // doc["max"] = maxValue;
    // doc["mult"] = multiplier;
    
    // Thêm thông tin cấu hình DS3231 và thiết bị
    doc["ds3231_datetime"] = ds3231DateTime;
    doc["ds3231_current_time"] = getDS3231DateTime(); // Thời gian hiện tại từ DS3231
    doc["fan_start1"] = fanStart1;
    doc["fan_end1"] = fanEnd1;
    doc["fan_start2"] = fanStart2;
    doc["fan_end2"] = fanEnd2;
    doc["fan_start3"] = fanStart3;
    doc["fan_end3"] = fanEnd3;
    doc["water_level_limit"] = waterLevelLimit;
    doc["control_mode"] = controlMode;
    
    // Thêm trạng thái GPIO hiện tại
    // Với relay: LOW = BẬT (1), HIGH = TẮT (0)
    // Đảo ngược để hiển thị đúng trên web: LOW → 1 (BẬT), HIGH → 0 (TẮT)
    doc["gpio14_state"] = (digitalRead(FAN_GPIO) == LOW) ? 1 : 0;
    doc["gpio27_state"] = (digitalRead(PUMP_GPIO) == LOW) ? 1 : 0;
    
    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

// Xử lý endpoint hiển thị thời gian hiện tại từ DS3231
void handleTime() {
    String currentTime = getDS3231DateTime();
    String currentTimeOnly = getDS3231Time();
    
    if (currentTime.length() == 0) {
        server.send(500, "text/plain", "Lỗi: Không thể đọc thời gian từ DS3231");
        return;
    }
    
    // In ra Serial Monitor
    printDS3231Time();
    
    // Trả về JSON với thông tin thời gian chi tiết
    StaticJsonDocument<256> doc;
    doc["datetime"] = currentTime;
    doc["time"] = currentTimeOnly;
    
    // Thêm thông tin chi tiết
    if (rtc.begin()) {
        DateTime now = rtc.now();
        doc["year"] = now.year();
        doc["month"] = now.month();
        doc["day"] = now.day();
        doc["hour"] = now.hour();
        doc["minute"] = now.minute();
        doc["second"] = now.second();
        doc["day_of_week"] = now.dayOfTheWeek();
    }
    
    String response;
    serializeJson(doc, response);
    server.sendHeader("Content-Type", "application/json");
    server.send(200, "application/json", response);
}

void setup() {
    // Khởi tạo Serial Monitor
    Serial.begin(115200);
    delay(1000);
    
    // Thiết lập ESP32 ở chế độ AP + STA (vừa Access Point vừa Station)
    WiFi.mode(WIFI_AP_STA);
    
    // Khởi tạo WiFi AP
    WiFi.softAP(ssid, password);
    IPAddress IP = WiFi.softAPIP();
    Serial.print("WiFi AP đã khởi động. IP: ");
    Serial.println(IP);
    Serial.print("SSID: ");
    Serial.println(ssid);
    Serial.print("Password: ");
    Serial.println(password);
    
    // In địa chỉ MAC của Device
    Serial.print("Địa chỉ MAC của Device: ");
    Serial.println(WiFi.macAddress());
    
    // Thiết lập WiFi channel (quan trọng cho ESP-NOW)
    WiFi.channel(1);
    
    // Khởi tạo GPIO (sau khi WiFi đã khởi động)
    pinMode(FAN_GPIO, OUTPUT);  // GPIO14 - Quạt nước
    pinMode(PUMP_GPIO, OUTPUT);  // GPIO27 - Bơm nước
    digitalWrite(FAN_GPIO,HIGH);
    digitalWrite(PUMP_GPIO, HIGH);
    Serial.println("GPIO đã khởi tạo: GPIO14 (Quạt), GPIO27 (Bơm)");
    
    // Khởi tạo HC-SR04
    pinMode(HC_SR04_TRIG, OUTPUT);
    pinMode(HC_SR04_ECHO, INPUT);
    digitalWrite(HC_SR04_TRIG, LOW);
    Serial.println("HC-SR04 đã khởi tạo: TRIG=GPIO4, ECHO=GPIO16");
    
    // Khởi tạo DS3231 RTC (sau khi WiFi đã khởi động)
    Wire.begin(DS3231_SDA, DS3231_SCL);
    delay(100); // Đợi I2C ổn định
    Serial.println("Đang khởi tạo DS3231...");
    Serial.print("I2C SDA: GPIO"); Serial.println(DS3231_SDA);
    Serial.print("I2C SCL: GPIO"); Serial.println(DS3231_SCL);
    
    if (rtc.begin()) {
        Serial.println("DS3231 đã khởi tạo thành công!");
        delay(100);
        // In thông tin thời gian chi tiết
        printDS3231Time();
    } else {
        Serial.println("Lỗi: Không tìm thấy DS3231!");
        Serial.println("Kiểm tra kết nối I2C: SDA=GPIO" + String(DS3231_SDA) + ", SCL=GPIO" + String(DS3231_SCL));
    }
    
    // Khởi tạo ESP-NOW - Đã được comment vì không sử dụng nữa
    // if (esp_now_init() != ESP_OK) {
    //     Serial.println("Lỗi khởi tạo ESP-NOW");
    //     return;
    // }
    
    // Đăng ký callback gửi dữ liệu - ESP-NOW đã được comment
    // esp_now_register_send_cb(OnDataSent);
    
    // Đăng ký peer - ESP-NOW đã được comment
    // esp_now_peer_info_t peerInfo;
    // memcpy(peerInfo.peer_addr, broadcastAddress, 6);
    // peerInfo.channel = 1;  // Phải cùng channel với WiFi
    // peerInfo.encrypt = false;
    // peerInfo.ifidx = WIFI_IF_STA;  // Quan trọng: chỉ định interface STA cho ESP-NOW
    
    // Thêm peer - ESP-NOW đã được comment
    // if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    //     Serial.println("Không thể thêm peer");
    //     return;
    // }
    
    // Đăng ký callback nhận dữ liệu - ESP-NOW đã được comment
    // esp_now_register_recv_cb(OnDataRecv);
    
    // Khởi động DNS Server cho Captive Portal
    dnsServer.start(53, "*", IP);  // Redirect tất cả domain về IP của ESP32
    Serial.println("DNS Server đã khởi động (Captive Portal)");
    
    // Khởi động Web Server
    server.on("/", handleRoot);
    server.on("/save", HTTP_POST, handleSave);  // FIX: chỉ định HTTP_POST method
    server.on("/info", handleInfo);
    server.on("/time", handleTime);  // Endpoint để xem thời gian hiện tại từ DS3231
    server.on("/control", handleControl);  // Endpoint để điều khiển GPIO thủ công
    
    // Xử lý các endpoint phổ biến của Captive Portal
    // Android - generate_204: Trả về HTML để trigger portal
    server.on("/generate_204", []() {
        server.sendHeader("Content-Type", "text/html");
        server.send(200, "text/html", "<!DOCTYPE html><html><head><meta http-equiv='refresh' content='0;url=/'></head><body></body></html>");
    });
    server.on("/gen_204", []() {
        server.sendHeader("Content-Type", "text/html");
        server.send(200, "text/html", "<!DOCTYPE html><html><head><meta http-equiv='refresh' content='0;url=/'></head><body></body></html>");
    });
    
    // iOS - hotspot-detect.html: Trả về HTML với redirect
    server.on("/hotspot-detect.html", []() {
        server.sendHeader("Content-Type", "text/html");
        server.send(200, "text/html", "<!DOCTYPE html><html><head><meta http-equiv='refresh' content='0;url=/'></head><body></body></html>");
    });
    
    // Windows - connecttest.txt: Trả về HTML để trigger portal
    server.on("/connecttest.txt", []() {
        server.sendHeader("Content-Type", "text/html");
        server.send(200, "text/html", "<!DOCTYPE html><html><head><meta http-equiv='refresh' content='0;url=/'></head><body></body></html>");
    });
    
    // Các endpoint khác
    server.on("/success.txt", []() {
        server.sendHeader("Content-Type", "text/html");
        server.send(200, "text/html", "<!DOCTYPE html><html><head><meta http-equiv='refresh' content='0;url=/'></head><body></body></html>");
    });
    
    // Redirect endpoint
    server.on("/redirect", []() {
        server.sendHeader("Location", "/", true);
        server.send(302, "text/plain", "");
    });
    
    server.onNotFound(handleNotFound);  // Xử lý các request không tồn tại
    server.begin();
    Serial.println("Web Server đã khởi động!");
    
    Serial.println("Device đã sẵn sàng!");
    Serial.println("Kết nối WiFi: " + String(ssid));
    Serial.println("Trang web sẽ tự động mở khi kết nối WiFi!");
    Serial.println("Truy cập: http://" + IP.toString());
    Serial.println("Đang chờ dữ liệu từ Float...");
}

// unsigned long lastSendTime = 0;  // ESP-NOW đã được comment - không sử dụng nữa
unsigned long lastSensorCheck = 0;
unsigned long lastTimePrint = 0;
const unsigned long SENSOR_CHECK_INTERVAL = 1000; // Kiểm tra sensor mỗi 1 giây
const unsigned long TIME_PRINT_INTERVAL = 5000; // In thời gian mỗi 5 giây

void loop() {
    // Xử lý DNS requests cho Captive Portal
    dnsServer.processNextRequest();
    
    // Xử lý các request từ web server
    server.handleClient();
    
    // Kiểm tra sensor và điều khiển thiết bị mỗi SENSOR_CHECK_INTERVAL
    // CHỈ tự động điều khiển khi ở chế độ TỰ ĐỘNG
    unsigned long currentMillis = millis();
    if (currentMillis - lastSensorCheck >= SENSOR_CHECK_INTERVAL) {
        lastSensorCheck = currentMillis;
        
        // Chỉ tự động điều khiển khi ở chế độ tự động
        if (controlMode == "auto") {
            // Đọc thời gian từ DS3231
            String currentTime = getDS3231Time();
            if (currentTime.length() > 0) {
                // Kiểm tra và điều khiển quạt nước (GPIO14) theo thời gian
                if (isFanTime(currentTime)) {
                    digitalWrite(FAN_GPIO, LOW); // Bật quạt
                    Serial.print("[TỰ ĐỘNG] Quạt nước BẬT - Thời gian: ");
                    Serial.println(currentTime);
                } else {
                    digitalWrite(FAN_GPIO, HIGH);  // Tắt quạt
                    Serial.println("[TỰ ĐỘNG] Quạt nước TẮT");
                }
            }
            
            // Đọc mực nước từ HC-SR04 và điều khiển bơm
            float waterLevel = readWaterLevel();
            if (waterLevel > 0) {
                Serial.print("[TỰ ĐỘNG] Mực nước: ");
                Serial.print(waterLevel);
                Serial.println(" cm");
                
                // Kiểm tra và điều khiển bơm nước (GPIO27) theo mực nước
                checkWaterPump(waterLevel);
            }
        } else {
            // Ở chế độ thủ công, không tự động điều khiển
            // GPIO sẽ được điều khiển qua web interface
        }
    }
    
    // In thời gian ra log định kỳ
    if (currentMillis - lastTimePrint >= TIME_PRINT_INTERVAL) {
        lastTimePrint = currentMillis;
        String currentDateTime = getDS3231DateTime();
        if (currentDateTime.length() > 0) {
            Serial.print("[LOG] Thời gian DS3231: ");
            Serial.println(currentDateTime);
        } else {
            Serial.println("[LOG] Lỗi: Không thể đọc thời gian từ DS3231!");
        }
    }
    
    // Gửi dữ liệu qua ESP-NOW theo interval đã cấu hình
    // if (currentMillis - lastSendTime >= sendInterval) {
    //     lastSendTime = currentMillis;
        
    //     // Chuẩn bị dữ liệu để gửi với cấu hình từ web
    //     strcpy(myData.text, sendText);
    //     myData.value = random(minValue, maxValue);
    //     myData.floatValue = multiplier * random(1, 100);
        
    //     // Gửi dữ liệu qua ESP-NOW
    //     esp_err_t result = esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
        
    //     if (result == ESP_OK) {
    //         Serial.println("Gửi thành công!");
    //     } else {
    //         Serial.println("Lỗi gửi dữ liệu");
    //     }
    // }
}