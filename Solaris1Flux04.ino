/*
6 Bandeaux LEDs WS2812B avec scenario pilotable via keypad
Sauvegarde des paramtres en EEPROM
Fonctions des touches
Touche	Action
1	      Lancer animation Flux 1
2	      Lancer animation Flux 2

5	      Stop animation (fade out propre)
A	      Ralentir flux (Sauvegarde EEPROM)
B	      Accélérer flux (Sauvegarde EEPROM)
3	      Traînée +  (Sauvegarde EEPROM)
4	      Traînée −  (Sauvegarde EEPROM)
*/

#include <FastLED.h>
#include <Keypad.h>
#include <EEPROM.h>


// ================= CONFIG GLOBALE =================
#define BRIGHTNESS 60
#define LED_TYPE WS2812B
#define COLOR_ORDER GRB

// ================= LED COUNTS =================
#define STRIP_D2_LEDS 22
#define STRIP_SMALL  6

// ================= Address EEPROM =================
#define EEPROM_MAGIC_ADDR   0
#define EEPROM_MAGIC_VALUE  0x42

#define EEPROM_SCENARIO     1
#define EEPROM_SPEED_H      2
#define EEPROM_SPEED_L      3
#define EEPROM_FADE         4
#define EEPROM_REVERSE      5
//Le MAGIC permet de savoir si l’EEPROM contient déjà des données valides.

// ================= LED ARRAYS =================
CRGB stripD2[STRIP_D2_LEDS]; // Horizontal
CRGB stripD3[STRIP_SMALL]; // Load 1
CRGB stripD10[STRIP_SMALL]; // Source 1
CRGB stripD11[STRIP_SMALL]; // Source 2
CRGB stripD12[STRIP_SMALL]; // Load 2
CRGB stripD13[STRIP_SMALL]; // Source 3

// ================= KEYPAD =================
const byte ROWS = 2;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'}
};

byte rowPins[ROWS] = {4, 5};
byte colPins[COLS] = {6, 7,8,9};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// ================= ÉTAT =================
bool animationActive = false;
bool reverseFlux = false;

// vitesse
uint16_t speedDelay = 100;
const uint16_t SPEED_MIN = 20;
const uint16_t SPEED_MAX = 250;

// traînée
uint8_t fadeAmount = 90;

// animation
uint8_t flowPos = 0;
uint8_t hueD2 = 0;

unsigned long lastUpdate = 0;

uint8_t currentScenario = 1;


// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  loadSettings();
  animationActive = false; // sécurité

  Serial.println(F("Systeme demarre"));
  Serial.println(F("Solaris1Flux04"));

  FastLED.setBrightness(BRIGHTNESS);

  FastLED.addLeds<LED_TYPE, 2,  COLOR_ORDER>(stripD2,  STRIP_D2_LEDS);
  FastLED.addLeds<LED_TYPE, 3,  COLOR_ORDER>(stripD3,  STRIP_SMALL);
  FastLED.addLeds<LED_TYPE, 10, COLOR_ORDER>(stripD10, STRIP_SMALL);
  FastLED.addLeds<LED_TYPE, 11, COLOR_ORDER>(stripD11, STRIP_SMALL);
  FastLED.addLeds<LED_TYPE, 12, COLOR_ORDER>(stripD12, STRIP_SMALL);
  FastLED.addLeds<LED_TYPE, 13, COLOR_ORDER>(stripD13, STRIP_SMALL);

  FastLED.clear();
  FastLED.show();
}

// ================= LOOP =================
void loop() {
  handleKeypad();

  if (!animationActive) return;

  unsigned long now = millis();
  if (now - lastUpdate >= speedDelay) {
    lastUpdate = now;
    switch (currentScenario) {
      case 1: animationFlux(); break;
      case 2: animationFluxScenario2(); break;
    }
    FastLED.show();
  }
}

// ================= GESTION KEYPAD =================
void handleKeypad() {
  char key = keypad.getKey();
  if (!key) return;

  // ===== AFFICHAGE SERIE =====
  Serial.print(F("Touche appuyee : "));
  Serial.println(key);

  switch (key) {
    case '1': currentScenario = 1; animationActive = true; break;

    case '2':
      currentScenario = 2;
      animationActive = true;
      break;


    case '5': fadeOutStop(); break;

    case 'A': if (speedDelay < SPEED_MAX) speedDelay += 10; saveSettings(); break;
    case 'B': if (speedDelay > SPEED_MIN) speedDelay -= 10; saveSettings(); break;

    //case '2': reverseFlux = !reverseFlux; break;
    case '3': if (fadeAmount < 120) fadeAmount += 10; saveSettings(); break;
    case '4': if (fadeAmount > 20)  fadeAmount -= 10; saveSettings();break;
  }
}
// ================= ANIMATION =================
void animationFlux() {

  // --- D2 : ambiance couleur ---
  fill_solid(stripD2, STRIP_D2_LEDS, CHSV(hueD2++, 255, 180));

  // --- fade traînée ---
  fadeToBlackBy(stripD3,  STRIP_SMALL, fadeAmount);
  fadeToBlackBy(stripD10, STRIP_SMALL, fadeAmount);
  fadeToBlackBy(stripD11, STRIP_SMALL, fadeAmount);
  fadeToBlackBy(stripD12, STRIP_SMALL, fadeAmount);
  fadeToBlackBy(stripD13, STRIP_SMALL, fadeAmount);

  // positions
  uint8_t posNormal  = flowPos;
  uint8_t posInverse = (STRIP_SMALL - 1) - flowPos;

  const uint8_t fluxHue = 0;
  const uint8_t fluxBrightness = 90;
  CRGB fluxColor = CHSV(fluxHue, 255, fluxBrightness);

  // ===== FLUX NORMAL =====
  stripD10[posNormal] = fluxColor;
  stripD11[posNormal] = fluxColor;
  stripD13[posNormal] = fluxColor;

  // ===== FLUX INVERSÉ =====
  stripD3[posInverse]  = fluxColor;
  stripD12[posInverse] = fluxColor;

  // avance
  flowPos = (flowPos + 1) % STRIP_SMALL;
}

// ================= STOP PROPRE =================
void fadeOutStop() {
  for (int i = 0; i < 40; i++) {
    fadeToBlackBy(stripD2,  STRIP_D2_LEDS, 20);
    fadeToBlackBy(stripD3,  STRIP_SMALL,   20);
    fadeToBlackBy(stripD10, STRIP_SMALL,   20);
    fadeToBlackBy(stripD11, STRIP_SMALL,   20);
    fadeToBlackBy(stripD12, STRIP_SMALL,   20);
    fadeToBlackBy(stripD13, STRIP_SMALL,   20);
    FastLED.show();
    delay(10);
  }
  animationActive = false;
}

void animationFluxScenario2() {

  // --- D2 : ambiance couleur ---
  fill_solid(stripD2, STRIP_D2_LEDS, CHSV(hueD2++, 255, 180));

  // --- fade traînée ---
  fadeToBlackBy(stripD3,  STRIP_SMALL, fadeAmount);
  fadeToBlackBy(stripD10, STRIP_SMALL, fadeAmount);
  fadeToBlackBy(stripD11, STRIP_SMALL, fadeAmount);
  fadeToBlackBy(stripD12, STRIP_SMALL, fadeAmount);
  fadeToBlackBy(stripD13, STRIP_SMALL, fadeAmount);

  // positions
  uint8_t posNormal  = flowPos;
  uint8_t posInverse = (STRIP_SMALL - 1) - flowPos;

  // --- couleurs ---
  const uint8_t fluxHueMain = 0;    // rouge (D10, D11, D3, D12)
  const uint8_t fluxHueD13  = 160;  // bleu / cyan pour D13

  const uint8_t fluxBrightness = 90;

  CRGB fluxColorMain = CHSV(fluxHueMain, 255, fluxBrightness);
  CRGB fluxColorD13  = CHSV(fluxHueD13,  255, fluxBrightness);

  // --- flux NORMAL ---
  stripD10[posNormal] = fluxColorMain;
  stripD11[posNormal] = fluxColorMain;

  // --- flux INVERSÉ ---
  stripD3[posInverse]  = fluxColorMain;
  stripD12[posInverse] = fluxColorMain;

  // --- D13 couleur spécifique ---
  stripD13[posInverse] = fluxColorD13;

  // avance
  flowPos = (flowPos + 1) % STRIP_SMALL;
}

void saveSettings() {
  EEPROM.update(EEPROM_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
  EEPROM.update(EEPROM_SCENARIO, currentScenario);

  EEPROM.update(EEPROM_SPEED_H, highByte(speedDelay));
  EEPROM.update(EEPROM_SPEED_L, lowByte(speedDelay));

  EEPROM.update(EEPROM_FADE, fadeAmount);
  EEPROM.update(EEPROM_REVERSE, reverseFlux);
}

void loadSettings() {
  if (EEPROM.read(EEPROM_MAGIC_ADDR) != EEPROM_MAGIC_VALUE) {
    Serial.println(F("EEPROM vierge"));
    return;
  }

  currentScenario = EEPROM.read(EEPROM_SCENARIO);
  speedDelay = word(
    EEPROM.read(EEPROM_SPEED_H),
    EEPROM.read(EEPROM_SPEED_L)
  );

  fadeAmount  = EEPROM.read(EEPROM_FADE);
  reverseFlux = EEPROM.read(EEPROM_REVERSE);

  Serial.println(F("Parametres EEPROM charges"));
}

