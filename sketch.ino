/*
 * JUDUL PROYEK: BRAIN-FLEX (5-KEY EDITION)
 * PLATFORM: Arduino Uno
 * DESKRIPSI: Game Latih Memori dengan Layar Ganda, High Score EEPROM, dan Skor Dinamis.
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <EEPROM.h>

// --- KONFIGURASI LAYAR ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32 

Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
LiquidCrystal_I2C lcd(0x27, 16, 2);

// --- PEMETAAN PIN (PIN MAPPING) ---
const int ledPins[] = {2, 3, 4, 5, 6};    
const int btnPins[] = {8, 9, 10, 11, 12};  
const int buzzerPin = 13; 
const int potPin = A0;

// Frekuensi Nada (Hz)
const int gameTones[] = {262, 294, 330, 349, 392}; 

// --- VARIABEL GLOBAL ---
int gameSequence[50];
int currentLevel = 0;
int gameSpeed = 500;
unsigned int currentScore = 0; 
unsigned int highScore = 0;

// Manajemen Status Game (State Machine)
enum GameState { INTRO, PLAYING, GAMEOVER };
GameState state = INTRO;

void setup() {
  Serial.begin(9600);
  
  // Inisialisasi Input/Output
  for (int i = 0; i < 5; i++) {
    pinMode(ledPins[i], OUTPUT);
    pinMode(btnPins[i], INPUT_PULLUP);
  }
  pinMode(buzzerPin, OUTPUT);

  // Inisialisasi OLED
  if(!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    for(;;); // Berhenti jika OLED error
  }
  
  // Inisialisasi LCD
  lcd.init();
  lcd.noBacklight(); 

  // Memuat High Score dari EEPROM
  EEPROM.get(0, highScore);
  if (highScore == 65535) { 
    highScore = 0;
    EEPROM.put(0, 0);
  }

  randomSeed(analogRead(A1)); 
  showIntro();
}

void loop() {
  // Update Kecepatan Game
  gameSpeed = map(analogRead(potPin), 0, 1023, 800, 100);

  // Logika Utama State Machine
  switch (state) {
    case INTRO:
      if (readAnyButton() != -1) {
        startGame();
      }
      break;

    case PLAYING:
      playLevel();
      break;

    case GAMEOVER:
      if (readAnyButton() != -1) {
        showIntro();
        delay(500); 
      }
      break;
  }
}

// --- LOGIKA UTAMA GAME ---

void showIntro() {
  state = INTRO;
  lcd.noBacklight(); 
  lcd.clear();
  
  oled.clearDisplay();
  oled.setTextSize(2);
  oled.setTextColor(WHITE);
  oled.setCursor(5, 0);
  oled.print(F("BRAIN-FLEX"));
  
  oled.setTextSize(1);
  oled.setCursor(30, 20);
  oled.print(F("Rekor: "));
  oled.print(highScore);
  oled.display();
}

void startGame() {
  currentScore = 0; 
  currentLevel = 0;
  
  oled.clearDisplay();
  oled.setCursor(25, 10);
  oled.print(F("GAME START!")); 
  oled.display();

  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("   BERSIAP!   "));
  
  // Nada Hitung Mundur
  tone(buzzerPin, 600, 100); delay(500);
  tone(buzzerPin, 600, 100); delay(500);
  tone(buzzerPin, 1000, 300); delay(500);
  
  state = PLAYING; 
}

void playLevel() {
  currentLevel++;
  
  // Tampilan Info Level
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Lv:"); lcd.print(currentLevel);
  lcd.print(" Skr:"); lcd.print(currentScore);
  
  lcd.setCursor(0, 1);
  lcd.print("Speed: "); 
  if(gameSpeed < 300) lcd.print("NGEBUT"); 
  else if(gameSpeed < 600) lcd.print("SEDANG"); 
  else lcd.print("LAMBAT"); 

  // Buat Soal Acak
  gameSequence[currentLevel - 1] = random(0, 5);
  delay(1000);
  
  // Putar Soal (Nyalakan Lampu)
  for (int i = 0; i < currentLevel; i++) {
    playLed(gameSequence[i]);
    delay(gameSpeed);
  }

  // Giliran Pemain
  lcd.setCursor(0, 1);
  lcd.print("GILIRANMU...    ");

  for (int i = 0; i < currentLevel; i++) {
    int btnIndex = waitForButton();
    
    if (btnIndex == -1 || btnIndex != gameSequence[i]) {
      handleGameOver();
      return; 
    }
  }

  // Perhitungan Skor
  int speedBase = (1000 - gameSpeed); 
  int pointsEarned = speedBase + (currentLevel * 50);
  currentScore += pointsEarned;

  lcd.setCursor(0, 1);
  lcd.print("+"); lcd.print(pointsEarned); lcd.print(" Poin!     ");
  
  tone(buzzerPin, 1500, 100); 
  delay(800);
}

void handleGameOver() {
  state = GAMEOVER;
  
  // Update Skor Tertinggi
  bool newRecord = false;
  if (currentScore > highScore) {
    highScore = currentScore;
    EEPROM.put(0, highScore);
    newRecord = true;
  }

  tone(buzzerPin, 150, 1000); 
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("XX GAME OVER XX");
  lcd.setCursor(0, 1);
  lcd.print("Final: "); lcd.print(currentScore);

  oled.clearDisplay();
  oled.setTextSize(2);
  oled.setCursor(10, 0);
  
  if (newRecord) {
    oled.print(F("REKOR!"));
    oled.setTextSize(1);
    oled.setCursor(20, 25);
    oled.print(F("Skor: ")); oled.print(highScore);
  } else {
    oled.print(F("PERMAINAN"));
    oled.setTextSize(1);
    oled.setCursor(30, 25);
    oled.print(F("SELESAI"));
  }
  oled.display();
}

// --- KONTROL PERANGKAT KERAS ---

void playLed(int index) {
  digitalWrite(ledPins[index], HIGH);
  tone(buzzerPin, gameTones[index], 150); 
  delay(gameSpeed / 2);
  digitalWrite(ledPins[index], LOW);
  noTone(buzzerPin);
  delay(gameSpeed / 2);
}

int waitForButton() {
  while (true) {
    int btn = readAnyButton();
    if (btn != -1) return btn;
  }
}

int readAnyButton() {
  for (int i = 0; i < 5; i++) {
    if (digitalRead(btnPins[i]) == LOW) {
      playLed(i); 
      while (digitalRead(btnPins[i]) == LOW); // Debounce
      return i;
    }
  }
  return -1;
}