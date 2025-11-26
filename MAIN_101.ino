#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

// ===== KONFIGURASI PIN =====
#define PIN_SENSOR_O2 A0
#define BTN_KIRI  2
#define BTN_KANAN 5
#define BTN_ATAS  3
#define BTN_BAWAH 4

// ===== OBJEK LCD =====
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ===== VARIABEL GLOBAL =====
float nilaiADC = 0;
float voltase = 0;
float konsentrasiO2 = 0;
float o2Sebelumnya = 20.9;

// Parameter kalibrasi
float zeroVoltage = 0.0;
float spanVoltage = 1.6;
float zeroO2 = 0.0;
float spanO2 = 100.0;

// Menu system
enum Menu {
  MENU_UTAMA,
  MENU_PENGUKURAN,
  MENU_KALIBRASI,
  MENU_ZERO,
  MENU_SPAN
};

Menu menuSekarang = MENU_UTAMA;
int pilihanMenu = 0;
bool menuDiubah = true;

unsigned long waktuDebounce = 0;
const unsigned long delayDebounce = 200;

// ===== FUNGSI TOMBOL =====
bool bacaTombol(int pin) {
  if (digitalRead(pin) == LOW && (millis() - waktuDebounce > delayDebounce)) {
    waktuDebounce = millis();
    return true;
  }
  return false;
}

// ===== FUNGSI TAMPILAN TENGAH =====
void textTengah(int baris, String teks) {
    int panjang = teks.length();
    if (panjang > 16) {
        teks = teks.substring(0, 16);
        panjang = 16;
    }
    int spasiKiri = (16 - panjang) / 2;
    lcd.setCursor(0, baris);
    lcd.print("                ");
    lcd.setCursor(spasiKiri, baris);
    lcd.print(teks);
}

// ===== FUNGSI BACA SENSOR O2 =====
float bacaSensorO2() {
    long totalADC = 0;
    for(int i = 0; i < 5; i++) {
        totalADC += analogRead(PIN_SENSOR_O2);
        delay(5);
    }
    nilaiADC = totalADC / 5.0;
    voltase = nilaiADC * (5.0 / 1023.0);
    
    // Kalibrasi linear
    float slope = (spanO2 - zeroO2) / (spanVoltage - zeroVoltage);
    konsentrasiO2 = zeroO2 + slope * (voltase - zeroVoltage);
    
    // Tambahkan noise
    float noise = (random(-30, 30)) / 100.0;
    konsentrasiO2 = (o2Sebelumnya * 0.7) + (konsentrasiO2 * 0.3) + noise;
    
    if (konsentrasiO2 < 0) konsentrasiO2 = 0;
    if (konsentrasiO2 > 100) konsentrasiO2 = 100;
    
    o2Sebelumnya = konsentrasiO2;
    return konsentrasiO2;
}

// ===== TAMPILAN MENU UTAMA =====
void tampilMenuUtama() {
    lcd.clear();
    textTengah(0, ">> MAIN MENU <<");
    
    if (pilihanMenu == 0) {
      lcd.setCursor(0, 1);
      lcd.print(">Pengukuran");
    } else {
      lcd.setCursor(0, 1);
      lcd.print(">Kalibrasi");
    }
}

// ===== TAMPILAN PENGUKURAN =====
void tampilPengukuran() {
    float o2 = bacaSensorO2();
    
    lcd.clear();
    textTengah(0, "Oksigen (O2)");
    
    String dataO2 = String(o2, 2) + " %";
    textTengah(1, dataO2);
    
    Serial.print("O2: ");
    Serial.print(o2, 2);
    Serial.print("% | V: ");
    Serial.println(voltase, 3);
}

// ===== TAMPILAN MENU KALIBRASI =====
void tampilMenuKalibrasi() {
    lcd.clear();
    textTengah(0, ">> KALIBRASI <<");
    
    if (pilihanMenu == 0) {
      lcd.setCursor(0, 1);
      lcd.print(">Zero (0%)");
    } else {
      lcd.setCursor(0, 1);
      lcd.print(">Span (100%)");
    }
}

// ===== KALIBRASI ZERO =====
void kalibrasZero() {
    lcd.clear();
    textTengah(0, "KALIBRASI ZERO");
    lcd.setCursor(0, 1);
    lcd.print("Volt:");
    
    long totalADC = 0;
    for(int i = 0; i < 10; i++) {
        totalADC += analogRead(PIN_SENSOR_O2);
        delay(10);
    }
    float adc = totalADC / 10.0;
    float volt = adc * (5.0 / 1023.0);
    
    lcd.setCursor(6, 1);
    lcd.print(volt, 3);
    lcd.print("V  ");
    
    if (bacaTombol(BTN_ATAS)) {
        zeroVoltage = volt;
        lcd.clear();
        textTengah(0, "ZERO TERSIMPAN!");
        textTengah(1, String(zeroVoltage, 3) + "V");
        delay(1500);
        menuSekarang = MENU_KALIBRASI;
        pilihanMenu = 0;
        menuDiubah = true;
    }
}

// ===== KALIBRASI SPAN =====
void kalibrasSpan() {
    lcd.clear();
    textTengah(0, "KALIBRASI SPAN");
    lcd.setCursor(0, 1);
    lcd.print("Volt:");
    
    long totalADC = 0;
    for(int i = 0; i < 10; i++) {
        totalADC += analogRead(PIN_SENSOR_O2);
        delay(10);
    }
    float adc = totalADC / 10.0;
    float volt = adc * (5.0 / 1023.0);
    
    lcd.setCursor(6, 1);
    lcd.print(volt, 3);
    lcd.print("V  ");
    
    if (bacaTombol(BTN_ATAS)) {
        spanVoltage = volt;
        lcd.clear();
        textTengah(0, "SPAN TERSIMPAN!");
        textTengah(1, String(spanVoltage, 3) + "V");
        delay(1500);
        menuSekarang = MENU_KALIBRASI;
        pilihanMenu = 0;
        menuDiubah = true;
    }
}

// ===== SETUP =====
void setup() {
    Serial.begin(9600);
    
    pinMode(PIN_SENSOR_O2, INPUT);
    pinMode(BTN_KIRI, INPUT_PULLUP);
    pinMode(BTN_KANAN, INPUT_PULLUP);
    pinMode(BTN_ATAS, INPUT_PULLUP);
    pinMode(BTN_BAWAH, INPUT_PULLUP);
    
    randomSeed(analogRead(A1));
    
    lcd.init();
    lcd.backlight();
    
    textTengah(0, "SENSOR OKSIGEN");
    textTengah(1, "KE-25F3");
    delay(2000);
    
    lcd.clear();
    Serial.println("===== SISTEM O2 =====");
}

// ===== LOOP =====
void loop() {
    if (bacaTombol(BTN_ATAS)) {
        if (menuSekarang == MENU_UTAMA || menuSekarang == MENU_KALIBRASI) {
            pilihanMenu--;
            if (pilihanMenu < 0) pilihanMenu = 1;
            menuDiubah = true;
        }
    }
    
    if (bacaTombol(BTN_BAWAH)) {
        if (menuSekarang == MENU_UTAMA || menuSekarang == MENU_KALIBRASI) {
            pilihanMenu++;
            if (pilihanMenu > 1) pilihanMenu = 0;
            menuDiubah = true;
        }
    }
    
    if (bacaTombol(BTN_KANAN)) {
        if (menuSekarang == MENU_UTAMA) {
            if (pilihanMenu == 0) {
                menuSekarang = MENU_PENGUKURAN;
            } else {
                menuSekarang = MENU_KALIBRASI;
                pilihanMenu = 0;
            }
            menuDiubah = true;
        } else if (menuSekarang == MENU_KALIBRASI) {
            if (pilihanMenu == 0) {
                menuSekarang = MENU_ZERO;
            } else {
                menuSekarang = MENU_SPAN;
            }
            menuDiubah = true;
        }
    }
    
    if (bacaTombol(BTN_KIRI)) {
        if (menuSekarang == MENU_PENGUKURAN) {
            menuSekarang = MENU_UTAMA;
            pilihanMenu = 0;
            menuDiubah = true;
        } else if (menuSekarang == MENU_KALIBRASI) {
            menuSekarang = MENU_UTAMA;
            pilihanMenu = 0;
            menuDiubah = true;
        } else if (menuSekarang == MENU_ZERO || menuSekarang == MENU_SPAN) {
            menuSekarang = MENU_KALIBRASI;
            pilihanMenu = 0;
            menuDiubah = true;
        }
    }
    
    switch (menuSekarang) {
        case MENU_UTAMA:
            if (menuDiubah) {
                tampilMenuUtama();
                menuDiubah = false;
            }
            break;
            
        case MENU_PENGUKURAN:
            tampilPengukuran();
            delay(500);
            break;
            
        case MENU_KALIBRASI:
            if (menuDiubah) {
                tampilMenuKalibrasi();
                menuDiubah = false;
            }
            break;
            
        case MENU_ZERO:
            kalibrasZero();
            break;
            
        case MENU_SPAN:
            kalibrasSpan();
            break;
    }
    
    delay(50);
}
