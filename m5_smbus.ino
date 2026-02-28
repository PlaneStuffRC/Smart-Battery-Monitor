#include <Arduino.h>
#include <Wire.h>
#include <M5Unified.h>

// ================== DATA MODEL ==================
struct BatteryData {
  bool okT=false, okV=false, okI=false, okRSOC=false, okASOC=false;
  bool okRem=false, okFCC=false, okDsgn=false, okCycles=false;
  float tempC=0, voltV=0, curA=0, rsoc=0, asoc=0;
  uint16_t rem=0, fcc=0, dsgn=0, cycles=0;
} g;

static bool gLoadUI = false;   // doar indicator UI (NU atinge I2C)



// ----------- SBS / SMBus addresses --------------
#define ADR_BAT          0x0B   // 7-bit
#define CMD_TEMPERATURE  0x08   // 0.1 K (word, unsigned)
#define CMD_VOLTAGE      0x09   // mV (word, unsigned)
#define CMD_CURRENT      0x0A   // mA (word, signed)
#define CMD_RSOC         0x0D   // %  (word, unsigned)
#define CMD_ASOC         0x0E   // %  (word, unsigned)
#define CMD_REMAINING    0x0F   // mAh (word, unsigned)
#define CMD_FULLCHG      0x10   // mAh (word, unsigned)
#define CMD_CYCLECOUNT   0x17   // cycles (word, unsigned)
#define CMD_DESIGNCAP    0x18   // mAh (word, unsigned)
#define CMD_BATTERY_STATUS 0x16   // SBS BatteryStatus (word)

// --- Buton M5 Dial pe GPIO42 (fără M5.update)
#define BTN_PIN 42

// debounce pentru buton
static bool btnLast = true;       // cu INPUT_PULLUP, butonul „neapăsat” = HIGH
static uint32_t btnLastMs = 0;
static const uint32_t BTN_DEBOUNCE_MS = 40;

static bool sbsWriteByte(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ADR_BAT);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static bool sbsWriteWordLE(uint8_t reg, uint16_t val) {
  Wire.beginTransmission(ADR_BAT);
  Wire.write(reg);
  Wire.write((uint8_t)(val & 0xFF));   // LSB
  Wire.write((uint8_t)(val >> 8));     // MSB
  return Wire.endTransmission() == 0;
}


// ---------- SMBus helpers (no PEC) --------------
static bool sbsReadWordU(uint8_t cmd, uint16_t& val) {
  Wire.beginTransmission(ADR_BAT);
  Wire.write(cmd);
  if (Wire.endTransmission(false) != 0) return false;   // repeated START, no STOP
  uint8_t n = Wire.requestFrom((uint16_t)ADR_BAT, (uint8_t)2);
  if (n != 2) return false;
  uint8_t lo = Wire.read(), hi = Wire.read();
  val = (uint16_t)hi << 8 | lo;    // little-endian
  return true;
}
static bool sbsReadWordS(uint8_t cmd, int16_t& sval) {
  uint16_t u;
  if (!sbsReadWordU(cmd, u)) return false;
  sval = (int16_t)u;
  return true;
}

// --------------- UI state -----------------------
static int W=0, H=0, CX=0, CY=0, R=0;
static uint16_t BG = BLACK;

// ---------- format helpers cu fallback "--" -----
static String fmtVolt() { if(!g.okV) return "--.-- V";  char b[16]; snprintf(b,sizeof(b),"%.3f V", g.voltV); return b; }
static String fmtCurr() { if(!g.okI) return "--- mA";   char b[16]; snprintf(b,sizeof(b),"%.0f mA", g.curA*1000.0f); return b; }
static String fmtTemp() { if(!g.okT) return "--.-C";  char b[16]; snprintf(b,sizeof(b),"%.1f C", g.tempC); return b; }
static String fmtRS()   { if(!g.okRSOC) return "RSOC --%"; char b[16]; snprintf(b,sizeof(b),"RSOC %.0f%%", g.rsoc); return b; }
static String fmtAS()   { if(!g.okASOC) return "ASOC --%"; char b[16]; snprintf(b,sizeof(b),"ASOC %.0f%%", g.asoc); return b; }
static String fmtRem()  { if(!g.okRem)  return "Remaining: ----";
  char b[32]; snprintf(b,sizeof(b),"Remaining: %u mAh", g.rem); return b; }
static String fmtFCC()  { if(!g.okFCC)  return "FullCharge: ----";
  char b[32]; snprintf(b,sizeof(b),"FullCharge: %u mAh", g.fcc); return b; }
static String fmtDsgn() { if(!g.okDsgn) return "DesignCap: ----";
  char b[32]; snprintf(b,sizeof(b),"DesignCap: %u mAh", g.dsgn); return b; }
static String fmtCyc()  { if(!g.okCycles) return "Cycles: --";
  char b[32]; snprintf(b,sizeof(b),"Cycles: %u", g.cycles); return b; }

// ---------- utilitar: curăță bandă + text centrat ----------
static void drawLineCentered(const String &s, int y, int ts=2, int bandH=26) {
  auto &d = M5.Display;
  d.fillRect(0, y - bandH/2, W, bandH, BG);
  d.setTextSize(ts);
  d.setTextDatum(MC_DATUM);
  d.setTextColor(WHITE, BG);
  d.drawString(s, CX, y);
}

// ---------- badge LOAD (mic, centrat) ----------
static void drawLoadBadge() {
  auto &d = M5.Display;
  const char* txt = gLoadUI ? "LOAD: ON" : "LOAD: OFF";
  const int h = 15;
  const int w = 84;              // mic
  const int x = CX - w/2;
  const int y = 10;              // sub marginea de sus
  uint16_t box = gLoadUI ? d.color888(0,120,0) : d.color888(80,80,80);

  // curăță zona vechiului badge
  d.fillRect(x-2, y-2, w+4, h+4, BG);
  // badge
  d.fillRoundRect(x, y, w, h, 6, box);

  d.setTextSize(1);
  d.setTextDatum(MC_DATUM);
  d.setTextColor(WHITE, box);
  d.drawString(txt, CX, y + h/2);
}


// ---------- UI layout (încape pe cerc 240×240) ----------
static void drawFrameStatic() {
  auto &d = M5.Display;
  d.fillScreen(BG);

  // ghidaje subtile pe margine
  d.drawCircle(CX, CY, R-2,  d.color888(40,40,40));
  d.drawCircle(CX, CY, R-16, d.color888(25,25,25));

  // titlu (puțin mai jos)
  d.setTextDatum(MC_DATUM);
  d.setTextSize(2);
  d.setTextColor(RED, BG);
  d.drawString("SMBus Battery", CX, 36);

  // hint jos
  d.setTextSize(1);
  d.setTextColor(d.color888(160,160,160), BG);
  d.drawString("I2C ADR 0x0B", CX, H-12);

  // === ADĂUGAT: badge mic, centrat sus ===
  drawLoadBadge();

// curățăm benzile unde vom desena dinamic
// (poziții ridicate ca să încapă frumos în cerc)
d.fillRect(0, 64,  W, 34, BG);  // Voltage (TS=3)       y≈76
d.fillRect(0, 96,  W, 28, BG);  // Temp + Current (TS=2) y≈110
d.fillRect(0, 122, W, 26, BG);  // RSOC + ASOC (TS=2)    y≈135

// două rânduri separate: Remaining și FullCharge (ambele TS=1)
d.fillRect(0, 150, W, 22, BG);  // Remaining  (centru ≈ 161)
d.fillRect(0, 172, W, 22, BG);  // FullCharge (centru ≈ 183)

// + încă un rând pentru Cycle Count
d.fillRect(0, 194, W, 22, BG);  // CycleCount (centru ≈ 205)

}

static void drawDynamic() {
  // y-urile țintă (aliniate cu benzile din drawFrameStatic)
  const int yV     = 76;   // Voltage mare
  const int yTI    = 110;  // Temp + Current pe o linie (Temp înainte)
  const int ySOC   = 135;  // RSOC + ASOC (pe aceeași linie)
  const int yRem   = 161;  // Remaining (TS=1)
  const int yFull  = 183;  // FullCharge (TS=1)
  const int yCycle = 205;  // Cycle Count (TS=1)

  // 1) Voltage mare, singur pe linie
  drawLineCentered(fmtVolt(), yV, 3, 34);

  // 2) Temp + Current (Temp în față)
  drawLineCentered(fmtTemp() + "   " + fmtCurr(), yTI, 2, 28);

  // 3) RSOC + ASOC simetric față de centru (fără calc. de lățime)
  {
    auto &d = M5.Display;
    const int y     = ySOC;
    const int bandH = 26;
    const int HALF  = 60;   // ajustează 50..80 după preferință

    // curățăm banda SOC
    d.fillRect(0, y - bandH/2, W, bandH, BG);
    d.setTextSize(2);
    d.setTextColor(WHITE, BG);
    d.setTextDatum(MC_DATUM);

    // ASOC la stânga, RSOC la dreapta (ambele centrate pe punctele lor)
    d.drawString(fmtAS(), CX - HALF, y);
    d.drawString(fmtRS(), CX + HALF, y);
  }

  // 4) Cycle Count — linie separată, centrată
  drawLineCentered(fmtCyc(), yCycle, 1, 22);

  // 5) Remaining & 6) FullCharge — linii separate, centrate
  drawLineCentered(fmtRem(), yRem, 1, 22);
  drawLineCentered(fmtFCC(), yFull, 1, 22);
}


// --------------- SETUP / LOOP -------------------
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);

  Serial.begin(115200);
  delay(100);

  // I2C intern (M5Dial / StampS3): SDA=G11, SCL=G12 @100kHz
  Wire.begin(11, 12, 100000);
  pinMode(BTN_PIN, INPUT_PULLUP);

  // ecran rotund 240x240
  M5.Display.setRotation(0);
  M5.Display.setBrightness(220);
  W = M5.Display.width();
  H = M5.Display.height();
  CX = W/2; CY = H/2; R = min(W,H)/2;
  BG = BLACK;

  drawFrameStatic();
  drawDynamic(); // va afișa “--” până vin citirile
}

// --------- detectare LOAD (FET enable) ----------
// 1) Încearcă BatteryStatus(0x16): considerăm bitul "Discharging" = 1 => LOAD ON
//    În practica TI, "Discharging" poate fi reflectat în BatteryStatus.
// 2) Fallback: dacă curentul (A) este negativ sub un prag mic, presupunem LOAD ON.
static bool isLoadOn() {
  uint16_t stat;
  // Încearcă să citești BatteryStatus (0x16)
  if (sbsReadWordU(CMD_BATTERY_STATUS, stat)) {
    // presupunem că bitul 0x0010 = "Discharging" (variază între implementări)
    if (stat & 0x0010) return true;
  }
  // Fallback: folosește semnul curentului (g.curA în A)
  // Prag mic (5 mA) ca să evităm zgomotul aproape de 0.
  if (g.okI && g.curA < -0.005f) return true;
  return false;
}


void loop() {
  // --- citiri SBS (dacă eșuează, lăsăm flagul false -> textul pune “--”) ---
  uint16_t u16; int16_t s16;

// --- handler buton: la APĂSARE -> scriem 0x22 în registrul 0x00 ---
bool now = digitalRead(BTN_PIN);      // HIGH = neapăsat, LOW = apăsat
uint32_t ms = millis();

if (now != btnLast && (ms - btnLastMs) > BTN_DEBOUNCE_MS) {
  btnLast = now;
  btnLastMs = ms;

  // detectează front căzător (apasare)
  if (now == LOW) {
    // scriere SMBus: reg 0x00 <- 0x22 (BYTE)
    bool ok = sbsWriteWordLE(0x00, 0x0022);
    delay(10); 
     //(opțional) vezi în serial dacă a mers:
     Serial.println(ok ? "Btn: write 0x22->0x00 OK" : "Btn: write FAIL");
  }
}



  g.okV = sbsReadWordU(CMD_VOLTAGE, u16);         g.voltV  = g.okV ? u16 / 1000.0f : 0.0f;
  g.okI = sbsReadWordS(CMD_CURRENT, s16);         g.curA   = g.okI ? s16 / 1000.0f : 0.0f;
  g.okT = sbsReadWordU(CMD_TEMPERATURE, u16);     g.tempC  = g.okT ? (u16 / 10.0f) - 273.15f : 0.0f;
  g.okRSOC = sbsReadWordU(CMD_RSOC, u16);         g.rsoc   = g.okRSOC ? (float)u16 : 0.0f;
  g.okASOC = sbsReadWordU(CMD_ASOC, u16);         g.asoc   = g.okASOC ? (float)u16 : 0.0f;
  g.okRem  = sbsReadWordU(CMD_REMAINING, u16);    g.rem    = g.okRem ? u16 : 0;
  g.okFCC  = sbsReadWordU(CMD_FULLCHG,   u16);    g.fcc    = g.okFCC ? u16 : 0;
  g.okDsgn = sbsReadWordU(CMD_DESIGNCAP, u16);    g.dsgn   = g.okDsgn ? u16 : 0;
  g.okCycles = sbsReadWordU(CMD_CYCLECOUNT, u16); g.cycles = g.okCycles ? u16 : 0;


  // --- update LOAD badge din status/curent ---
  bool newLoad = isLoadOn();
  if (newLoad != gLoadUI) {
    gLoadUI = newLoad;
    drawLoadBadge();   // redesenează doar badge-ul mic
  }

  // --- redraw doar textele dinamice (fără artefacte) ---
  drawDynamic();

  delay(200);
}
