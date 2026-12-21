/*
 * Dual-Rail Power Supply from a 555 Astable: Rail Monitor
 * ---------------------------------------------------------
 * The 555 runs as an astable oscillator; its output drives a charge-pump
 * voltage inverter (two diodes and two capacitors) that generates a negative
 * rail from a single positive supply, giving the +V / 0 / -V pair that op-amp
 * circuits need. The original project built and tested this driving a fan.
 *
 * This monitor measures what the original could only observe on a meter:
 *   - the oscillator frequency on INT0
 *   - both rails through dividers (the negative rail via a level shifter)
 *   - rail symmetry and load regulation against the no-load reading
 *
 * Original: B.Tech project, SRM Institute of Science and Technology, 2018.
 * Author: Gudipudi Sravan Kumar | MIT License
 */
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const uint8_t PIN_OSC = 2, PIN_VPOS = A0, PIN_VNEG = A1, PIN_ZERO = A2;
const float DIV_POS = 3.0;             // 20k / 10k divider on the positive rail
const float DIV_NEG = 3.0;             // same divider, referenced to the +5 V bias
const float VREF = 5.0;

LiquidCrystal_I2C lcd(0x27, 16, 2);
volatile unsigned long lastEdge = 0, period = 0;
float noLoadPos = 0, noLoadNeg = 0;
bool calibrated = false;

void onEdge() {
  unsigned long now = micros();
  if (lastEdge) period = now - lastEdge;
  lastEdge = now;
}

float readAvg(uint8_t pin) {
  long s = 0;
  for (uint8_t i = 0; i < 32; i++) s += analogRead(pin);
  return s / 32.0 * VREF / 1023.0;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_OSC, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_OSC), onEdge, RISING);
  lcd.init();
  lcd.backlight();
  lcd.print("Dual rail monitor");
  delay(800);
  Serial.println(F("time_ms,freq_hz,v_pos,v_neg,asymmetry_pct,reg_pos_pct,reg_neg_pct"));
}

void loop() {
  static unsigned long lastUi = 0;
  if (millis() - lastUi < 500) return;
  lastUi = millis();

  noInterrupts();
  unsigned long p = period;
  unsigned long last = lastEdge;
  interrupts();
  float freq = (p && micros() - last < 500000UL) ? 1e6 / p : 0;

  float vpos = readAvg(PIN_VPOS) * DIV_POS;
  // the negative rail is biased up by the mid-rail reference before division
  float vmid = readAvg(PIN_ZERO);
  float vneg = (readAvg(PIN_VNEG) - vmid) * DIV_NEG;

  if (!calibrated && freq > 100) {           // first stable reading = no load
    noLoadPos = vpos; noLoadNeg = vneg; calibrated = true;
  }
  float asym = (vpos + vneg) == 0 ? 0 : 100.0 * (vpos + vneg) / vpos;   // ideal: 0 %
  float regP = noLoadPos ? 100.0 * (noLoadPos - vpos) / noLoadPos : 0;
  float regN = noLoadNeg ? 100.0 * (noLoadNeg - vneg) / noLoadNeg : 0;

  lcd.setCursor(0, 0);
  if (freq < 1) { lcd.print("555 not running "); }
  else { lcd.print("f="); lcd.print(freq, 0); lcd.print("Hz       "); }
  lcd.setCursor(0, 1);
  lcd.print("+"); lcd.print(vpos, 2); lcd.print(" "); lcd.print(vneg, 2); lcd.print("V ");

  Serial.print(millis()); Serial.print(','); Serial.print(freq, 1); Serial.print(',');
  Serial.print(vpos, 3); Serial.print(','); Serial.print(vneg, 3); Serial.print(',');
  Serial.print(asym, 1); Serial.print(','); Serial.print(regP, 1); Serial.print(',');
  Serial.println(regN, 1);
}
