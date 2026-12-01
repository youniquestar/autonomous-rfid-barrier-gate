/*
  RFID AUTONOMOUS BARRIER GATE
  Arduino Nano | BTS7960 | Toyota/Denso wiper motor | RC522 | 2x NC limit switches

  Library needed (Library Manager): "MFRC522" by GithubCommunity

  FIRST RUN
    1. Upload, open Serial Monitor at 115200.
    2. The first card you tap becomes the MASTER card (3 long beeps).
    3. Tap MASTER  -> learn mode (both LEDs on, 10 s).
       Tap a new card to ADD it (2 short beeps), tap a stored card to REMOVE it (1 long beep).
       Tap MASTER again (or wait) to leave learn mode.
    4. Tap a stored card -> gate opens, auto-closes after AUTO_CLOSE_MS.

  LEDs:   CLOSED = red | OPEN = green | OPENING = green blink | CLOSING = red blink
          LEARN = both | FAULT = red fast blink
  FAULT:  tap MASTER to clear and re-home the gate.

  SAFETY NOTES
    - Limit switches are wired NC: an open circuit (broken wire) reads as "limit hit".
    - Obstruction sensor must be wired so a broken wire also reads as "obstructed".
    - Pull-down resistors on RPWM/LPWM/R_EN/L_EN keep the driver off while the Nano resets.
*/

#include <SPI.h>
#include <MFRC522.h>
#include <EEPROM.h>
#include <avr/wdt.h>

// ===================== OPTIONS =====================
#define DEBUG_SERIAL          1     // 0 = no serial output
#define USE_OBSTRUCTION       1     // 0 ONLY for bench tests with the arm removed
#define OBSTRUCT_ACTIVE_LEVEL HIGH  // level that means "blocked". NC sensor + INPUT_PULLUP: HIGH
#define USE_CURRENT_SENSE     0     // 1 after calibrating STALL_ADC (BTS7960 IS pins -> A3)
#define STALL_ADC             600   // 0-1023, calibrate with the DEBUG print below
#define USE_WATCHDOG          1
#define FACTORY_RESET         0     // set 1 for ONE upload to wipe master + cards, then back to 0

// ===================== PINS =====================
const uint8_t PIN_LIM_CLOSED = 2;   // NC -> pin, COM -> GND (0 deg, horizontal)
const uint8_t PIN_LIM_OPEN   = 3;   // NC -> pin, COM -> GND (90 deg, vertical)
const uint8_t PIN_LED_GREEN  = 4;
const uint8_t PIN_RPWM       = 5;   // open
const uint8_t PIN_LPWM       = 6;   // close
const uint8_t PIN_LED_RED    = 7;
const uint8_t PIN_BUZZER     = 8;   // via 2N2222
const uint8_t PIN_RFID_RST   = 9;
const uint8_t PIN_RFID_SS    = 10;  // MOSI 11, MISO 12, SCK 13 are hardware SPI
const uint8_t PIN_OBSTRUCT   = A0;
const uint8_t PIN_R_EN       = A1;
const uint8_t PIN_L_EN       = A2;
const uint8_t PIN_IS         = A3;  // R_IS + L_IS tied together (optional)

// ===================== TUNING =====================
// Measure the 90-degree travel time with the arm UNMOUNTED first. Aim for 3-5 s.
// If it is still faster than ~2 s at PWM_MIN, add a mechanical reduction.
const uint8_t  PWM_MIN        = 60;     // lowest duty that still turns the motor reliably
const uint8_t  PWM_CRUISE     = 110;    // normal travel speed (0-255)
const uint8_t  PWM_CREEP      = 70;     // end-of-travel, partial moves and homing
const uint8_t  RAMP_STEP      = 3;      // duty change per ramp tick
const uint16_t RAMP_MS        = 10;     // ramp tick period
const uint16_t REVERSE_PAUSE  = 400;    // stop time before changing direction
const uint32_t AUTO_CLOSE_MS  = 8000;   // time held open before closing
const uint32_t CLOSE_WARN_MS  = 1500;   // beeps before closing starts
const uint32_t TRAVEL_TIMEOUT = 15000;  // max time for one full travel
const uint32_t LIMIT_RELEASE  = 2500;   // the start-side switch must release within this time
const uint32_t OBSTRUCT_FILTER= 30;     // ms the sensor must stay active
const uint32_t LEARN_TIMEOUT  = 10000;
const uint32_t SAME_CARD_MS   = 1500;
const uint8_t  CREEP_PERCENT  = 80;     // slow down after this % of the learned travel time

// ===================== TYPES / GLOBALS =====================
struct CardId { uint8_t len; uint8_t b[7]; };   // 8 bytes, supports 4- and 7-byte UIDs

enum State : uint8_t { ST_CLOSED, ST_OPENING, ST_OPEN, ST_CLOSING, ST_FAULT };
enum Fault : uint8_t { F_NONE, F_TIMEOUT, F_LIMITS, F_STALL };

const int8_t DIR_OPEN = 1, DIR_STOP = 0, DIR_CLOSE = -1;

// EEPROM layout
const uint8_t EE_MAGIC_VAL = 0xA5;
const int     EE_MAGIC = 0, EE_MASTER = 1, EE_COUNT = 9, EE_LIST = 10;
const uint8_t MAX_CARDS = 50;

MFRC522 rfid(PIN_RFID_SS, PIN_RFID_RST);

State    state = ST_CLOSED;
Fault    faultCode = F_NONE;
uint32_t stateSince = 0, warnUntil = 0, lastMoveBeep = 0, lastAlarm = 0;
bool     travelFromLimit = false, slowMode = false;
uint32_t travelOpenMs = 0, travelCloseMs = 0;   // learned once per power-up

// motor
int8_t   motorDir = 0, cmdDir = 0;
uint8_t  cmdPwm = 0, curPwm = 0;
uint32_t lastRamp = 0, stoppedAt = 0;

// cards
CardId   masterId, lastId;
bool     masterSet = false, learnMode = false;
uint8_t  cardCount = 0;
uint32_t learnSince = 0, lastReadAt = 0;

// beeper
uint8_t  beepLeft = 0;
uint16_t beepOnMs = 0, beepOffMs = 0;
bool     beepIsOn = false;
uint32_t beepT = 0;

#if DEBUG_SERIAL
  #define LOG(x)   Serial.print(x)
  #define LOGLN(x) Serial.println(x)
#else
  #define LOG(x)
  #define LOGLN(x)
#endif

// ===================== MOTOR =====================
void applyOutputs() {
  if (curPwm == 0 || motorDir == 0) {
    analogWrite(PIN_RPWM, 0);
    analogWrite(PIN_LPWM, 0);
    digitalWrite(PIN_R_EN, LOW);
    digitalWrite(PIN_L_EN, LOW);
    return;
  }
  digitalWrite(PIN_R_EN, HIGH);
  digitalWrite(PIN_L_EN, HIGH);
  if (motorDir > 0) { analogWrite(PIN_LPWM, 0); analogWrite(PIN_RPWM, curPwm); }
  else              { analogWrite(PIN_RPWM, 0); analogWrite(PIN_LPWM, curPwm); }
}

void motorStopNow() {                 // immediate, no ramp
  cmdDir = 0; cmdPwm = 0; curPwm = 0; motorDir = 0;
  stoppedAt = millis();
  applyOutputs();
}

void motorRun(int8_t dir, uint8_t pwm) { cmdDir = dir; cmdPwm = pwm; }

void motorUpdate() {                  // soft start/stop and safe direction reversal
  uint32_t now = millis();
  if (now - lastRamp < RAMP_MS) return;
  lastRamp = now;

  if (cmdDir != motorDir) {
    if (curPwm > 0) {                                   // ramp down first
      if (curPwm > PWM_MIN + 2 * RAMP_STEP) curPwm -= 2 * RAMP_STEP;
      else { curPwm = 0; motorDir = 0; stoppedAt = now; }
    } else if (cmdDir != 0 && now - stoppedAt >= REVERSE_PAUSE) {
      motorDir = cmdDir; curPwm = PWM_MIN;              // start above stiction
    }
  } else if (motorDir != 0) {
    if (curPwm < cmdPwm) {
      uint16_t n = curPwm + RAMP_STEP;
      curPwm = (n > cmdPwm) ? cmdPwm : (uint8_t)n;
    } else if (curPwm > cmdPwm) {
      curPwm = (curPwm - cmdPwm > RAMP_STEP) ? curPwm - RAMP_STEP : cmdPwm;
    }
  }
  applyOutputs();
}

// ===================== INPUTS =====================
// NC switch + INPUT_PULLUP: idle = LOW (closed to GND), actuated OR wire broken = HIGH.
bool limitHit(uint8_t pin) {
  for (uint8_t i = 0; i < 3; i++) {
    if (digitalRead(pin) == LOW) return false;
    delayMicroseconds(300);
  }
  return true;
}

bool obstructed() {
#if USE_OBSTRUCTION
  static bool active = false;
  static uint32_t since = 0;
  if (digitalRead(PIN_OBSTRUCT) == OBSTRUCT_ACTIVE_LEVEL) {
    if (!active) { active = true; since = millis(); }
    return millis() - since >= OBSTRUCT_FILTER;
  }
  active = false;
  return false;
#else
  return false;
#endif
}

bool stalled() {
#if USE_CURRENT_SENSE
  static uint32_t overSince = 0;
  if (motorDir == 0 || millis() - stateSince < 700) { overSince = 0; return false; }  // ignore inrush
  int adc = analogRead(PIN_IS);
#if DEBUG_SERIAL
  static uint32_t lastPrint = 0;
  if (millis() - lastPrint > 500) { lastPrint = millis(); Serial.print(F("IS adc=")); Serial.println(adc); }
#endif
  if (adc < STALL_ADC) { overSince = 0; return false; }
  if (!overSince) overSince = millis();
  return millis() - overSince > 250;
#else
  return false;
#endif
}

// ===================== BEEPER / LEDS =====================
void startBeep(uint8_t n, uint16_t onMs, uint16_t offMs) {
  beepLeft = n; beepOnMs = onMs; beepOffMs = offMs;
  beepIsOn = false;
  digitalWrite(PIN_BUZZER, LOW);
  beepT = millis() - offMs;           // first beep starts immediately
}

bool beeperBusy() { return beepLeft > 0 || beepIsOn; }

void beeperUpdate() {
  uint32_t now = millis();
  if (beepIsOn) {
    if (now - beepT >= beepOnMs) {
      digitalWrite(PIN_BUZZER, LOW);
      beepIsOn = false; beepT = now;
      if (beepLeft) beepLeft--;
    }
  } else if (beepLeft && now - beepT >= beepOffMs) {
    digitalWrite(PIN_BUZZER, HIGH);
    beepIsOn = true; beepT = now;
  }
}

void ledsUpdate() {
  bool slow = (millis() / 250) & 1;
  bool g = false, r = false;
  if (learnMode) { g = true; r = true; }
  else switch (state) {
    case ST_CLOSED:  r = true; break;
    case ST_OPEN:    g = true; break;
    case ST_OPENING: g = slow; break;
    case ST_CLOSING: r = slow; break;
    case ST_FAULT:   r = (millis() / 120) & 1; break;
  }
  digitalWrite(PIN_LED_GREEN, g);
  digitalWrite(PIN_LED_RED, r);
}

// ===================== STATE MACHINE =====================
void enterState(State s) {
  state = s;
  stateSince = millis();
  switch (s) {
    case ST_OPENING: motorRun(DIR_OPEN,  PWM_CREEP); break;
    case ST_CLOSING: motorRun(DIR_CLOSE, PWM_CREEP); break;
    default:         motorStopNow();                 break;
  }
  LOG(F("state=")); LOGLN((uint8_t)s);
}

void fault(Fault f) {
  faultCode = f;
  lastAlarm = millis();
  enterState(ST_FAULT);
  startBeep(5, 300, 150);
  LOG(F("FAULT code=")); LOGLN((uint8_t)f);
}

uint8_t travelSpeed() {
  if (slowMode || !travelFromLimit) return PWM_CREEP;
  uint32_t ref = (state == ST_OPENING) ? travelOpenMs : travelCloseMs;
  if (ref && millis() - stateSince > ref * CREEP_PERCENT / 100) return PWM_CREEP;
  return PWM_CRUISE;
}

void reverseToOpen() {                // obstruction / stall while closing
  motorStopNow();
  travelFromLimit = false;
  startBeep(3, 80, 80);
  enterState(ST_OPENING);
}

void homeGate() {
  bool c = limitHit(PIN_LIM_CLOSED), o = limitHit(PIN_LIM_OPEN);
  slowMode = false;
  if (c && o) { fault(F_LIMITS); return; }
  if (c)      { enterState(ST_CLOSED); return; }
  if (o)      { enterState(ST_OPEN);   return; }
  // Position unknown: warn, then close slowly (obstruction sensor still active)
  slowMode = true; travelFromLimit = false;
  warnUntil = millis() + 2000;
  startBeep(4, 200, 150);
  enterState(ST_CLOSING);
}

void accessGranted() {
  startBeep(1, 120, 0);
  switch (state) {
    case ST_CLOSED:  travelFromLimit = true;  enterState(ST_OPENING); break;
    case ST_OPEN:    stateSince = millis();                          break;  // restart auto-close timer
    case ST_CLOSING: motorStopNow(); travelFromLimit = false; enterState(ST_OPENING); break;
    default: break;
  }
}

// ===================== CARD STORAGE =====================
bool readUid(CardId &id) {
  if (rfid.uid.size == 0 || rfid.uid.size > 7) return false;   // 10-byte UIDs unsupported
  memset(id.b, 0, sizeof(id.b));
  id.len = rfid.uid.size;
  memcpy(id.b, rfid.uid.uidByte, id.len);
  return true;
}

bool sameId(const CardId &a, const CardId &b) { return a.len == b.len && memcmp(a.b, b.b, a.len) == 0; }

int8_t findCard(const CardId &id) {
  CardId c;
  for (uint8_t i = 0; i < cardCount; i++) {
    EEPROM.get(EE_LIST + i * sizeof(CardId), c);
    if (sameId(c, id)) return i;
  }
  return -1;
}

void addCard(const CardId &id) {
  EEPROM.put(EE_LIST + cardCount * sizeof(CardId), id);
  cardCount++;
  EEPROM.update(EE_COUNT, cardCount);
}

void removeCard(uint8_t idx) {        // move the last record into the gap
  CardId last;
  EEPROM.get(EE_LIST + (cardCount - 1) * sizeof(CardId), last);
  EEPROM.put(EE_LIST + idx * sizeof(CardId), last);
  cardCount--;
  EEPROM.update(EE_COUNT, cardCount);
}

void printId(const CardId &id) {
#if DEBUG_SERIAL
  for (uint8_t i = 0; i < id.len; i++) { if (id.b[i] < 0x10) Serial.print('0'); Serial.print(id.b[i], HEX); Serial.print(' '); }
#endif
}

void handleCard(const CardId &id) {
  uint32_t now = millis();
  LOG(F("card: ")); printId(id); LOGLN("");

  if (!masterSet) {                                   // first card ever = master
    masterId = id; masterSet = true; cardCount = 0;
    EEPROM.put(EE_MASTER, masterId);
    EEPROM.update(EE_COUNT, 0);
    EEPROM.update(EE_MAGIC, EE_MAGIC_VAL);
    startBeep(3, 300, 150);
    LOGLN(F("master stored"));
    return;
  }

  bool isMaster = sameId(id, masterId);

  if (learnMode) {
    if (isMaster) { learnMode = false; startBeep(1, 400, 0); return; }
    int8_t idx = findCard(id);
    if (idx >= 0)                  { removeCard(idx); startBeep(1, 600, 0);   LOGLN(F("removed")); }
    else if (cardCount < MAX_CARDS){ addCard(id);     startBeep(2, 100, 100); LOGLN(F("added")); }
    else                           { startBeep(6, 60, 60);                    LOGLN(F("memory full")); }
    learnSince = now;
    return;
  }

  if (isMaster) {
    if (state == ST_FAULT)                         { startBeep(2, 150, 100); homeGate(); }
    else if (state == ST_CLOSED || state == ST_OPEN){ learnMode = true; learnSince = now; startBeep(2, 150, 100); }
    return;
  }

  if (findCard(id) >= 0) accessGranted();
  else { startBeep(3, 80, 80); LOGLN(F("denied")); }
}

void rfidPoll() {
  static uint32_t lastPoll = 0;
  if (millis() - lastPoll < 100) return;
  lastPoll = millis();
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;

  CardId id;
  bool ok = readUid(id);
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  if (!ok) { startBeep(3, 80, 80); return; }

  uint32_t now = millis();
  if (sameId(id, lastId) && now - lastReadAt < SAME_CARD_MS) { lastReadAt = now; return; }
  lastId = id; lastReadAt = now;
  handleCard(id);
}

void rfidHealth() {                   // re-initialise the reader if SPI/power glitched
  static uint32_t t = 0;
  if (millis() - t < 10000) return;
  t = millis();
  byte v = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  if (v == 0x00 || v == 0xFF) {
    LOGLN(F("RC522 not responding - reinit"));
    rfid.PCD_Init();
    rfid.PCD_SetAntennaGain(MFRC522::RxGain_max);
  }
}

// ===================== SETUP / LOOP =====================
void setup() {
  // Outputs first, all OFF
  const uint8_t outs[] = { PIN_R_EN, PIN_L_EN, PIN_RPWM, PIN_LPWM, PIN_LED_GREEN, PIN_LED_RED, PIN_BUZZER };
  for (uint8_t i = 0; i < sizeof(outs); i++) { pinMode(outs[i], OUTPUT); digitalWrite(outs[i], LOW); }

  pinMode(PIN_LIM_CLOSED, INPUT_PULLUP);
  pinMode(PIN_LIM_OPEN,   INPUT_PULLUP);
  pinMode(PIN_OBSTRUCT,   INPUT_PULLUP);
  pinMode(PIN_IS, INPUT);

#if DEBUG_SERIAL
  Serial.begin(115200);
  Serial.println(F("RFID barrier gate booting"));
#endif

  SPI.begin();
  rfid.PCD_Init();
  rfid.PCD_SetAntennaGain(MFRC522::RxGain_max);

#if FACTORY_RESET
  EEPROM.update(EE_MAGIC, 0xFF);
  LOGLN(F("FACTORY RESET - set FACTORY_RESET back to 0 and re-upload"));
#endif

  masterSet = (EEPROM.read(EE_MAGIC) == EE_MAGIC_VAL);
  if (masterSet) {
    EEPROM.get(EE_MASTER, masterId);
    cardCount = EEPROM.read(EE_COUNT);
    if (cardCount > MAX_CARDS) cardCount = 0;
  } else {
    LOGLN(F("No master card yet: tap the card to use as MASTER"));
  }
  LOG(F("cards stored: ")); LOGLN(cardCount);

  // Lamp + buzzer self-test
  digitalWrite(PIN_LED_GREEN, HIGH); digitalWrite(PIN_LED_RED, HIGH);
  digitalWrite(PIN_BUZZER, HIGH); delay(120); digitalWrite(PIN_BUZZER, LOW);
  delay(250);

#if USE_WATCHDOG
  wdt_enable(WDTO_2S);
#endif

  homeGate();
}

void loop() {
#if USE_WATCHDOG
  wdt_reset();
#endif
  const uint32_t now = millis();
  const bool limClosed = limitHit(PIN_LIM_CLOSED);
  const bool limOpen   = limitHit(PIN_LIM_OPEN);
  const bool obs       = obstructed();

  // Both switches "hit" at once = broken wire / wiring fault
  if (limClosed && limOpen && state != ST_FAULT) fault(F_LIMITS);

  switch (state) {
    case ST_OPENING:
      if (limOpen) {
        if (!travelOpenMs && travelFromLimit && !slowMode) travelOpenMs = now - stateSince;
        enterState(ST_OPEN);
      }
      else if (now - stateSince > TRAVEL_TIMEOUT)                  fault(F_TIMEOUT);
      else if (limClosed && now - stateSince > LIMIT_RELEASE)      fault(F_LIMITS);
      else if (stalled())                                          fault(F_STALL);
      else motorRun(DIR_OPEN, travelSpeed());
      break;

    case ST_OPEN:
      if (obs) stateSince = now;                                   // hold open while blocked
      else if (now - stateSince >= AUTO_CLOSE_MS) {
        travelFromLimit = true;
        warnUntil = now + CLOSE_WARN_MS;
        startBeep(3, 200, 300);
        enterState(ST_CLOSING);
      }
      break;

    case ST_CLOSING:
      if (now < warnUntil) { motorRun(DIR_STOP, 0); stateSince = now; }   // warning beeps first
      else if (limClosed) {
        if (!travelCloseMs && travelFromLimit && !slowMode) travelCloseMs = now - stateSince;
        slowMode = false;
        enterState(ST_CLOSED);
      }
      else if (obs || stalled())                                   reverseToOpen();
      else if (now - stateSince > TRAVEL_TIMEOUT)                  fault(F_TIMEOUT);
      else if (limOpen && now - stateSince > LIMIT_RELEASE)        fault(F_LIMITS);
      else {
        motorRun(DIR_CLOSE, travelSpeed());
        if (!beeperBusy() && now - lastMoveBeep > 1000) { lastMoveBeep = now; startBeep(1, 80, 0); }
      }
      break;

    case ST_FAULT:
      motorRun(DIR_STOP, 0);
      if (!beeperBusy() && now - lastAlarm > 30000) { lastAlarm = now; startBeep(3, 300, 200); }
      break;

    case ST_CLOSED:
    default:
      break;
  }

  if (learnMode && now - learnSince > LEARN_TIMEOUT) { learnMode = false; startBeep(1, 400, 0); }

  rfidPoll();
  rfidHealth();
  motorUpdate();
  beeperUpdate();
  ledsUpdate();
}
