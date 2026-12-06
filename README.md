# NFC prieigos kontrolės sistema

## Projekto aprašymas
Arduino pagrindu sukurta NFC kortelių autentifikacijos ir prieigos kontrolės sistema, naudojanti PN532 NFC skaitytuvą ir MIFARE Classic korteles.

## Naudojami komponentai
- Arduino Mega 2560
- PN532 NFC skaitytuvas
- MIFARE Classic kortelė
- Servo variklis
- LCD 20x4 I2C ekranas
- Raudonas ir žalias LED
- Garsinis signalizatorius (Buzzer)

## Naudojamos bibliotekos
- SPI.h
- Adafruit_PN532.h
- Servo.h
- Wire.h
- LiquidCrystal_I2C.h

## Veikimo principas
1. Aptinkama NFC kortelė.
2. Nuskaitomi ir tikrinami kortelės atminties blokų duomenys.
3. Atliekama autentifikacija.
4. Sėkmingos autentifikacijos atveju suteikiama prieiga.
5. Nesėkmingos autentifikacijos atveju prieiga atmetama.

## Paleidimas
1. Atidaryti NFC-Access-Control.ino failą su Arduino IDE.
2. Įdiegti reikalingas bibliotekas.
3. Prijungti komponentus pagal kode nurodytus kontaktus.
4. Pasirinkti Arduino plokštę ir prievadą.
5. Įkelti programą į Arduino.
