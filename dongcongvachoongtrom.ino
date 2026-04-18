#include <Keypad.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <WebServer.h>

// ================= WIFI =================
const char* ssid = "TRUONG SON";
const char* password = "0326416995";

WebServer server(80);

// ================= REED + BUZZER =================
#define CHAN_REED 26
#define CHAN_BUZZER 27

// ================= PROTOTYPE API =================
void moCongTuApp();
void dongCongTuApp();
void guiTrangThai();

// ================= KEYPAD =================
const byte soHang = 4;
const byte soCot = 3;

char soDoPhim[soHang][soCot] = {
  {'1','2','3'},
  {'4','5','6'},
  {'7','8','9'},
  {'*','0','#'}
};

byte chanHang[soHang] = {19,18,5,17};
byte chanCot[soCot] = {16,4,15};

Keypad banPhim = Keypad(makeKeymap(soDoPhim),
                        chanHang,
                        chanCot,
                        soHang,
                        soCot);

// ================= LCD =================
LiquidCrystal_I2C manHinhLCD(0x27,16,2);

// ================= SERVO =================
Servo servoCong;
const int CHAN_SERVO = 25;

int gocDong = 0;
int gocMo = 180;

// ================= CẢM BIẾN CHẠM =================
const int CHAN_CAM_UNG = 13;
int trangThaiCamUngTruocDo = LOW;

// ================= HC-SR04 =================
const int CHAN_TRIG = 32;
const int CHAN_ECHO = 33;

const int KHOANG_CACH_AN_TOAN = 30;

// ================= BIẾN =================
bool congDangMo = false;

String matKhauDung = "147";
String matKhauDaNhap = "";

// ================= HÀM ĐO KHOẢNG CÁCH =================
long doKhoangCach() {

  digitalWrite(CHAN_TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(CHAN_TRIG, HIGH);
  delayMicroseconds(10);

  digitalWrite(CHAN_TRIG, LOW);

  long thoiGian = pulseIn(CHAN_ECHO, HIGH, 30000);

  if(thoiGian == 0) return 999;

  return thoiGian * 0.034 / 2;
}

// ================= MỞ CỔNG =================
void moCongCham() {

  for(int goc = gocDong; goc <= gocMo; goc++) {
    servoCong.write(goc);
    delay(3);
  }

  congDangMo = true;
}

// ================= ĐÓNG CỔNG =================
void dongCongThongMinh() {

  manHinhLCD.clear();
  manHinhLCD.setCursor(0,0);
  manHinhLCD.print("Dang dong cong..");

  for(int goc = gocMo; goc >= gocDong; goc--) {

    if(doKhoangCach() <= KHOANG_CACH_AN_TOAN) {

      manHinhLCD.setCursor(0,1);
      manHinhLCD.print("Vat can! Dung..");

      while(doKhoangCach() <= KHOANG_CACH_AN_TOAN) {
        delay(200);
      }

      manHinhLCD.setCursor(0,1);
      manHinhLCD.print("Tiep tuc dong..");
    }

    servoCong.write(goc);
    delay(3);
  }

  congDangMo = false;
}

// ================= LCD =================
void hienThiManHinhChinh() {

  manHinhLCD.clear();
  manHinhLCD.setCursor(0,0);
  manHinhLCD.print("Nhap mat khau:");
}

// ================= API =================
void moCongTuApp() {

  moCongCham();
  server.send(200,"text/plain","OPEN");
}

void dongCongTuApp() {

  dongCongThongMinh();
  server.send(200,"text/plain","CLOSED");
}

void guiTrangThai() {

  if(congDangMo)
    server.send(200,"text/plain","OPEN");
  else
    server.send(200,"text/plain","CLOSED");
}

// ================= SETUP =================
void setup() {

  Serial.begin(115200);

  pinMode(CHAN_CAM_UNG, INPUT);
  pinMode(CHAN_TRIG, OUTPUT);
  pinMode(CHAN_ECHO, INPUT);

  // REED + BUZZER
  pinMode(CHAN_REED, INPUT_PULLUP);
  pinMode(CHAN_BUZZER, OUTPUT);

  servoCong.attach(CHAN_SERVO);
  servoCong.write(gocDong);

  Wire.begin();

  manHinhLCD.begin(16,2);
  manHinhLCD.backlight();

  hienThiManHinhChinh();

  // ===== WIFI CONNECT =====
  WiFi.begin(ssid,password);

  while(WiFi.status()!=WL_CONNECTED){
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nDa ket noi WiFi");
  Serial.println(WiFi.localIP());

  // ===== API ROUTE =====
  server.on("/open",moCongTuApp);
  server.on("/close",dongCongTuApp);
  server.on("/status",guiTrangThai);

  server.begin();
}

// ================= LOOP =================
void loop() {

  server.handleClient();

  // ===== REED SWITCH BAO DONG =====
  if(digitalRead(CHAN_REED) == HIGH){
    digitalWrite(CHAN_BUZZER, HIGH);
  } else {
    digitalWrite(CHAN_BUZZER, LOW);
  }

  // ===== TOUCH SENSOR =====
  int trangThaiCamUng = digitalRead(CHAN_CAM_UNG);

  if(trangThaiCamUng==HIGH && trangThaiCamUngTruocDo==LOW){

    if(congDangMo)
      dongCongThongMinh();
    else{
      manHinhLCD.clear();
      manHinhLCD.print("Dang mo cong...");
      moCongCham();
    }

    hienThiManHinhChinh();
    delay(200);
  }

  trangThaiCamUngTruocDo = trangThaiCamUng;

  // ===== KEYPAD =====
  char phimDuocNhan = banPhim.getKey();

  if(phimDuocNhan){

    if(phimDuocNhan=='#'){

      manHinhLCD.clear();

      if(matKhauDaNhap==matKhauDung){

        manHinhLCD.print("Mo khoa...");
        moCongCham();
      }

      else{

        manHinhLCD.print("Sai mat khau!");
        delay(2000);
      }

      matKhauDaNhap="";
      hienThiManHinhChinh();
    }

    else if(phimDuocNhan=='*'){

      if(congDangMo)
        dongCongThongMinh();

      matKhauDaNhap="";
      hienThiManHinhChinh();
    }

    else{

      if(matKhauDaNhap.length()<16){

        matKhauDaNhap+=phimDuocNhan;

        manHinhLCD.setCursor(0,1);
        manHinhLCD.print(matKhauDaNhap);
      }
    }
  }
}