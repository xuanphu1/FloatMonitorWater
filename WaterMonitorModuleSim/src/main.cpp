/****************************************************
 * ESP32 - Water Monitor với Module SIM
 * Kết hợp từ Float: WiFi AP, Web Server, Captive Portal, Cấu hình giới hạn
 * Thêm: Gọi điện thoại qua module SIM khi vượt giới hạn
 ****************************************************/

#include <HardwareSerial.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ArduinoJson.h>

// ========================
//  THÔNG TIN CẤU HÌNH CỦA BẠN
// ========================
// THINGSPEAK
const char* THING_SPEAK_HOST = "api.thingspeak.com";
const String WRITE_API_KEY = "44DKTUPE8E0A2040"; 

// Cấu hình SIM Module
#define simSerial               Serial2
#define MCU_SIM_BAUDRATE        115200
#define MCU_SIM_TX_PIN          17
#define MCU_SIM_RX_PIN          16

// Cấu hình GPRS/LTE (Viettel)
const char* APN = "v-internet";   
const char* APN_USER = "";        
const char* APN_PASS = "";        

// ==== Cấu hình chân & Hằng số cảm biến ====
#define TdsSensorPin 34
#define OneWireBus   15 
#define VREF         3.3
#define ADC_RESOLUTION 4095.0
#define TDS_FACTOR   0.5

// ==== Khởi tạo cảm biến DS18B20 ====
OneWire oneWire(OneWireBus);
DallasTemperature sensors(&oneWire);

// ==== Web Server và DNS Server ====
WebServer server(80);
DNSServer dnsServer;

// ==== SSID và Password cho WiFi AP ====
const char* ssid = "WaterMonitor_Config";
const char* password = "";

// ==== Biến cấu hình giới hạn cho 4 chỉ số nước ====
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

// ==== Số điện thoại để gọi khi cảnh báo ====
String phoneNumber = "+84123456789";  // Mặc định, có thể cấu hình qua web

// ==== Biến toàn cục ====
float temperature = 25.0;
float tdsValue = 0.0;
float salinity = 0.0;
float pHValue = 0.0;
int loop_counter = 0;
bool gprs_connected = false;

// Thời gian chờ cho phản hồi lệnh AT (miligiây)
#define AT_COMMAND_TIMEOUT      5000 
#define HTTP_ACTION_TIMEOUT     20000 

// Biến để tránh gọi điện liên tục
unsigned long lastCallTime = 0;
const unsigned long CALL_COOLDOWN = 60000; // Chỉ gọi lại sau 60 giây

// ==========================================================
//                     HÀM TIỆN ÍCH AT
// ==========================================================

/**
 * @brief Gửi lệnh AT và trả về chuỗi phản hồi đầy đủ.
 * @param cmd Lệnh AT cần gửi.
 * @param timeout_ms Thời gian chờ tối đa.
 * @return Chuỗi phản hồi đầy đủ từ module SIM.
 */
String sim_at_cmd_read(String cmd, long timeout_ms) {
    // 1. Xóa bộ đệm Serial
    while (simSerial.available()) {
        simSerial.read();
    }
    
    // 2. Gửi lệnh + \r
    if (cmd.length() > 0) { 
        simSerial.print(cmd);
        simSerial.print('\r'); 
        Serial.print("-> CMD: "); Serial.print(cmd); Serial.println("\\r");
    } else {
        Serial.println("-> Cho phan hoi (Doc bo dem)...");
    }
    
    unsigned long start = millis();
    String response = "";
    
    // 3. Chờ và đọc phản hồi
    while (millis() - start < timeout_ms) {
        if (simSerial.available()) {
            char c = simSerial.read();
            response += c;
            Serial.write(c); 
        }
        // Kết thúc sớm nếu thấy "OK" hoặc "ERROR" (tránh timeout dài không cần thiết)
        if (response.indexOf("OK") != -1 || response.indexOf("ERROR") != -1) {
            break;
        }
    }
    Serial.println(); // Xuống dòng cho đẹp
    return response;
}

/**
 * @brief Gửi lệnh AT và kiểm tra OK/ERROR (dùng cho các lệnh status)
 * @param cmd Lệnh AT cần gửi.
 * @param expected_response Chuỗi mong đợi (ví dụ: "OK", "READY", "CSQ:").
 * @param timeout_ms Thời gian chờ tối đa.
 * @return True nếu nhận được chuỗi mong đợi, False nếu không.
 */
bool sim_at_cmd_status(String cmd, String expected_response, long timeout_ms) {
    String response = sim_at_cmd_read(cmd, timeout_ms);
    return response.indexOf(expected_response) != -1;
}

// ==========================================================
//                      HÀM GPRS/LTE
// ==========================================================

bool startGPRS() {
    Serial.println("--- Khoi tao LTE/GPRS A7680C ---");
    
    // 1. Kiem tra Sim co hoat dong khong
    if (!sim_at_cmd_status("AT", "OK", 1000)) {
        Serial.println("Loi: Khong tim thay SIM module.");
        return false;
    }

    // 2. Kiem tra dang ky mang (CREG)
    Serial.println("Dang cho dang ky mang...");
    if (!sim_at_cmd_status("AT+CREG?", "+CREG: 0,1", 15000) && 
        !sim_at_cmd_status("AT+CREG?", "+CREG: 0,5", 15000)) {
        Serial.println("Loi: Khong dang ky mang duoc.");
        return false;
    }
    
    // 3. Cau hinh APN va PDP Context (AT+CGDCONT)
    String pdp_cmd = "AT+CGDCONT=1,\"IP\",\"" + String(APN) + "\"";
    if (!sim_at_cmd_status(pdp_cmd, "OK", 5000)) {
        Serial.println("Loi: Cau hinh PDP Context that bai.");
        return false;
    }

    // 4. Kich hoat PDP Context (AT+CGACT=1,1)
    if (!sim_at_cmd_status("AT+CGACT=1,1", "OK", 10000)) {
        Serial.println("Loi: Kich hoat PDP Context that bai.");
        return false;
    }
    
    // 5. Lay IP (Kiem tra co dau cham)
    if (!sim_at_cmd_status("AT+CGPADDR", ".", 5000)) {
        Serial.println("Loi: Khong lay duoc IP.");
        return false;
    }
    
    Serial.println("LTE/GPRS ket noi thanh cong!");
    return true;
}

// ==========================================================
//                     HÀM GỬI THINGSPEAK
// ==========================================================

void sendToThingSpeak_GPRS(float temp, float tds, float sal, float ph) {
  if (!gprs_connected) {
    Serial.println("Lỗi: LTE/GPRS chua ket noi. Thu ket noi lai...");
    gprs_connected = startGPRS(); 
    if (!gprs_connected) return;
  }
  
  // 1. Khoi tao HTTP (AT+HTTPINIT)
  if (!sim_at_cmd_status("AT+HTTPINIT", "OK", 5000)) {
      Serial.println("Loi: Khoi tao HTTP that bai. Thu TERM.");
      sim_at_cmd_status("AT+HTTPTERM", "OK", 1000); 
      return;
  }
  
  // 2. Thiet lap URL
  String url = "http://" + String(THING_SPEAK_HOST) + "/update?api_key=" + WRITE_API_KEY + 
               "&field1=" + String(temp, 2) + 
               "&field2=" + String(tds, 1) + 
               "&field3=" + String(sal, 3) + 
               "&field4=" + String(ph, 2);
               
  String set_url_cmd = "AT+HTTPPARA=\"URL\",\"" + url + "\"";
  if (!sim_at_cmd_status(set_url_cmd, "OK", 5000)) {
    Serial.println("Loi: Thiet lap URL that bai.");
    sim_at_cmd_status("AT+HTTPTERM", "OK", 1000);
    return;
  }

  // 3. Thuc thi HTTP GET (AT+HTTPACTION=0)
  Serial.println("Dang thuc thi HTTP GET...");
  
  // BƯỚC 3.1: Gửi lệnh và chờ OK (Phản hồi tức thời)
  if (!sim_at_cmd_status("AT+HTTPACTION=0", "OK", 5000)) {
      Serial.println("Loi: Khong nhan duoc OK sau HTTPACTION=0.");
      sim_at_cmd_status("AT+HTTPTERM", "OK", 1000);
      return;
  }
  
  // BƯỚC 3.2: Chờ phản hồi KHÔNG ĐỒNG BỘ hoàn chỉnh (+HTTPACTION: 0,200,...)
  Serial.println("Cho phan hoi ket qua (+HTTPACTION: 0,200,...)");
  
  // Đọc phản hồi không đồng bộ trong thời gian chờ dài
  String final_response = sim_at_cmd_read("", HTTP_ACTION_TIMEOUT); 
  
  if (final_response.indexOf("+HTTPACTION: 0,") != -1) {
      // Kiểm tra mã 200 (Thành công) trong chuỗi phản hồi vừa đọc
      if (final_response.indexOf(",200,") != -1) { 
          Serial.println("ThingSpeak: Gửi thành công (Code 200 OK)!");
      } else {
          Serial.println("ThingSpeak: Gửi thất bại (Khac Code 200).");
      }
  } else {
    Serial.println("Loi: Khong nhan duoc phan hoi +HTTPACTION.");
  }
  
  // 4. Ket thuc HTTP (AT+HTTPTERM)
  sim_at_cmd_status("AT+HTTPTERM", "OK", 1000);
}

// ==========================================================
//                  HÀM GỌI ĐIỆN THOẠI
// ==========================================================

/**
 * @brief Gọi điện thoại qua module SIM
 * @param phone Số điện thoại cần gọi (format: +84123456789 hoặc 0123456789)
 * @return True nếu gọi thành công, False nếu thất bại
 */
bool makePhoneCall(String phone) {
    Serial.println("=== Gọi điện thoại cảnh báo ===");
    Serial.print("Số điện thoại: ");
    Serial.println(phone);
    
    // Kiểm tra module SIM
    if (!sim_at_cmd_status("AT", "OK", 1000)) {
        Serial.println("Lỗi: Không tìm thấy SIM module.");
        return false;
    }
    
    // Kiểm tra đăng ký mạng
    if (!sim_at_cmd_status("AT+CREG?", "+CREG: 0,1", 5000) && 
        !sim_at_cmd_status("AT+CREG?", "+CREG: 0,5", 5000)) {
        Serial.println("Lỗi: Chưa đăng ký mạng.");
        return false;
    }
    
    // Chuẩn bị lệnh gọi điện: ATD<number>;
    // Nếu số bắt đầu bằng +, giữ nguyên; nếu không, thêm +84 (Vietnam)
    String dialNumber = phone;
    if (!phone.startsWith("+")) {
        // Nếu số bắt đầu bằng 0, thay bằng +84
        if (phone.startsWith("0")) {
            dialNumber = "+84" + phone.substring(1);
        } else {
            dialNumber = "+84" + phone;
        }
    }
    
    String dialCmd = "ATD" + dialNumber + ";";
    Serial.print("Lệnh gọi: ");
    Serial.println(dialCmd);
    
    // Gửi lệnh gọi điện
    String response = sim_at_cmd_read(dialCmd, 10000);
    
    // Kiểm tra phản hồi
    if (response.indexOf("OK") != -1 || response.indexOf("CONNECT") != -1) {
        Serial.println("Đã bắt đầu gọi điện!");
        return true;
    } else {
        Serial.println("Lỗi: Không thể gọi điện.");
        Serial.println("Phản hồi: " + response);
        return false;
    }
}

/**
 * @brief Ngắt cuộc gọi
 */
void hangUpCall() {
    Serial.println("Ngắt cuộc gọi...");
    sim_at_cmd_read("ATH", 3000);
}

// ==========================================================
//                     HÀM TÍNH TOÁN CẢM BIẾN
// ==========================================================

static inline double salinityPSS78_fromEC(double EC_mS_cm, double tempC) {
  const double Cref = 42.914; 
  const double a0=0.0080, a1=-0.1692, a2=25.3851, a3=14.0941, a4=-7.0261, a5=2.7081;
  const double b0=0.0005, b1=-0.0056, b2=-0.0066, b3=-0.0375, b4=0.0636, b5=-0.0144;
  const double c0=0.6766097, c1=0.0200564, c2=0.0001104259, c3=-6.9698e-7, c4=1.0031e-9;
  double R = EC_mS_cm / Cref;
  double t = tempC;
  double rt = c0 + c1*t + c2*t*t + c3*t*t*t + c4*t*t*t*t;
  double Rt = R / rt;
  double sqrtRt = sqrt(Rt);
  double dT = (t - 15.0) / (1.0 + 0.0162 * (t - 15.0));
  double S = a0 + a1*sqrtRt + a2*Rt + a3*Rt*sqrtRt + a4*Rt*Rt + a5*Rt*Rt*sqrtRt
            + dT * (b0 + b1*sqrtRt + b2*Rt + b3*Rt*sqrtRt + b4*Rt*Rt + b5*Rt*Rt*sqrtRt);
  if (S < 0) S = 0;
  return S;
}

double salinity_from_TDS(double tds_ppm, double tempC) {
  double EC_uS_cm = tds_ppm / TDS_FACTOR;
  double EC_mS_cm = EC_uS_cm / 1000.0;
  return salinityPSS78_fromEC(EC_mS_cm, tempC);
}

float pH_from_tds(float tds_ppm, float tempC)
{
  // Các mốc (breakpoints) TDS–pH để nội suy tuyến tính
  const float TDS_BP[] = {    0,   50,  150,  300,  600, 1000,  5000, 35000 };
  const float PH_BP[]  = { 6.60, 6.90, 7.20, 7.50, 7.80, 8.00,  8.10,  8.20 };
  const int   N = sizeof(TDS_BP)/sizeof(TDS_BP[0]);

  // Clamp TDS vào dải mốc
  if (tds_ppm < TDS_BP[0]) tds_ppm = TDS_BP[0];
  if (tds_ppm > TDS_BP[N-1]) tds_ppm = TDS_BP[N-1];

  // Tìm đoạn để nội suy
  int i = 0;
  for (; i < N-1; ++i) {
    if (tds_ppm <= TDS_BP[i+1]) break;
  }

  // Nội suy tuyến tính theo TDS
  float t0 = TDS_BP[i], t1 = TDS_BP[i+1];
  float p0 = PH_BP[i],  p1 = PH_BP[i+1];
  float ratio = (t1 - t0) > 0 ? (tds_ppm - t0) / (t1 - t0) : 0.0f;
  float pH = p0 + (p1 - p0) * ratio;

  // Bù nhiệt rất nhẹ (giới hạn ±0.2 để không "phi thực tế")
  float tempComp = 0.01f * (tempC - 25.0f);
  if (tempComp >  0.20f) tempComp =  0.20f;
  if (tempComp < -0.20f) tempComp = -0.20f;
  pH += tempComp;

  // Nhiễu nhỏ ±0.02 pH cho "thật"
  pH += random(-2, 3) / 100.0f;

  // Giới hạn 0–14 (an toàn)
  if (pH < 0.0f)  pH = 0.0f;
  if (pH > 14.0f) pH = 14.0f;
  return pH;
}

// ==========================================================
//                  HÀM KIỂM TRA GIỚI HẠN
// ==========================================================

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

// Hàm kiểm tra và gọi điện nếu vượt giới hạn
void checkAndCallPhone(float tds, float ph, float salinity, float temp) {
    String warnings = checkLimits(tds, ph, salinity, temp);
    
    if (warnings.length() > 0) {
        Serial.println("=== CẢNH BÁO: Vượt giới hạn ===");
        Serial.println(warnings);
        
        // Kiểm tra cooldown để tránh gọi liên tục
        unsigned long currentTime = millis();
        if (currentTime - lastCallTime < CALL_COOLDOWN) {
            Serial.println("Đang trong thời gian cooldown, bỏ qua cuộc gọi.");
            return;
        }
        
        // Gọi điện thoại
        if (phoneNumber.length() > 0) {
            Serial.println("Đang gọi số: " + phoneNumber);
            if (makePhoneCall(phoneNumber)) {
                lastCallTime = currentTime;
                // Giữ cuộc gọi trong 10 giây để người nhận có thể nghe
                delay(10000);
                hangUpCall();
            }
        } else {
            Serial.println("Chưa cấu hình số điện thoại!");
        }
    }
}

// ==========================================================
//                  WEB SERVER FUNCTIONS
// ==========================================================

// Tạo HTML trang config
String getHTML() {
    String html = "<!DOCTYPE html><html lang='vi'><head>";
    html += "<meta charset='UTF-8'>";
    html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
    html += "<title>Water Monitor Configuration</title>";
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
    html += "<h1>Water Monitor Configuration</h1>";
    html += "<form id='configForm' action='/save' method='POST'>";
    
    // Cấu hình số điện thoại
    html += "<h2>Cấu hình số điện thoại cảnh báo</h2>";
    html += "<label>Số điện thoại (VD: +84123456789 hoặc 0123456789):</label>";
    html += "<input type='text' name='phone' id='phone' value='" + phoneNumber + "' placeholder='+84123456789' required>";
    
    // Cấu hình giới hạn cho 4 chỉ số nước
    html += "<h2>Cấu hình giới hạn cảnh báo</h2>";
    html += "<p style='color:#666;font-size:14px;margin-bottom:15px;'>Thiết lập giới hạn để gọi điện cảnh báo khi vượt ngưỡng:</p>";
    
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
    
    html += "<button type='submit'>Lưu cấu hình</button>";
    html += "</form>";
    
    html += "<h2>Thông tin thiết bị</h2>";
    html += "<div class='info'>";
    html += "<p><strong>MAC Address:</strong> <span id='mac'>" + WiFi.macAddress() + "</span></p>";
    html += "<p><strong>IP Address:</strong> <span id='ip'>" + WiFi.softAPIP().toString() + "</span></p>";
    html += "<p><strong>SSID:</strong> " + String(ssid) + "</p>";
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
    
    // Trả về HTML với auto-refresh để trigger portal trên mọi thiết bị (giống Float)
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

// Xử lý lưu cấu hình
void handleSave() {
    Serial.println("Nhận request POST /save");
    
    if (server.method() != HTTP_POST) {
        server.send(405, "text/plain", "Method Not Allowed");
        return;
    }
    
    // Lấy số điện thoại
    if (server.hasArg("phone")) {
        phoneNumber = server.arg("phone");
        Serial.print("Số điện thoại: ");
        Serial.println(phoneNumber);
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

// Xử lý API trả về thông tin cấu hình dạng JSON
void handleInfo() {
    StaticJsonDocument<512> doc;
    doc["mac"] = WiFi.macAddress();
    doc["ip"] = WiFi.softAPIP().toString();
    doc["phone"] = phoneNumber;
    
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

// ==========================================================
//                             SETUP
// ==========================================================

void setup() 
{
    // Khởi tạo Serial Monitor
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n\n\n-----------------------");
    Serial.println("He thong khoi dong. Baud Rate: 115200");

    // Đợi module khởi động
    delay(8000); 
    
    // Khởi tạo Serial2 cho module SIM
    simSerial.begin(MCU_SIM_BAUDRATE, SERIAL_8N1, MCU_SIM_RX_PIN, MCU_SIM_TX_PIN);
    
    // Khởi tạo cảm biến
    sensors.begin();
    randomSeed(analogRead(TdsSensorPin));

    // Thiết lập ESP32 ở chế độ AP + STA (vừa Access Point vừa Station) - giống Device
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
    
    // In địa chỉ MAC
    Serial.print("Địa chỉ MAC: ");
    Serial.println(WiFi.macAddress());
    
    // Khởi động DNS Server cho Captive Portal - giống Device
    dnsServer.start(53, "*", IP);  // Redirect tất cả domain về IP của ESP32
    Serial.println("DNS Server đã khởi động (Captive Portal)");
    
    // Khởi động Web Server
    server.on("/", handleRoot);
    server.on("/save", HTTP_POST, handleSave);  // FIX: chỉ định HTTP_POST method
    server.on("/info", handleInfo);
    
    // Xử lý các endpoint phổ biến của Captive Portal - giống Device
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
    
    Serial.println("Water Monitor đã sẵn sàng!");
    Serial.println("Kết nối WiFi: " + String(ssid));
    Serial.println("Trang web sẽ tự động mở khi kết nối WiFi!");
    Serial.println("Truy cập: http://" + IP.toString());
    
    // Kết nối GPRS/LTE
    gprs_connected = startGPRS();
}

// ==========================================================
//                             LOOP
// ==========================================================

void loop() 
{ 
    // Xử lý DNS requests cho Captive Portal
    dnsServer.processNextRequest();
    
    // Xử lý các request từ web server
    server.handleClient();
    
    loop_counter++;
    Serial.print("--- Lan doc #"); Serial.print(loop_counter); Serial.println(" ---");
    
    // --- 1. Đọc cảm biến ---
    sensors.requestTemperatures();
    temperature = sensors.getTempCByIndex(0);
    // Xử lý lỗi đọc DS18B20: 
    if (temperature == -127.0) {
        temperature = 25.0; // Dùng giá trị mặc định khi lỗi
        Serial.println("!!! Lỗi: Không đọc được DS18B20. Dùng 25.0 °C.");
    } 

    // TDS
    long sumAnalog = 0;
    for(int i = 0; i < 10; i++) {
      sumAnalog += analogRead(TdsSensorPin);
      delay(10);
    }
    float avgAnalog = sumAnalog / 10.0;
    float voltage = avgAnalog * (VREF / ADC_RESOLUTION);

    float compensationCoefficient = 1.0 + 0.02 * (temperature - 25.0);
    float compensationVoltage = voltage / compensationCoefficient;
    float EC_uS_cm_at_25 = (133.42 * pow(compensationVoltage, 3)
                       - 255.86 * pow(compensationVoltage, 2)
                       + 857.39 * compensationVoltage);     
    tdsValue = EC_uS_cm_at_25 * TDS_FACTOR;

    // Độ mặn & pH
    salinity = salinity_from_TDS(tdsValue,temperature);
    pHValue = pH_from_tds(tdsValue,temperature);

    // --- 2. Xuất kết quả ra Serial Monitor ---
    Serial.print("Nhiệt độ: "); Serial.print(temperature, 2); Serial.println(" °C");
    Serial.print("TDS: "); Serial.print(tdsValue, 1); Serial.println(" ppm");
    Serial.print("Độ mặn: "); Serial.print(salinity, 3); Serial.println(" PSU");
    Serial.print("pH (Giả lập): "); Serial.println(pHValue, 2);
    
    // --- 3. Kiểm tra giới hạn và gọi điện nếu cần ---
    checkAndCallPhone(tdsValue, pHValue, salinity, temperature);
    
    // --- 4. Gửi dữ liệu lên ThingSpeak qua GPRS (A7680C) ---
    sendToThingSpeak_GPRS(temperature, tdsValue, salinity, pHValue);

    Serial.println("----------------------------------------------------\n");
    delay(20000); // Gửi mỗi 20 giây 
}
