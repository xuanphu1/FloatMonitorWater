#include <Arduino.h>
// #include <esp_now.h>  // ESP-NOW đã được comment
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ArduinoJson.h>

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

// Biến cấu hình ESP-NOW - ESP-NOW đã được comment
// unsigned long sendInterval = 2000;  // Khoảng thời gian gửi (ms)
// char sendText[32] = "Hello từ Float";
// int minValue = 0;
// int maxValue = 100;
// float multiplier = 1.2;

// Biến cấu hình giới hạn cho 4 chỉ số nước
// TDS (Total Dissolved Solids) - Tổng chất rắn hòa tan (ppm)
float tdsMin = 0.0;
float tdsMax = 1000.0;

// pH - Độ axit/bazơ (0-14)
float phMin = 6.0;
float phMax = 8.5;

// Độ mặn - Salinity (ppt - parts per thousand)
float salinityMin = 0.0;
float salinityMax = 35.0;

// Nhiệt độ - Temperature (°C)
float tempMin = 15.0;
float tempMax = 35.0;

// SSID và Password cho WiFi AP
const char* ssid = "Float_Config";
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
//     Serial.print("Dữ liệu nhận từ Device: ");
//     Serial.println(myData.text);
//     Serial.print("Giá trị số nguyên: ");
//     Serial.println(myData.value);
//     Serial.print("Giá trị số thực: ");
//     Serial.println(myData.floatValue);
//     Serial.println();
// }
// Địa chỉ MAC của Device - ESP-NOW đã được comment
// uint8_t broadcastAddress[] = {0x78, 0x1C, 0x3C, 0xB7, 0xD1, 0x90}; // Broadcast address

// Tạo HTML trang config
String getHTML() {
    String html = "<!DOCTYPE html><html lang='vi'><head>";
    html += "<meta charset='UTF-8'>";
    html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
    html += "<title>Float Configuration</title>";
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
    html += "<h1>Float Configuration</h1>";
    html += "<form id='configForm' action='/save' method='POST'>";
    // ESP-NOW config đã được comment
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
    html += "<button type='submit'>Lưu cấu hình</button>";
    html += "</form>";
    html += "<h2>Cấu hình giới hạn cảnh báo SMS</h2>";
    html += "<p style='color:#666;font-size:14px;margin-bottom:15px;'>Thiết lập giới hạn để gửi SMS cảnh báo khi vượt ngưỡng:</p>";
    
    // TDS
    html += "<label>TDS - Tổng chất rắn hòa tan (ppm):</label>";
    html += "<div style='display:flex;gap:10px;'>";
    html += "<input type='number' step='0.1' name='tds_min' placeholder='Min' value='" + String(tdsMin) + "' style='flex:1;' required>";
    html += "<input type='number' step='0.1' name='tds_max' placeholder='Max' value='" + String(tdsMax) + "' style='flex:1;' required>";
    html += "</div>";
    
    // pH
    html += "<label>pH - Độ axit/bazơ (0-14):</label>";
    html += "<div style='display:flex;gap:10px;'>";
    html += "<input type='number' step='0.1' name='ph_min' placeholder='Min' value='" + String(phMin) + "' min='0' max='14' style='flex:1;' required>";
    html += "<input type='number' step='0.1' name='ph_max' placeholder='Max' value='" + String(phMax) + "' min='0' max='14' style='flex:1;' required>";
    html += "</div>";
    
    // Độ mặn
    html += "<label>Độ mặn - Salinity (ppt):</label>";
    html += "<div style='display:flex;gap:10px;'>";
    html += "<input type='number' step='0.1' name='salinity_min' placeholder='Min' value='" + String(salinityMin) + "' style='flex:1;' required>";
    html += "<input type='number' step='0.1' name='salinity_max' placeholder='Max' value='" + String(salinityMax) + "' style='flex:1;' required>";
    html += "</div>";
    
    // Nhiệt độ
    html += "<label>Nhiệt độ - Temperature (°C):</label>";
    html += "<div style='display:flex;gap:10px;'>";
    html += "<input type='number' step='0.1' name='temp_min' placeholder='Min' value='" + String(tempMin) + "' style='flex:1;' required>";
    html += "<input type='number' step='0.1' name='temp_max' placeholder='Max' value='" + String(tempMax) + "' style='flex:1;' required>";
    html += "</div>";
    
    html += "<h2>Thông tin thiết bị</h2>";
    html += "<div class='info'>";
    html += "<p><strong>MAC Address:</strong> <span id='mac'>" + WiFi.macAddress() + "</span></p>";
    html += "<p><strong>IP Address:</strong> <span id='ip'>" + WiFi.softAPIP().toString() + "</span></p>";
    html += "<p><strong>SSID:</strong> Float_Config</p>";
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

// Xử lý lưu cấu hình - FIX: chỉ định HTTP_POST method
void handleSave() {
    Serial.println("Nhận request POST /save");
    
    if (server.method() != HTTP_POST) {
        server.send(405, "text/plain", "Method Not Allowed");
        return;
    }
    
    // Lấy dữ liệu từ form POST
    if (server.hasArg("text")) {
        String textArg = server.arg("text");
        textArg.toCharArray(sendText, 32);
        Serial.print("Text: ");
        Serial.println(sendText);
    }
    if (server.hasArg("interval")) {
        sendInterval = server.arg("interval").toInt();
        Serial.print("Interval: ");
        Serial.println(sendInterval);
    }
    if (server.hasArg("min")) {
        minValue = server.arg("min").toInt();
        Serial.print("Min: ");
        Serial.println(minValue);
    }
    if (server.hasArg("max")) {
        maxValue = server.arg("max").toInt();
        Serial.print("Max: ");
        Serial.println(maxValue);
    }
    if (server.hasArg("mult")) {
        multiplier = server.arg("mult").toFloat();
        Serial.print("Multiplier: ");
        Serial.println(multiplier);
    }
    
    // Lấy cấu hình giới hạn cho 4 chỉ số nước
    if (server.hasArg("tds_min")) {
        tdsMin = server.arg("tds_min").toFloat();
        Serial.print("TDS Min: ");
        Serial.println(tdsMin);
    }
    if (server.hasArg("tds_max")) {
        tdsMax = server.arg("tds_max").toFloat();
        Serial.print("TDS Max: ");
        Serial.println(tdsMax);
    }
    if (server.hasArg("ph_min")) {
        phMin = server.arg("ph_min").toFloat();
        Serial.print("pH Min: ");
        Serial.println(phMin);
    }
    if (server.hasArg("ph_max")) {
        phMax = server.arg("ph_max").toFloat();
        Serial.print("pH Max: ");
        Serial.println(phMax);
    }
    if (server.hasArg("salinity_min")) {
        salinityMin = server.arg("salinity_min").toFloat();
        Serial.print("Salinity Min: ");
        Serial.println(salinityMin);
    }
    if (server.hasArg("salinity_max")) {
        salinityMax = server.arg("salinity_max").toFloat();
        Serial.print("Salinity Max: ");
        Serial.println(salinityMax);
    }
    if (server.hasArg("temp_min")) {
        tempMin = server.arg("temp_min").toFloat();
        Serial.print("Temperature Min: ");
        Serial.println(tempMin);
    }
    if (server.hasArg("temp_max")) {
        tempMax = server.arg("temp_max").toFloat();
        Serial.print("Temperature Max: ");
        Serial.println(tempMax);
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

// Hàm kiểm tra giới hạn và trả về thông báo cảnh báo
String checkLimits(float tds, float ph, float salinity, float temp) {
    String warnings = "";
    
    if (tds < tdsMin || tds > tdsMax) {
        warnings += "TDS: " + String(tds) + " ppm (Giới hạn: " + String(tdsMin) + "-" + String(tdsMax) + " ppm)\n";
    }
    if (ph < phMin || ph > phMax) {
        warnings += "pH: " + String(ph) + " (Giới hạn: " + String(phMin) + "-" + String(phMax) + ")\n";
    }
    if (salinity < salinityMin || salinity > salinityMax) {
        warnings += "Độ mặn: " + String(salinity) + " ppt (Giới hạn: " + String(salinityMin) + "-" + String(salinityMax) + " ppt)\n";
    }
    if (temp < tempMin || temp > tempMax) {
        warnings += "Nhiệt độ: " + String(temp) + "°C (Giới hạn: " + String(tempMin) + "-" + String(tempMax) + "°C)\n";
    }
    
    return warnings;
}

// Hàm kiểm tra và gửi SMS nếu vượt giới hạn (sẽ được tích hợp với module 4G)
void checkAndSendSMS(float tds, float ph, float salinity, float temp) {
    String warnings = checkLimits(tds, ph, salinity, temp);
    
    if (warnings.length() > 0) {
        Serial.println("=== CẢNH BÁO: Vượt giới hạn ===");
        Serial.println(warnings);
        Serial.println("Cần gửi SMS cảnh báo!");
        
        // TODO: Tích hợp với module 4G để gửi SMS
        // Ví dụ: sendSMS("+84123456789", "Cảnh báo: " + warnings);
    }
}

// Xử lý API trả về thông tin cấu hình dạng JSON
void handleInfo() {
    StaticJsonDocument<512> doc;
    doc["mac"] = WiFi.macAddress();
    doc["ip"] = WiFi.softAPIP().toString();
    doc["text"] = String(sendText);
    doc["interval"] = sendInterval;
    doc["min"] = minValue;
    doc["max"] = maxValue;
    doc["mult"] = multiplier;
    
    // Thêm thông tin giới hạn 4 chỉ số nước
    doc["tds_min"] = tdsMin;
    doc["tds_max"] = tdsMax;
    doc["ph_min"] = phMin;
    doc["ph_max"] = phMax;
    doc["salinity_min"] = salinityMin;
    doc["salinity_max"] = salinityMax;
    doc["temp_min"] = tempMin;
    doc["temp_max"] = tempMax;
    
    String response;
    serializeJson(doc, response);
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
    
    // In địa chỉ MAC của Float
    Serial.print("Địa chỉ MAC của Float: ");
    Serial.println(WiFi.macAddress());
    
    // Thiết lập WiFi channel (quan trọng cho ESP-NOW)
    WiFi.channel(1);
    
    // Khởi tạo ESP-NOW
    if (esp_now_init() != ESP_OK) {
        Serial.println("Lỗi khởi tạo ESP-NOW");
        return;
    }
    
    // Đăng ký callback gửi dữ liệu
    esp_now_register_send_cb(OnDataSent);
    
    // Đăng ký peer
    esp_now_peer_info_t peerInfo;
    memcpy(peerInfo.peer_addr, broadcastAddress, 6);
    peerInfo.channel = 1;  // Phải cùng channel với WiFi
    peerInfo.encrypt = false;
    peerInfo.ifidx = WIFI_IF_STA;  // Quan trọng: chỉ định interface STA cho ESP-NOW
    
    // Thêm peer
    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
        Serial.println("Không thể thêm peer");
        return;
    }
    
    // Đăng ký callback nhận dữ liệu
    esp_now_register_recv_cb(OnDataRecv);
    
    // Khởi động DNS Server cho Captive Portal
    dnsServer.start(53, "*", IP);  // Redirect tất cả domain về IP của ESP32
    Serial.println("DNS Server đã khởi động (Captive Portal)");
    
    // Khởi động Web Server
    server.on("/", handleRoot);
    server.on("/save", HTTP_POST, handleSave);  // FIX: chỉ định HTTP_POST method
    server.on("/info", handleInfo);
    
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
    
    Serial.println("Float đã sẵn sàng!");
    Serial.println("Kết nối WiFi: " + String(ssid));
    Serial.println("Trang web sẽ tự động mở khi kết nối WiFi!");
    Serial.println("Truy cập: http://" + IP.toString());
    // ESP-NOW đã được comment
    // Serial.println("Gửi dữ liệu đến Device...");
}

// unsigned long lastSendTime = 0;  // ESP-NOW đã được comment

void loop() {
    // Xử lý DNS requests cho Captive Portal
    dnsServer.processNextRequest();
    
    // Xử lý các request từ web server
    server.handleClient();
    
    // ESP-NOW đã được comment
    // // Gửi dữ liệu qua ESP-NOW theo interval đã cấu hình
    // unsigned long currentTime = millis();
    // if (currentTime - lastSendTime >= sendInterval) {
    //     lastSendTime = currentTime;
    //     
    //     // Chuẩn bị dữ liệu để gửi với cấu hình từ web
    //     strcpy(myData.text, sendText);
    //     myData.value = random(minValue, maxValue);
    //     myData.floatValue = multiplier * random(1, 100);
    //     
    //     // Gửi dữ liệu qua ESP-NOW
    //     esp_err_t result = esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
    //     
    //     if (result == ESP_OK) {
    //         Serial.println("Gửi thành công!");
    //     } else {
    //         Serial.println("Lỗi gửi dữ liệu");
    //     }
    // }
}