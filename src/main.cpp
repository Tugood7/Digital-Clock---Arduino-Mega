#include <Arduino.h> 
#include <Wire.h>
#include <RTClib.h>
#include <DHT.h>

#include <Adafruit_GFX.h>
#include <MCUFRIEND_kbv.h> 
#include <TouchScreen.h>

// ================= PIN TOUCHSCREEN (KOMBINASI C) =================
#define YP A1  
#define XM A2  
#define YM 7   
#define XP 6   

#define TS_MINX 120
#define TS_MAXX 900
#define TS_MINY 70
#define TS_MAXY 920

MCUFRIEND_kbv tft; 
TouchScreen ts = TouchScreen(XP, YP, XM, YM, 300);

// ================= RTC & SENSOR =================
RTC_DS3231 rtc;
#define DHTPIN 22
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// ================= COLORS =================
#define BLACK   0x0000
#define WHITE   0xFFFF
#define CYAN    0x07FF
#define GREEN   0x07E0
#define YELLOW  0xFFE0
#define RED     0xF800
#define BLUE    0x001F

const char* hari[] = {"MINGGU", "SENIN", "SELASA", "RABU", "KAMIS", "JUMAT", "SABTU"};
const char* namaBulan[] = {"JANUARI", "FEBRUARI", "MARET", "APRIL", "MEI", "JUNI", "JULI", "AGUSTUS", "SEPTEMBER", "OKTOBER", "NOVEMBER", "DESEMBER"};

// 0 = Digital, 1 = Analog, 2 = Kalender, 3 = Widget Sensor
int currentPage = 0; 
bool sisaHalaman = true; 

// Cache untuk Halaman Utama
String lastTime = ""; String lastDate = ""; String lastDay  = "";
float lastTemp = -999; float lastHum  = -999;
int lastSecAnalog = -1; int lastMinAnalog = -1; int lastHourAnalog = -1;

// Cache khusus untuk Halaman Widget Sensor (Mencegah Layar Kedip)
float lastTempPage3 = -999; float lastHumPage3 = -999;

unsigned long lastSensor = 0; 

// ================= LAYOUT 0: MENU UTAMA =================
void drawUI() {
  tft.fillScreen(BLACK);
  tft.drawRect(0, 0, 240, 320, CYAN);
  tft.drawRect(2, 2, 236, 316, CYAN);

  tft.fillRect(0, 0, 240, 30, CYAN);
  tft.setTextColor(BLACK); tft.setTextSize(2);
  tft.setCursor(55, 8); tft.print("TU CLOCK");

  tft.drawRoundRect(10, 40, 220, 80, 8, GREEN); // Box Jam
  tft.drawRoundRect(10, 130, 220, 50, 8, CYAN);  // Box Tanggal & Hari
  tft.drawRoundRect(10, 190, 220, 90, 8, YELLOW); // Box Sensor

  tft.setTextColor(YELLOW); tft.setTextSize(2);
  tft.setCursor(20, 205); tft.print("Suhu :");
  tft.setCursor(20, 235); tft.print("Kelembaban :");

  tft.drawFastHLine(10, 290, 220, CYAN);
  tft.setTextColor(CYAN); tft.setTextSize(1);
  tft.setCursor(66, 300); tft.print("Tu Bagus Dwi Fikri");
}

// ================= LAYOUT 1: JAM ANALOG =================
void drawAnalogUI() {
  tft.fillScreen(BLACK);
  tft.drawRect(0, 0, 240, 320, GREEN);
  tft.drawRect(2, 2, 236, 316, GREEN);

  tft.drawCircle(120, 140, 80, WHITE);
  tft.drawCircle(120, 140, 81, WHITE);
  tft.fillCircle(120, 140, 3, WHITE); 

  tft.fillRect(118, 62, 4, 8, RED);   
  tft.fillRect(192, 138, 8, 4, WHITE); 
  tft.fillRect(118, 210, 4, 8, WHITE); 
  tft.fillRect(40, 138, 8, 4, WHITE);  

  tft.drawRoundRect(60, 250, 120, 40, 6, RED);
  tft.fillRect(61, 251, 118, 38, RED); 
  tft.setTextColor(WHITE); tft.setTextSize(2); 
  tft.setCursor(98, 262); tft.print("BACK");
}

// ================= LAYOUT 2: KALENDER PINTAR =================
void drawCalendarUI(DateTime now) {
  tft.fillScreen(BLACK);
  tft.drawRect(0, 0, 240, 320, CYAN);
  tft.drawRect(2, 2, 236, 316, CYAN);

  tft.fillRect(0, 0, 240, 30, CYAN);
  tft.setTextColor(BLACK); tft.setTextSize(2);
  tft.setCursor(70, 8); tft.print("KALENDER");

  tft.setTextColor(YELLOW); tft.setTextSize(2);
  String monthYear = String(namaBulan[now.month() - 1]) + " " + String(now.year());
  int xPos = (240 - (monthYear.length() * 12)) / 2;
  tft.setCursor(xPos, 45); tft.print(monthYear);

  tft.setTextColor(GREEN); tft.setTextSize(1);
  const char* singkatanHari[] = {"M", "S", "S", "R", "K", "J", "S"};
  for (int i = 0; i < 7; i++) {
    tft.setCursor(25 + (i * 30), 75);
    tft.print(singkatanHari[i]);
  }
  tft.drawFastHLine(15, 88, 210, WHITE);

  int hariDalamBulan[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if ((now.year() % 4 == 0 && now.year() % 100 != 0) || (now.year() % 400 == 0)) {
    hariDalamBulan[1] = 29; 
  }

  DateTime hariPertama(now.year(), now.month(), 1);
  int posisiKolom = hariPertama.dayOfTheWeek();
  int posisiBaris = 0;

  tft.setTextSize(1);
  for (int tanggal = 1; tanggal <= hariDalamBulan[now.month() - 1]; tanggal++) {
    int xTanggal = 20 + (posisiKolom * 30);
    int yTanggal = 100 + (posisiBaris * 25);

    if (tanggal == now.day()) {
      tft.fillRect(xTanggal - 4, yTanggal - 4, 20, 16, RED);
      tft.setTextColor(WHITE);
    } else {
      tft.setTextColor(WHITE);
    }

    tft.setCursor(xTanggal + (tanggal < 10 ? 3 : 0), yTanggal);
    tft.print(tanggal);

    posisiKolom++;
    if (posisiKolom > 6) { 
      posisiKolom = 0;
      posisiBaris++;
    }
  }

  tft.drawRoundRect(60, 260, 120, 40, 6, RED);
  tft.fillRect(61, 261, 118, 38, RED); 
  tft.setTextColor(WHITE); tft.setTextSize(2); 
  tft.setCursor(98, 272); tft.print("BACK");
}

// ================= LAYOUT 3: WIDGET SENSOR (BARU) =================
void drawSensorUI() {
  tft.fillScreen(BLACK);
  tft.drawRect(0, 0, 240, 320, YELLOW);
  tft.drawRect(2, 2, 236, 316, YELLOW);

  // Header Widget
  tft.fillRect(0, 0, 240, 30, YELLOW);
  tft.setTextColor(BLACK); tft.setTextSize(2);
  tft.setCursor(38, 8); tft.print("WEATHER WIDGET");

  // --- CARD WIDGET SUHU ---
  tft.drawRoundRect(15, 45, 210, 95, 8, RED);
  
  // Frame Termometer Fisik (Warna Putih)
  tft.drawCircle(40, 115, 11, WHITE);
  tft.fillRect(35, 68, 11, 42, WHITE);
  tft.fillCircle(40, 115, 9, BLACK); // Rongga dalam
  tft.fillRect(37, 70, 7, 42, BLACK);  // Rongga batang
  tft.fillCircle(40, 115, 8, RED);    // Inti air raksa bawah

  // --- CARD WIDGET KELEMBABAN ---
  tft.drawRoundRect(15, 155, 210, 95, 8, BLUE);
  
  // Icon Tetesan Air (Gabungan Segitiga + Lingkaran)
  tft.fillCircle(40, 220, 10, BLUE);
  tft.fillTriangle(30, 220, 50, 220, 40, 203, BLUE);
  tft.drawCircle(40, 220, 10, WHITE);
  tft.drawLine(30, 220, 40, 203, WHITE);
  tft.drawLine(50, 220, 40, 203, WHITE);
  
  // Frame Progress Bar Kelembaban
  tft.drawRoundRect(75, 215, 130, 15, 4, WHITE);

  // --- TOMBOL BACK ---
  tft.drawRoundRect(60, 265, 120, 40, 6, RED);
  tft.fillRect(61, 266, 118, 38, RED); 
  tft.setTextColor(WHITE); tft.setTextSize(2); 
  tft.setCursor(98, 277); tft.print("BACK");
}

void drawJarum(int data, int tipe, uint16_t warna) {
  float sudut; int panjangJarum;
  if (tipe == 0) { sudut = data * 6 * 0.0174532925; panjangJarum = 70; } 
  else if (tipe == 1) { sudut = data * 6 * 0.0174532925; panjangJarum = 60; } 
  else { sudut = (data % 12 * 30 + lastMinAnalog * 0.5) * 0.0174532925; panjangJarum = 45; }
  int xMulai = 120 + sin(sudut) * panjangJarum;
  int yMulai = 140 - cos(sudut) * panjangJarum;
  tft.drawLine(120, 140, xMulai, yMulai, warna);
}

void setup() {
  Serial.begin(9600);
  tft.reset();
  uint16_t ID = tft.readID();
  if (ID == 0xD3D3) ID = 0x9341; 
  tft.begin(ID);
  tft.setRotation(0); 
  dht.begin();

  if (!rtc.begin()) {
    tft.fillScreen(BLACK);
    tft.setTextColor(RED); tft.setTextSize(2);
    tft.setCursor(40, 150); tft.print("RTC ERROR");
    while (1);
  }
  currentPage = 0; sisaHalaman = true;
}

void loop() {
  DateTime now = rtc.now();
  TSPoint p = ts.getPoint();
  pinMode(XM, OUTPUT); pinMode(YP, OUTPUT);

  static bool sudahDilepas = true; 

  if (millis() > 2000 && p.z > 50 && p.z < 1000) {
    if (sudahDilepas) {
      int touchY = map(p.y, TS_MAXY, TS_MINY, 0, 320);
      touchY = constrain(touchY, 0, 320);

      if (currentPage == 0) {
        // Sentuh Box Jam (Atas) -> Jam Analog
        if (touchY < 125) { 
          currentPage = 1; sisaHalaman = true; sudahDilepas = false; delay(100); 
        }
        // Sentuh Box Tanggal (Tengah) -> Kalender
        else if (touchY >= 130 && touchY <= 185) {
          currentPage = 2; sisaHalaman = true; sudahDilepas = false; delay(100);
        }
        // Sentuh Box Sensor (Bawah) -> Widget Grafik Sensor
        else if (touchY >= 190 && touchY <= 280) {
          currentPage = 3; sisaHalaman = true; sudahDilepas = false; delay(100);
        }
      } 
      else if (currentPage == 1 || currentPage == 2 || currentPage == 3) {
        // Tombol BACK untuk semua halaman sub-menu
        if (touchY >= 230) {
          currentPage = 0; sisaHalaman = true;
          lastTime = ""; lastDate = ""; lastDay  = "";
          lastTemp = -999; lastHum  = -999; lastSensor = 0; 
          sudahDilepas = false; delay(100); 
        }
      }
    }
  } else { sudahDilepas = true; }

  // ================= TAMPILAN HALAMAN 0: JAM DIGITAL =================
  if (currentPage == 0) {
    if (sisaHalaman) { drawUI(); sisaHalaman = false; }

    char jam[12];
    if (now.second() % 2 == 0) sprintf(jam, "%02d:%02d:%02d", now.hour(), now.minute(), now.second());
    else sprintf(jam, "%02d %02d %02d", now.hour(), now.minute(), now.second());

    String jamStr = jam;
    if (jamStr != lastTime) {
      tft.setTextColor(GREEN, BLACK); tft.setTextSize(4);
      tft.setCursor(18, 65); tft.print(jamStr); lastTime = jamStr;
      
      uint16_t warnaIndikator;
      switch (now.second() % 6) {
        case 0: warnaIndikator = YELLOW; break; case 1: warnaIndikator = GREEN;  break;
        case 2: warnaIndikator = RED;    break; case 3: warnaIndikator = BLUE;   break;
        case 4: warnaIndikator = WHITE;  break; default: warnaIndikator = BLACK;  break;
      }
      tft.fillCircle(205, 15, 8, warnaIndikator);
    }

    String dayStr = hari[now.dayOfTheWeek()];
    if (dayStr != lastDay) {
      tft.setTextColor(CYAN, BLACK); tft.setTextSize(2);
      tft.fillRect(20, 140, 200, 16, BLACK); 
      tft.setCursor((240 - (dayStr.length() * 12)) / 2, 140); tft.print(dayStr); lastDay = dayStr;
    }

    char tanggal[20]; sprintf(tanggal, "%02d-%02d-%04d", now.day(), now.month(), now.year());
    String dateStr = tanggal;
    if (dateStr != lastDate) {
      tft.setTextColor(WHITE, BLACK); tft.setTextSize(2);
      tft.fillRect(20, 160, 200, 16, BLACK); tft.setCursor(60, 160); tft.print(dateStr); lastDate = dateStr;
    }

    if (millis() - lastSensor > 3000) {
      float suhu = dht.readTemperature(); float hum  = dht.readHumidity();
      if (!isnan(suhu) && suhu != lastTemp) {
        tft.setTextColor(WHITE, BLACK); tft.setTextSize(2);
        tft.setCursor(100, 205); tft.print(suhu, 1); tft.print(" C "); lastTemp = suhu;
      }
      if (!isnan(hum) && hum != lastHum) {
        tft.setTextColor(WHITE, BLACK); tft.setTextSize(2);
        tft.setCursor(150, 235); tft.print(hum, 0); tft.print("% "); lastHum = hum;
      }
      lastSensor = millis();
    }

    static float currentBarWidth = 0; 
    int targetBarWidth = map((int)lastTemp, 0, 50, 0, 180); targetBarWidth = constrain(targetBarWidth, 0, 180);
    if (abs(currentBarWidth - targetBarWidth) > 0.5) {
      currentBarWidth += (targetBarWidth - currentBarWidth) * 0.1; 
      tft.drawRect(20, 265, 180, 10, WHITE); tft.fillRect(21, 266, 178, 8, BLACK);  
      tft.fillRect(21, 266, (int)currentBarWidth, 8, RED); 
    }
  }
  
  // ================= TAMPILAN HALAMAN 1: JAM ANALOG =================
  else if (currentPage == 1) {
    if (sisaHalaman) { drawAnalogUI(); sisaHalaman = false; lastSecAnalog = -1; }
    if (now.second() != lastSecAnalog) {
      if (lastSecAnalog != -1) { drawJarum(lastSecAnalog, 0, BLACK); drawJarum(lastMinAnalog, 1, BLACK); drawJarum(lastHourAnalog, 2, BLACK); }
      lastSecAnalog = now.second(); lastMinAnalog = now.minute(); lastHourAnalog = now.hour();
      drawJarum(lastHourAnalog, 2, WHITE); drawJarum(lastMinAnalog, 1, CYAN); drawJarum(lastSecAnalog, 0, RED);    
      tft.fillCircle(120, 140, 3, WHITE); 
    }
  }
  
  // ================= TAMPILAN HALAMAN 2: KALENDER PINTAR =================
  else if (currentPage == 2) {
    if (sisaHalaman) { drawCalendarUI(now); sisaHalaman = false; }
  }
  
  // ================= TAMPILAN HALAMAN 3: WIDGET SENSOR (BARU) =================
  else if (currentPage == 3) {
    if (sisaHalaman) { 
      drawSensorUI(); 
      sisaHalaman = false; 
      lastTempPage3 = -999; 
      lastHumPage3 = -999; 
    }

    // Ambil data sensor secara berkala khusus untuk halaman widget
    static unsigned long lastSensorPage3 = 0;
    if (millis() - lastSensorPage3 > 2000 || lastTempPage3 == -999) {
      float suhu = dht.readTemperature();
      float hum  = dht.readHumidity();

      if (!isnan(suhu) && suhu != lastTempPage3) {
        // 1. Gunting/Bersihkan isi batang termometer lama
        tft.fillRect(37, 70, 7, 40, BLACK);
        // 2. Petakan tinggi air raksa (Suhu 0 - 50 Celcius dikonversi ke tinggi max 40 pixel)
        int barHeight = map((int)suhu, 0, 50, 0, 40);
        barHeight = constrain(barHeight, 0, 40);
        tft.fillRect(37, 110 - barHeight, 7, barHeight, RED); // Gambar air raksa baru

        // 3. Cetak Teks Angka Suhu (Ukuran Besar)
        tft.setCursor(75, 78); tft.setTextSize(3);
        tft.setTextColor(WHITE, BLACK);
        tft.print(suhu, 1); tft.print(" C");
        
        lastTempPage3 = suhu;
      }

      if (!isnan(hum) && hum != lastHumPage3) {
        // 1. Cetak Teks Angka Kelembaban
        tft.setCursor(75, 175); tft.setTextSize(3);
        tft.setTextColor(WHITE, BLACK);
        tft.print(hum, 0); tft.print(" % RH");

        // 2. Bersihkan isi Progress Bar lama
        tft.fillRect(77, 217, 126, 11, BLACK);
        // 3. Petakan lebar bar (0-100% dikonversi ke lebar 126 pixel)
        int humBarWidth = map((int)hum, 0, 100, 0, 126);
        humBarWidth = constrain(humBarWidth, 0, 126);
        tft.fillRect(77, 217, humBarWidth, 11, BLUE); // Gambar bar kelembaban baru

        lastHumPage3 = hum;
      }
      lastSensorPage3 = millis();
    }
  }

  delay(20); 
}