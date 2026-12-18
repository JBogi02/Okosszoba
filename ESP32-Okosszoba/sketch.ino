#include <DHTesp.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// A lábak számai a diagram.json bekötésével egyeznek.
const int MERO = 15, LAMPA = 25, FUTES = 26, JELZO = 27, HANG = 18;
const int GOMBOK[] = {32, 33, 23};
const float RIASZTAS = 30.0;
DHTesp dht;
LiquidCrystal_I2C lcd(0x27, 16, 2);

int cel = 22;
bool vilagit = false, fut = false, riaszt = false;
float fok = NAN, para = NAN;
unsigned long utolsoMeres = 0;

// Egy lenyomás egyetlen parancs, akkor is, ha nyomva tartjuk.
bool lenyomtak(int i) {
  static bool elozo[3] = {}, stabil[3] = {};
  static unsigned long valtas[3] = {};
  bool most = digitalRead(GOMBOK[i]) == LOW;
  if (most != elozo[i]) {
    elozo[i] = most;
    valtas[i] = millis();
  }
  if (most != stabil[i] && millis() - valtas[i] >= 35) {
    stabil[i] = most;
    return most;
  }
  return false;
}

void sor(int sorszam, String szoveg) {
  lcd.setCursor(0, sorszam);
  while (szoveg.length() < 16) szoveg += ' ';
  lcd.print(szoveg.substring(0, 16));
}

void frissit() {
  bool ervenyes = !isnan(fok) && !isnan(para);
  bool meleg = ervenyes && fok >= RIASZTAS;
  // Fél fokos ráhagyás a sűrű kapcsolgatás elkerülésére.
  if (!ervenyes || meleg || fok >= cel + 0.5) fut = false;
  else if (fok <= cel - 0.5) fut = true;

  digitalWrite(LAMPA, vilagit);
  digitalWrite(FUTES, fut);
  digitalWrite(JELZO, meleg);
  if (meleg && !riaszt) tone(HANG, 880, 400);
  riaszt = meleg;

  if (ervenyes) {
    sor(0, String(fok, 1) + " C  " + String(para, 0) + "% RH");
  } else {
    sor(0, "Nincs meres");
  }
  if (meleg) sor(1, "TUL MELEG!");
  else sor(1, String("Cel:") + cel + "C Futes:" + (fut ? "BE" : "KI"));
  Serial.printf("T=%.1f C | Para=%.0f %% | Cel=%d C | Lampa=%d | Futes=%d | Riasztas=%d\n",
                fok, para, cel, vilagit, fut, riaszt);
}

void setup() {
  Serial.begin(115200);
  for (int pin : GOMBOK) pinMode(pin, INPUT_PULLUP);
  pinMode(LAMPA, OUTPUT);
  pinMode(FUTES, OUTPUT);
  pinMode(JELZO, OUTPUT);
  pinMode(HANG, OUTPUT);
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  dht.setup(MERO, DHTesp::DHT22);
  sor(0, "Okosszoba");
  sor(1, "Meres indul...");
}

void loop() {
  bool valtozas = false;
  if (lenyomtak(0)) {
    vilagit = !vilagit;
    valtozas = true;
  }
  if (lenyomtak(1) && cel > 16) {
    cel--;
    valtozas = true;
  }
  if (lenyomtak(2) && cel < 28) {
    cel++;
    valtozas = true;
  }
  if (millis() - utolsoMeres >= 2500) {
    utolsoMeres = millis();
    TempAndHumidity adat = dht.getTempAndHumidity();
    fok = adat.temperature;
    para = adat.humidity;
    valtozas = true;
  }
  if (valtozas) frissit();
  delay(5);
}
