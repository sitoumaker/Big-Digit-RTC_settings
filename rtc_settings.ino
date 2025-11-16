#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define DS1307_ADDRESS 0x68
// L'initialisation ici doit correspondre à votre LCD (20x4 ou 16x2, etc.)
LiquidCrystal_I2C lcd(0x27, 20, 4);

byte segment[8][8] = {
  { B01111, B11111, B11111, B11111, B11111, B11111, B11111, B11111 }, // 0: Haut
  { B11111, B11111, B11111, B00000, B00000, B00000, B00000, B00000 }, // 1: Milieu gauche
  { B11110, B11111, B11111, B11111, B11111, B11111, B11111, B11111 }, // 2: Haut droit
  { B11111, B11111, B11111, B11111, B11111, B11111, B11111, B01111 }, // 3: Bas gauche
  { B00000, B00000, B00000, B00000, B00000, B11111, B11111, B11111 }, // 4: Bas milieu
  { B11111, B11111, B11111, B11111, B11111, B11111, B11111, B11110 }, // 5: Bas droit
  { B11111, B11111, B11111, B00000, B00000, B00000, B11111, B11111 }, // 6: Milieu
  { B11111, B00000, B00000, B00000, B00000, B11111, B11111, B11111 }  // 7: Milieu droit
};

byte zero = 0x00;
int col = 0, number;
// Garder ces variables globales est une bonne idée pour le rafraîchissement conditionnel.
int lastMin1 = -1, lastMin2 = -1, lastHour1 = -1, lastHour2 = -1;

void setup() {
  Wire.begin();
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();
  // lcd.begin(20, 4); n'est pas nécessaire après lcd.init()
  for (byte i = 0; i < 8; i++) {
    lcd.createChar(i, segment[i]);
  }

  Serial.println(F("Entrez la date et l'heure au format suivant :"));
  Serial.println(F("AAAA MM JJ hh mm ss"));
}

void loop() {
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    input.trim(); // supprime les espaces inutiles
    if (input.length() >= 17) { // 2025 07 05 21 30 00 -> 19 chars
      int y, M, d, h, m, s;
      // sscanf est la meilleure approche
      if (sscanf(input.c_str(), "%d %d %d %d %d %d", &y, &M, &d, &h, &m, &s) == 6) {
        setDateTime(y, M, d, h, m, s);
        Serial.println(F("Heure mise à jour avec succès !"));
      } else {
        Serial.println(F("Format incorrect. Exemple attendu : 2025 07 05 21 30 00"));
      }
    } else {
      Serial.println(F("Entrée invalide. Respecte le format : AAAA MM JJ hh mm ss"));
    }
  }

  showClock();
  delay(1000);
}

void showClock() {
  Wire.beginTransmission(DS1307_ADDRESS);
  Wire.write(zero);
  Wire.endTransmission();
  Wire.requestFrom(DS1307_ADDRESS, 7);

  int seconds = convertToDecimal(Wire.read());
  int minutes = convertToDecimal(Wire.read());
  
  // Correction: Masquer seulement le bit 7 (CH - Clock Halt) pour une lecture 24h standard
  int hours = convertToDecimal(Wire.read() & 0b01111111); 

  Wire.read(); // jour semaine
  Wire.read(); // jour
  Wire.read(); // mois
  Wire.read(); // année

  // Affichage du séparateur ":" clignotant
  lcd.setCursor(8, 0); lcd.print((seconds % 2) ? "." : " ");
  lcd.setCursor(8, 1); lcd.print((seconds % 2) ? "." : " ");

  // Les positions sont ajustées pour un 20x4, colonnes 0, 4, 9, 13 (espacement de 4 ou 5)
  showDigitAt(0, hours / 10, lastHour1); lastHour1 = hours / 10;
  showDigitAt(4, hours % 10, lastHour2); lastHour2 = hours % 10;
  showDigitAt(9, minutes / 10, lastMin1); lastMin1 = minutes / 10;
  showDigitAt(13, minutes % 10, lastMin2); lastMin2 = minutes % 10;
}

void showDigitAt(int column, int value, int lastValue) {
  // L'optimisation : si la valeur n'a pas changé, on ne redessine pas
  if (value != lastValue) {
    col = column;
    number = value;
    showDigit();
  }
}

void showDigit() {
  // Les fonctions digitX() gèrent la position et l'écriture des 8 caractères
  switch (number) {
    case 0: digit0(); break;
    case 1: digit1(); break;
    case 2: digit2(); break;
    case 3: digit3(); break;
    case 4: digit4(); break;
    case 5: digit5(); break;
    case 6: digit6(); break;
    case 7: digit7(); break;
    case 8: digit8(); break;
    case 9: digit9(); break;
  }
}

// Les fonctions digitX() ont été modifiées pour ajouter un espace si nécessaire (pour '1' et '4')

void digit0() { lcd.setCursor(col, 0); lcd.write(0); lcd.write(1); lcd.write(2); lcd.setCursor(col, 1); lcd.write(3); lcd.write(4); lcd.write(5); }
// Correction: Ajout d'un espace à la fin pour effacer le caractère 3 si on vient d'un chiffre plus large.
void digit1() { lcd.setCursor(col, 0); lcd.print(" "); lcd.write(1); lcd.write(2); lcd.setCursor(col + 1, 1); lcd.write(5); lcd.print(" "); } 
void digit2() { lcd.setCursor(col, 0); lcd.write(6); lcd.write(6); lcd.write(2); lcd.setCursor(col, 1); lcd.write(3); lcd.write(7); lcd.write(7); }
void digit3() { lcd.setCursor(col, 0); lcd.write(6); lcd.write(6); lcd.write(2); lcd.setCursor(col, 1); lcd.write(7); lcd.write(7); lcd.write(5); }
// Correction: Ajout d'un espace à la fin pour effacer le caractère 3 si on vient d'un chiffre plus large.
void digit4() { lcd.setCursor(col, 0); lcd.write(3); lcd.write(4); lcd.write(2); lcd.setCursor(col, 1); lcd.write(0); lcd.print("  "); } 
void digit5() { lcd.setCursor(col, 0); lcd.write(0); lcd.write(6); lcd.write(6); lcd.setCursor(col, 1); lcd.write(7); lcd.write(7); lcd.write(5); }
void digit6() { lcd.setCursor(col, 0); lcd.write(0); lcd.write(6); lcd.write(6); lcd.setCursor(col, 1); lcd.write(3); lcd.write(7); lcd.write(5); }
void digit7() { lcd.setCursor(col, 0); lcd.write(0); lcd.write(1); lcd.write(2); lcd.setCursor(col + 1, 1); lcd.write(0); lcd.print(" "); } 
void digit8() { lcd.setCursor(col, 0); lcd.write(0); lcd.write(6); lcd.write(2); lcd.setCursor(col, 1); lcd.write(3); lcd.write(7); lcd.write(5); }
void digit9() { lcd.setCursor(col, 0); lcd.write(0); lcd.write(6); lcd.write(2); lcd.setCursor(col, 1); lcd.write(7); lcd.write(7); lcd.write(5); }

byte convertToBCD(byte val) {
  return ((val / 10 * 16) + (val % 10));
}

byte convertToDecimal(byte val) {
  return ((val / 16 * 10) + (val % 16));
}

// ----------------------------
// Réglage complet de l'heure :
void setDateTime(int year, int month, int day, int hour, int minute, int second) {
  byte y = year % 100;
  byte dow = dayOfWeek(year, month, day);  // Calcul automatique du jour de la semaine

  Wire.beginTransmission(DS1307_ADDRESS);
  Wire.write(zero); // Démarre à l'adresse 0x00 (Secondes)
  Wire.write(convertToBCD(second));
  Wire.write(convertToBCD(minute));
  // Assurez-vous que l'heure est en format 24h (bit 6 à 0) en masquant le bit 7
  Wire.write(convertToBCD(hour) & 0b01111111); 
  Wire.write(convertToBCD(dow));
  Wire.write(convertToBCD(day));
  Wire.write(convertToBCD(month));
  Wire.write(convertToBCD(y));
  Wire.endTransmission();
}

// Algorithme Zeller pour le jour de la semaine
byte dayOfWeek(int y, int m, int d) {
  if (m < 3) { m += 12; y--; }
  // Le DS1307 attend 1 = Dimanche, 2 = Lundi, ... 7 = Samedi. 
  // L'algorithme de Zeller retourne 0=Samedi, 1=Dimanche...
  // La formule (d + ... + 1) % 7 donne 1=Dimanche, 2=Lundi, ..., 0=Samedi.
  // L'ajout d'un +1 final (pour passer de 0-6 à 1-7) et le modulo 7+1 est un peu confus.
  // Une formule plus standard et sûre pour 1=Dim, 7=Sam :
  int K = y % 100;
  int J = y / 100;
  // Retourne 0=Samedi à 6=Vendredi
  int zeller_day = (d + (13 * (m + 1) / 5) + K + (K / 4) + (J / 4) - (2 * J)) % 7;
  // Ajustement pour le DS1307 (1=Dimanche, 7=Samedi)
  return (zeller_day == 0) ? 7 : zeller_day; 
}