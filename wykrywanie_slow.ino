#include <Arduino.h>
#include <fix_fft.h> 
#include <LiquidCrystal.h>

LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

char im[64], data[64];
long signature[32]; 

const int autoZero = 550;      
const int iloscPaczek = 75; 
const int progStart = 300; 

const int LICZBA_SLOW = 10;
const int wzorce[LICZBA_SLOW][31] = {
  {10,10,13,9,10,13,13,8,11,10,13,12,11,13,18,10,13,10,14,10,11,14,14,11,11,11,13,12,11,14,12}, // SYK
  {7,6,10,5,7,10,10,5,7,6,10,8,7,10,15,6,10,6,10,5,7,9,9,7,7,5,9,9,7,9,9},                      // BUM
  {6,6,10,5,6,10,11,7,8,7,10,9,7,10,15,8,10,7,10,5,7,11,10,8,8,7,9,8,6,9,9},                    // MALPA
  {7,6,10,6,7,10,10,5,7,7,10,9,7,9,15,7,10,6,9,5,7,9,9,7,6,6,10,8,7,10,11},                    // LEWO
  {6,5,9,5,6,9,9,5,6,6,10,9,7,10,15,7,9,6,10,5,6,9,9,8,7,6,10,9,6,9,10},                       // WARK
  {6,5,9,5,6,10,10,5,6,6,10,9,6,9,14,7,9,5,10,6,6,9,9,7,6,5,9,8,6,9,9},                         // DZIK
  {6,5,9,5,6,9,9,5,7,6,10,8,6,9,14,7,9,6,9,5,6,10,10,7,6,6,9,8,6,9,9},                         // BIEG
  {8,8,12,8,9,12,12,8,9,8,12,10,9,11,17,9,11,8,12,8,9,11,11,9,8,7,10,10,7,10,11},               // PIC
  {7,7,11,6,7,11,10,5,7,7,10,9,7,10,15,7,9,6,10,6,7,10,10,7,6,7,10,8,7,10,10},                // ZMIJA
  {6,5,9,4,6,9,9,5,7,6,9,8,6,9,14,7,9,5,9,5,6,9,9,7,6,6,9,8,6,9,9}                             // FLOTA
};

char* nazwySlow[] = {"SYK", "BUM", "MALPA", "LEWO", "WARK", "DZIK", "BIEG", "PIC", "ZMIJA", "FLOTA"};

void setup() {
  Serial.begin(115200);
  analogReference(EXTERNAL); 
  pinMode(13, OUTPUT);
  
  lcd.begin(16, 2);
  lcd.clear();
  lcd.print("SYSTEM READY");
}

long obliczBlad(const int wzorzec[]) {
  long sumaSig = 0, sumaWzor = 0;
  for (int i = 0; i < 31; i++) {
    sumaSig += signature[i+1]; 
    sumaWzor += wzorzec[i];       
  }
  if (sumaSig == 0) sumaSig = 1; 
  if (sumaWzor == 0) sumaWzor = 1;

  long sumaBledow = 0;
  for (int i = 0; i < 31; i++) {
    long udzialSig = (signature[i+1] * 1000) / sumaSig;
    long udzialWzor = (wzorzec[i] * 1000) / sumaWzor;
    long roznica = abs(udzialSig - udzialWzor);
    sumaBledow += (roznica * roznica) / 10 * ((i > 15) ? 3 : 1);
  }
  return sumaBledow;
}

void loop() {
  int minVal = 1024, maxVal = 0;
  long avgSum = 0;
  
  for(int i=0; i<64; i++) {
    int r = analogRead(A0);
    avgSum += r;
    if(r < minVal) minVal = r;
    if(r > maxVal) maxVal = r;
  }
  
  int dynamicZero = 550; 
  int diff = maxVal - minVal;
  
  if (diff > progStart) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("SLUCHAM...");
    digitalWrite(13, HIGH); 
    
    for(int j=0; j<32; j++) signature[j] = 0;

    for (int p = 0; p < iloscPaczek; p++) {
      for (int i = 0; i < 64; i++) {
        data[i] = (char)constrain((analogRead(A0) - dynamicZero) / 4, -128, 127);
        im[i] = 0;
      }
      fix_fft(data, im, 6, 0);
      for (int i = 0; i < 32; i++) signature[i] += sqrt(data[i] * data[i] + im[i] * im[i]);
    }
    digitalWrite(13, LOW); 

    int najlepsze = -1;
    long minBlad = 1000000; 

    for (int s = 0; s < LICZBA_SLOW; s++) {
      long blad = obliczBlad(wzorce[s]);
      if (blad < minBlad) {
        minBlad = blad;
        najlepsze = s;
      }
    }
    
    lcd.setCursor(0, 0);
    lcd.print("WYNIK:");
    lcd.setCursor(0, 1);
    if (najlepsze != -1 && minBlad < 4000) { 
      lcd.print(nazwySlow[najlepsze]);
    } else {
      lcd.print("NIEZNANE");
    }
    
    delay(1000);
    lcd.clear();
    lcd.print("SYSTEM READY");
  }
}