#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// กำหนดขาอุปกรณ์ (ชุดเดิม)
const int soilPin = 4;    // ขา D0 ของตัววัดความชื้น
const int trig1 = 5;      // Ultrasonic ตัวที่ 1 (ทางเข้า)
const int echo1 = 18;
const int trig2 = 19;     // Ultrasonic ตัวที่ 2 (หลังผ่านแม่เหล็ก)
const int echo2 = 23;

// --- ตั้งค่าเกณฑ์การตรวจจับ (ปรับแก้ได้ตามหน้างาน) ---
const int DIST_THRESHOLD = 10;    // ระยะตรวจจับขยะ (เซนติเมตร) ถ้าน้อยกว่านี้ถือว่า "เจอขยะ (1)"
const int WET_VALUE = 1;          // ค่าจากเซ็นเซอร์ความชื้นที่ถือว่า "เปียก" (ถ้าเซ็นเซอร์คุณเปียกแล้วได้ 0 ให้เปลี่ยนเลขนี้เป็น 0)
const unsigned long CHECK_TIME = 3000; // เวลาติดตามขยะหลังผ่าน U1 (3000 ms = 3 วินาที)

void setup() {
  Serial.begin(115200);
  
  pinMode(soilPin, INPUT);
  pinMode(trig1, OUTPUT);
  pinMode(echo1, INPUT);
  pinMode(trig2, OUTPUT);
  pinMode(echo2, INPUT);

  lcd.init();
  lcd.backlight();
  showStandby();
}

// ฟังก์ชันอ่านระยะทาง (cm)
long readDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  long duration = pulseIn(echoPin, HIGH, 30000);
  if (duration == 0) return 999; // กรณีไม่มีวัตถุในระยะ
  return duration * 0.034 / 2;
}

// หน้าจอสถานะรอรับขยะ
void showStandby() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Smart Bin Ready");
  lcd.setCursor(0, 1);
  lcd.print("Waiting trash...");
}

void loop() {
  long dist1 = readDistance(trig1, echo1);

  // ขั้นที่ 1: เช็กว่ามีขยะผ่าน Ultrasonic 1 หรือไม่
  if (dist1 > 0 && dist1 < DIST_THRESHOLD) {
    
    // แสดงผลว่าได้รับขยะแล้ว (จอ LCD 16x2 ทั่วไปรองรับภาษาอังกฤษ จึงแสดงข้อความสั้นที่เข้าใจง่าย)
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Trash Received!"); // ได้รับขยะ
    lcd.setCursor(0, 1);
    lcd.print("Checking...");
    Serial.println(">>> ได้รับขยะ! กำลังตรวจสอบ...");

    // ตัวแปรบันทึกเหตุการณ์ระหว่างขยะไหลผ่าน (0 = ไม่เจอ, 1 = เจอ)
    int u1_flag = 1; // ผ่าน U1 แล้วแน่นอน
    int u2_flag = 0;
    int wet_flag = 0;

    // ขั้นที่ 2: วนลูปเช็ก U2 และความชื้น ตลอดช่วงเวลา CHECK_TIME (3 วินาที)
    unsigned long startTime = millis();
    while (millis() - startTime < CHECK_TIME) {
      long dist2 = readDistance(trig2, echo2);
      int soilState = digitalRead(soilPin);

      // ถ้าขยะไหลผ่าน U2 ให้จำค่า u2_flag = 1
      if (dist2 > 0 && dist2 < DIST_THRESHOLD) {
        u2_flag = 1;
      }

      // ถ้าตรวจพบความชื้น ให้จำค่า wet_flag = 1
      if (soilState == WET_VALUE) {
        wet_flag = 1;
      }

      delay(50); // อ่านค่าถี่ๆ ทุก 0.05 วินาที เพื่อไม่ให้พลาดจังหวะขยะไหลผ่านเร็ว
    }

    // ขั้นที่ 3: สรุปผลการคัดแยกขยะเมื่อครบเวลา
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("U1:"); lcd.print(u1_flag);
    lcd.print(" U2:"); lcd.print(u2_flag);
    lcd.print(" W:"); lcd.print(wet_flag);

    lcd.setCursor(0, 1);
    if (u1_flag == 1 && u2_flag == 0) {
      // ผ่าน U1 แต่ไม่ถึง U2 (ติดแม่เหล็ก)
      lcd.print("Magnetic Trash");
      Serial.println("ผลลัพธ์: ขยะแม่เหล็ก (Magnetic Trash)");
      
    } else if (u1_flag == 1 && u2_flag == 1 && wet_flag == 1) {
      // ผ่านทั้ง U1, U2 และมีความชื้น
      lcd.print("Wet Trash");
      Serial.println("ผลลัพธ์: ขยะเปียก (Wet Trash)");
      
    } else {
      // ผ่านทั้ง U1, U2 และไม่มีความชื้น
      lcd.print("General Trash");
      Serial.println("ผลลัพธ์: ขยะทั่วไป/แห้ง (General Trash)");
    }

    // ค้างหน้าจอแสดงผลลัพธ์ไว้ 3 วินาที ก่อนกลับสู่หน้าจอพร้อมรับขยะชิ้นถัดไป
    delay(3000);
    showStandby();
  }

  delay(100);
}