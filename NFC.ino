// Bibliotekos, reikalingos NFC skaitytuvui, servo varikliui,
// LCD ekranui ir komunikacijai su prijungtais įrenginiais
#include <SPI.h>
#include <Adafruit_PN532.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// =====================================
// PINŲ KONFIGŪRACIJA
// =====================================

// PN532 NFC skaitytuvo pasirinkimo kontaktas (SS)
#define PN532_SS 53

// Prie įrenginio prijungtų komponentų kontaktai
#define BUZZER 8
#define SERVO_PIN 9
#define RED_LED 6
#define GREEN_LED 7

// =====================================
// OBJEKTAI
// =====================================

// Sukuriamas NFC skaitytuvo objektas
Adafruit_PN532 nfc(PN532_SS);

// Sukuriamas servo variklio objektas
Servo myServo;

// Sukuriamas 20x4 LCD ekrano objektas su I2C adresu 0x27
LiquidCrystal_I2C lcd(0x27, 20, 4);

// =====================================
// MIFARE CLASSIC KONFIGŪRACIJA
// =====================================

// Nustatomas numatytasis MIFARE Classic Key A raktas.
// Jį sudaro šeši baitai, kurių kiekvienas yra 0xFF.
uint8_t keyA[6] = {
  0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF
};

// Nurodomi atminties blokai, kuriuose saugomi
// autentifikacijai reikalingi duomenys.
#define BLOCK_BABILIUS 16
#define BLOCK_VENCKEVICIUS 42

// BABILIUS - 16 baitų ASCII duomenys.
// Pirmuose aštuoniuose baituose saugomos pavardės raidės,
// o likę baitai užpildomi nuliais.
const uint8_t codeBabilius[16] = {
  'B', 'A', 'B', 'I', 'L', 'I', 'U', 'S',
  0, 0, 0, 0, 0, 0, 0, 0
};

// VENCKEVICIUS - 16 baitų ASCII duomenys.
// Pirmuose dvylikoje baitų saugomos pavardės raidės,
// o likę baitai užpildomi nuliais.
const uint8_t codeVenckevicius[16] = {
  'V', 'E', 'N', 'C', 'K', 'E',
  'V', 'I', 'C', 'I', 'U', 'S',
  0, 0, 0, 0
};

// =====================================
// PRIEIGOS ATMETIMAS
// =====================================

// Funkcija iškviečiama, kai autentifikacija nepavyksta
// ir naudotojui nesuteikiama prieiga.
void accessDenied() {

  // Išjungiamas žalias LED ir įjungiamas raudonas
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, HIGH);

  // Įsitikinama, kad garsinis signalas yra išjungtas
  noTone(BUZZER);

  // Išvalomas LCD ekranas
  lcd.clear();

  // Ekrane parodomas nesėkmingos autentifikacijos pranešimas
  lcd.setCursor(0, 0);
  lcd.print("AUTENTIFIKACIJA");

  lcd.setCursor(0, 1);
  lcd.print("NESPEKO!");

  lcd.setCursor(0, 2);
  lcd.print("Prieiga nesuteikta");

  // Serijiniame monitoriuje pateikiama informacija
  // apie nepavykusią autentifikaciją
  Serial.println("AUTENTIFIKACIJA NEPAVYKO!");
  Serial.println("PRIEIGA NESUTEIKTA!");

  // Pranešimas ekrane rodomas 2,5 sekundės
  delay(2500);
}

// =====================================
// SĖKMINGA AUTENTIFIKACIJA
// =====================================

// Funkcija iškviečiama, kai abu autentifikacijos kodai
// patikrinami sėkmingai. Parametras nurodo naudotus kodus.
void accessGranted(const char *accessCode) {

  // Serijiniame monitoriuje pranešama apie sėkmingą autentifikaciją
  Serial.println();
  Serial.println("AUTENTIFIKACIJA SEKMINGA!");

  // Parodomi autentifikacijai naudoti kodai
  Serial.print("Naudoti kodai: ");
  Serial.println(accessCode);

  // Išjungiamas raudonas LED ir įjungiamas žalias
  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, HIGH);

  // Išvalomas LCD ekranas
  lcd.clear();

  // Ekrane pateikiamas sėkmingos autentifikacijos pranešimas
  lcd.setCursor(0, 0);
  lcd.print("AUTENTIFIKACIJA OK");

  // Parodomi abu patikrinti kodai
  lcd.setCursor(0, 1);
  lcd.print("Raktas 1: BABILIUS");

  lcd.setCursor(0, 2);
  lcd.print("Raktas 2:");

  lcd.setCursor(0, 3);
  lcd.print("VENCKEVICIUS");

  Serial.println("Servo ir buzzer aktyvuojami!");

  // Servo variklis pasukamas į 180 laipsnių padėtį
  myServo.write(180);

  // Įjungiamas pasyvus garsinis signalizatorius
  // ir nustatomas 2000 Hz dažnis
  tone(BUZZER, 2000);

  // Servo variklis ir garsinis signalizatorius
  // veikia 5 sekundes
  delay(5000);

  // Išjungiamas garsinis signalizatorius
  noTone(BUZZER);

  // Servo variklis grąžinamas į pradinę 0 laipsnių padėtį
  myServo.write(0);

  Serial.println("Buzzer isjungtas.");
  Serial.println("Servo grazintas i pradine padeti.");

  // Trumpa pauzė prieš grąžinant pradinį ekraną
  delay(1000);

  // Išjungiamas žalias LED ir įjungiamas raudonas
  // Raudona lemputė nurodo, kad sistema laukia kitos kortelės
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, HIGH);

  // Išvalomas LCD ekranas ir grąžinamas pradinis pranešimas
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("NFC SISTEMA VEIKIA");

  lcd.setCursor(0, 1);
  lcd.print("Patraukite kortele");
}

// =====================================
// BLOKO AUTENTIFIKACIJA IR TIKRINIMAS
// =====================================

// Funkcija autentifikuoja pasirinktą MIFARE Classic bloką,
// nuskaito jo duomenis ir palygina juos su nurodytu kodu.
//
// uid - kortelės unikalus identifikatorius
// uidLength - identifikatoriaus ilgis
// blockNumber - tikrinamo atminties bloko numeris
// expectedCode - tikėtinas 16 baitų duomenų kodas
//
// Grąžina true, jeigu autentifikacija ir duomenų patikrinimas sėkmingi.
bool checkAccessCode(
  uint8_t *uid,
  uint8_t uidLength,
  uint8_t blockNumber,
  const uint8_t *expectedCode
) {

  // Sukuriamas 16 baitų masyvas nuskaitytiems duomenims saugoti
  uint8_t data[16];

  // Bandoma autentifikuoti pasirinktą kortelės bloką
  // naudojant MIFARE Classic Key A raktą
  bool authenticated = nfc.mifareclassic_AuthenticateBlock(
    uid,
    uidLength,
    blockNumber,
    0,
    keyA
  );

  // Jeigu bloko autentifikacija nepavyko, grąžinama false
  if (!authenticated) {

    Serial.print("Bloko ");
    Serial.print(blockNumber);
    Serial.println(" autentifikacija nepavyko!");

    return false;
  }

  // Bandoma nuskaityti 16 baitų iš pasirinkto atminties bloko
  bool readSuccess = nfc.mifareclassic_ReadDataBlock(
    blockNumber,
    data
  );

  // Jeigu duomenų nuskaityti nepavyko, grąžinama false
  if (!readSuccess) {

    Serial.print("Nepavyko nuskaityti bloko ");
    Serial.println(blockNumber);

    return false;
  }

  // Palyginami visi 16 nuskaitytų baitų su tikėtinais duomenimis
  for (uint8_t i = 0; i < 16; i++) {

    // Jeigu bent vienas baitas nesutampa, kodas laikomas neteisingu
    if (data[i] != expectedCode[i]) {

      return false;
    }
  }

  // Jeigu visi 16 baitų sutampa, grąžinama true
  return true;
}

// =====================================
// KORTELĖS AUTENTIFIKACIJA
// =====================================

// Funkcija atlieka visos kortelės autentifikaciją.
// Tikrinami du atskiri atminties blokai ir juose saugomi kodai.
void authenticateCard(
  uint8_t *uid,
  uint8_t uidLength
) {

  // Kintamieji saugo abiejų kodų tikrinimo rezultatus
  bool babiliusOK = false;
  bool venckeviciusOK = false;

  // Pranešama apie prasidedantį autentifikacijos procesą
  Serial.println();
  Serial.println("================================");
  Serial.println("PRASIDEDA AUTENTIFIKACIJA");
  Serial.println("================================");

  // Pradedamas pirmojo kodo BABILIUS tikrinimas
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Tikrinama:");

  lcd.setCursor(0, 1);
  lcd.print("BABILIUS");

  Serial.println("Tikrinamas 16 blokas...");

  // Tikrinamas 16 atminties blokas
  babiliusOK = checkAccessCode(
    uid,
    uidLength,
    BLOCK_BABILIUS,
    codeBabilius
  );

  // Pradedamas antrojo kodo VENCKEVICIUS tikrinimas
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Tikrinama:");

  lcd.setCursor(0, 1);
  lcd.print("VENCKEVICIUS");

  Serial.println("Tikrinamas 42 blokas...");

  // Tikrinamas 42 atminties blokas
  venckeviciusOK = checkAccessCode(
    uid,
    uidLength,
    BLOCK_VENCKEVICIUS,
    codeVenckevicius
  );

  // Prieiga suteikiama tik tuo atveju,
  // jeigu abu kodai yra teisingi
  if (babiliusOK && venckeviciusOK) {

    Serial.println("BABILIUS: TEISINGAS");
    Serial.println("VENCKEVICIUS: TEISINGAS");

    Serial.println("AUTENTIFIKACIJA SEKME!");

    // Iškviečiama sėkmingos autentifikacijos funkcija
    accessGranted("BABILIUS + VENCKEVICIUS");

  }
  else {

    // Jeigu bent vienas kodas neteisingas,
    // autentifikacija laikoma nesėkminga
    Serial.println("AUTENTIFIKACIJA NEPAVYKO!");

    // Parodomi abiejų kodų tikrinimo rezultatai
    Serial.print("BABILIUS: ");
    Serial.println(babiliusOK ? "TEISINGAS" : "NETEISINGAS");

    Serial.print("VENCKEVICIUS: ");
    Serial.println(venckeviciusOK ? "TEISINGAS" : "NETEISINGAS");

    // Iškviečiama prieigos atmetimo funkcija
    accessDenied();
  }
}

// =====================================
// KORTELĖS PAŠALINIMO LAUKIMAS
// =====================================

// Funkcija laukia, kol naudotojas pašalins NFC kortelę
// iš skaitytuvo veikimo zonos.
void waitForCardRemoval() {

  Serial.println("Patraukite kortele!");

  // Ciklas kartojamas tol, kol kortelė vis dar aptinkama
  while (true) {

    // Masyvas kortelės UID identifikatoriui saugoti
    uint8_t testUid[7];

    // Kintamasis kortelės UID ilgiui saugoti
    uint8_t testLength;

    // Tikrinama, ar kortelė vis dar yra skaitytuvo veikimo zonoje
    // Laukimo laikas - 200 milisekundžių
    uint8_t stillPresent = nfc.readPassiveTargetID(
      PN532_MIFARE_ISO14443A,
      testUid,
      &testLength,
      200
    );

    // Jeigu kortelė neaptinkama, ciklas nutraukiamas
    if (!stillPresent) {
      break;
    }

    // Trumpa pauzė prieš kitą kortelės tikrinimą
    delay(100);
  }

  Serial.println("Kortele pasalinta.");
  Serial.println("Galima naudoti kita kortele!");

  // LCD ekrane vėl parodomas sistemos laukimo pranešimas
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("NFC SISTEMA VEIKIA");

  lcd.setCursor(0, 1);
  lcd.print("Pridekite kortele");
}

// =====================================
// SETUP
// =====================================

// setup() funkcija vykdoma vieną kartą,
// kai Arduino plokštė įjungiama arba perkraunama.
void setup() {

  // Pradedama serijinė komunikacija su kompiuteriu
  // Nustatomas 9600 bitų per sekundę greitis
  Serial.begin(9600);

  // Nustatomi komponentų kontaktai kaip išvesties kontaktai
  pinMode(BUZZER, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);

  // Nustatoma pradinė LED ir buzzer būsena
  digitalWrite(BUZZER, LOW);
  digitalWrite(RED_LED, HIGH);
  digitalWrite(GREEN_LED, LOW);

  // Prijungiamas servo variklis prie nurodyto kontakto
  myServo.attach(SERVO_PIN);

  // Servo variklis nustatomas į pradinę 0 laipsnių padėtį
  myServo.write(0);

  // Paleidžiama I2C komunikacija su LCD ekranu
  Wire.begin();

  // Inicializuojamas LCD ekranas ir įjungiamas jo apšvietimas
  lcd.init();
  lcd.backlight();

  // Parodomas pradinis sistemos paleidimo pranešimas
  lcd.setCursor(0, 0);
  lcd.print("NFC SISTEMA");

  lcd.setCursor(0, 1);
  lcd.print("Paleidziama...");

  // Paleidžiamas PN532 NFC skaitytuvas
  nfc.begin();

  // Nuskaitoma PN532 programinės įrangos versija
  uint32_t versiondata = nfc.getFirmwareVersion();

  // Tikrinama, ar NFC skaitytuvas buvo aptiktas
  if (!versiondata) {

    // Jeigu skaitytuvas nerastas, pateikiamas klaidos pranešimas
    Serial.println("PN532 NERASTAS!");

    lcd.clear();
    lcd.print("PN532 NERASTAS!");

    // Programa sustabdoma, nes be NFC skaitytuvo sistema neveiks
    while (1) {
      delay(100);
    }
  }

  // Sukonfigūruojamas PN532 skaitytuvo saugaus prieigos modulio režimas
  nfc.SAMConfig();

  // Pranešama, kad NFC skaitytuvas sėkmingai paleistas
  Serial.println("PN532 sekmingai paleistas!");
  Serial.println("Autentifikacijos sistema paruosta.");

  // Parodomas sistemos pasirengimo naudoti pranešimas
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("NFC SISTEMA VEIKIA");

  lcd.setCursor(0, 1);
  lcd.print("Pridekite kortele");
}

// =====================================
// LOOP
// =====================================

// loop() funkcija nuolat kartojama,
// kol Arduino plokštė yra įjungta.
void loop() {

  // Kintamasis saugo NFC kortelės aptikimo rezultatą
  uint8_t success;

  // Masyvas kortelės unikaliam identifikatoriui (UID) saugoti
  uint8_t uid[7];

  // Kintamasis UID identifikatoriaus ilgiui saugoti
  uint8_t uidLength;

  // Laukiama, kol NFC skaitytuvas aptiks kortelę.
  // Nurodomas MIFARE ISO14443A kortelės tipas
  // ir 500 milisekundžių laukimo laikas.
  success = nfc.readPassiveTargetID(
    PN532_MIFARE_ISO14443A,
    uid,
    &uidLength,
    500
  );

  // Jeigu kortelė aptikta, pradedamas autentifikacijos procesas
  if (success) {

    Serial.println();
    Serial.println("KORTELE APTIKTA!");

    // Iškviečiama funkcija, kuri patikrina abu kortelės kodus
    authenticateCard(uid, uidLength);

    // Po autentifikacijos laukiama, kol kortelė bus pašalinta
    // Tai neleidžia pakartotinai atlikti autentifikacijos
    // laikant tą pačią kortelę prie skaitytuvo
    waitForCardRemoval();
  }
}
