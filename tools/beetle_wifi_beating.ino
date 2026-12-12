// ESP32-C3 (DFRobot Beetle) + TCA9548A + MPU-6050 (CH0) + 4x DRV2605 + 4x LRA (CH4..7),
// driven over Wi-Fi/UDP from Unity.
//
// Packet: byte 0 = level 0..127; byte 1 = beat depth 0..255 (= 0..1); byte 2 = beat rate in 0.5 Hz steps.
// A 1-byte packet means "no beating".

#include <WiFi.h>
#include <WiFiUdp.h>
#include <Wire.h>
#include <math.h>
#include <Adafruit_DRV2605.h>

// ---------- Wi-Fi / network ----------
const char* ssid     = "ALEKSAGAMING 3252";
const char* password = "0N708=j5";
const int localPort  = 4210;

// ---------- Pins & multiplexer ----------
const int ACTION_PIN = 10;  // onboard LED
const int I2C_SDA    = 5;
const int I2C_SCL    = 4;

const uint8_t TCA_ADDR = 0x70;
const uint8_t MPU_CH   = 0;
const uint8_t MPU_ADDR = 0x68;

const uint8_t LRA_CHANNELS[] = {4, 5, 6, 7};
const int NUM_LRA_CH = sizeof(LRA_CHANNELS) / sizeof(LRA_CHANNELS[0]);
const uint8_t ALL_LRA_MASK = (1 << 4) | (1 << 5) | (1 << 6) | (1 << 7); // 0xF0

const uint8_t DRV_ADDR = 0x5A;
const uint8_t REG_RTP  = 0x02;                  // real-time playback input

// ---------- Timing ----------
const uint32_t UPDATE_US     = 2000;   // actuator update period: 500 Hz
const uint32_t TIMEOUT_MS    = 300;    // no packet for this long -> off
const uint32_t MPU_PRINT_MS  = 5000;   // print MPU-6050 readings every 5 seconds
const uint32_t IP_PRINT_MS   = 10000;  // print Wi-Fi IP every 10 seconds

WiFiUDP udp;
Adafruit_DRV2605 drv;

bool mpuReady = false;
bool drvOk[4] = {false, false, false, false};

// Latest command from Unity
int      level        = 0;       // 0..127
float    depth        = 0.0f;    // 0..1
float    rateHz       = 0.0f;
uint32_t lastPacketMs = 0;
bool     everReceived = false;

// Generator & print state
float    phase        = 0.0f;
uint32_t lastUpdateUs = 0;
int      lastWritten  = -1;
uint32_t lastMpuPrintMs = 0;
uint32_t lastIpPrintMs  = 0;

// ---------- Multiplexer / register helpers ----------
void tcaSelect(uint8_t mask) {
  Wire.beginTransmission(TCA_ADDR);
  Wire.write(mask);
  Wire.endTransmission();
}

void writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(DRV_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

uint8_t readReg(uint8_t reg) {
  Wire.beginTransmission(DRV_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom((int)DRV_ADDR, 1);
  return Wire.available() ? Wire.read() : 0;
}

// ---------- LRA setup (same as beetle_wifi_unity.ino) ----------
void configureWidebandLRA() {
  writeReg(0x01, 0x00);                  // out of standby
  writeReg(0x1A, 0x80);                  // N_ERM_LRA = 1 (LRA mode)
  writeReg(0x1D, readReg(0x1D) | 0x01);  // LRA open-loop
  writeReg(0x1D, readReg(0x1D) & ~0x08); // signed RTP data (0..127)
  writeReg(0x20, 60);                    // OL_LRA_PERIOD: 60 x 98.46 us ~ 170 Hz
  writeReg(0x17, 91);                    // OD_CLAMP ~ 2.0 V (21.96 mV per step)
}

bool initDriverOnChannel(uint8_t channel) {
  tcaSelect(1 << channel);
  delay(10);

  if (!drv.begin(&Wire)) {
    Serial.printf("  [FAIL] CH%d: DRV2605 not found at 0x%02X\n", channel, DRV_ADDR);
    return false;
  }

  drv.useLRA();   // sets N_ERM_LRA (must come after begin())
  configureWidebandLRA();

  uint8_t fb = readReg(0x1A);
  bool isLra = (fb & 0x80) != 0;
  Serial.printf("  [OK]   CH%d: DRV2605 ready | FEEDBACK (0x1A) = 0x%02X | LRA mode: %s\n",
                channel, fb, isLra ? "YES" : "NO");

  drv.setMode(DRV2605_MODE_REALTIME);
  drv.setRealtimeValue(0);
  return true;
}

// ---------- MPU-6050 on Channel 0 ----------
bool initMPU6050() {
  tcaSelect(1 << MPU_CH);
  delay(15);

  Wire.beginTransmission(MPU_ADDR);
  if (Wire.endTransmission() != 0) {
    Serial.printf("  [FAIL] CH%d: MPU-6050 not found at 0x%02X\n", MPU_CH, MPU_ADDR);
    return false;
  }

  // Wake up MPU-6050 (PWR_MGMT_1 0x6B -> 0x00)
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0) {
    Serial.printf("  [FAIL] CH%d: MPU-6050 wake-up write failed\n", MPU_CH);
    return false;
  }

  Serial.printf("  [OK]   CH%d: MPU-6050 initialized at 0x%02X\n", MPU_CH, MPU_ADDR);
  return true;
}

void printMPUReading() {
  if (!mpuReady) {
    Serial.println("MPU CH0: not initialized");
    return;
  }

  // Remember active mux mask so we don't disturb LRA output selection
  tcaSelect(1 << MPU_CH);
  delay(2);

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);  // ACCEL_XOUT_H
  if (Wire.endTransmission(false) != 0) {
    Serial.println("MPU CH0: register address error");
    tcaSelect(ALL_LRA_MASK);
    return;
  }

  uint8_t got = Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)14, (uint8_t)true);
  if (got < 14) {
    Serial.println("MPU CH0: incomplete I2C read");
    tcaSelect(ALL_LRA_MASK);
    return;
  }

  int16_t ax = (Wire.read() << 8) | Wire.read();
  int16_t ay = (Wire.read() << 8) | Wire.read();
  int16_t az = (Wire.read() << 8) | Wire.read();
  Wire.read(); Wire.read();  // skip temperature raw bytes
  int16_t gx = (Wire.read() << 8) | Wire.read();
  int16_t gy = (Wire.read() << 8) | Wire.read();
  int16_t gz = (Wire.read() << 8) | Wire.read();

  // Restore all 4 LRA channels for real-time playback
  tcaSelect(ALL_LRA_MASK);

  float ax_g   = ax / 16384.0f;
  float ay_g   = ay / 16384.0f;
  float az_g   = az / 16384.0f;
  float gx_dps = gx / 131.0f;
  float gy_dps = gy / 131.0f;
  float gz_dps = gz / 131.0f;

  Serial.printf("MPU CH0 | Accel (g): X=%.2f Y=%.2f Z=%.2f | Gyro (deg/s): X=%.1f Y=%.1f Z=%.1f\n",
                ax_g, ay_g, az_g, gx_dps, gy_dps, gz_dps);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  pinMode(ACTION_PIN, OUTPUT);

  Serial.println("\n=== INIT SEQUENCE START (ESP32-C3 + TCA9548A + MPU-6050 + 4x DRV2605) ===");

  // 1. I2C & Multiplexer
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(400000);

  Wire.beginTransmission(TCA_ADDR);
  if (Wire.endTransmission() != 0) {
    Serial.printf("  [FAIL] TCA9548A not found at 0x%02X (SDA=%d, SCL=%d)\n",
                  TCA_ADDR, I2C_SDA, I2C_SCL);
    while (1) delay(1000);
  }
  Serial.printf("  [OK]   TCA9548A found at 0x%02X\n", TCA_ADDR);

  // 2. MPU-6050 on Channel 0
  mpuReady = initMPU6050();

  // 3. Initialise LRA channels 4, 5, 6, 7 one at a time so readReg() does not collide
  int okDrvCount = 0;
  for (int i = 0; i < NUM_LRA_CH; i++) {
    drvOk[i] = initDriverOnChannel(LRA_CHANNELS[i]);
    if (drvOk[i]) okDrvCount++;
  }

  if (okDrvCount == 0) {
    Serial.println("  [FAIL] No DRV2605 boards initialized on channels 4..7!");
    while (1) delay(1000);
  }

  // Select all 4 LRA channels for normal runtime updates
  tcaSelect(ALL_LRA_MASK);
  Serial.printf("  [INFO] DRV2605 ready on %d/%d channels; mux set to 0x%02X\n",
                okDrvCount, NUM_LRA_CH, ALL_LRA_MASK);

  // 4. Wi-Fi & UDP
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);
  Serial.printf("  [INFO] Connecting to Wi-Fi \"%s\"", ssid);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  WiFi.setSleep(false);  // avoid power-save packet bunching
  Serial.printf("\n  [OK]   Wi-Fi connected | IP: %s | UDP port: %d\n",
                WiFi.localIP().toString().c_str(), localPort);

  udp.begin(localPort);
  Serial.println("=== INIT SEQUENCE COMPLETE ===\n");

  lastUpdateUs   = micros();
  lastMpuPrintMs = millis();
  lastIpPrintMs  = millis();
}

void loop() {
  uint32_t nowMs = millis();

  // 1. Drain the socket; the newest valid packet wins.
  while (udp.parsePacket() > 0) {
    uint8_t buf[8];
    int n = udp.read(buf, sizeof(buf));
    if (n >= 1) {
      level = constrain((int)buf[0], 0, 127);
      if (n >= 3) {
        depth  = buf[1] / 255.0f;
        rateHz = buf[2] * 0.5f;
      } else {
        depth  = 0.0f;   // plain level packet: no beating
        rateHz = 0.0f;
      }
      lastPacketMs = nowMs;
      everReceived = true;
    }
  }

  // 2. Safety: stale or never-received -> off.
  bool alive = everReceived && ((uint32_t)(nowMs - lastPacketMs) < TIMEOUT_MS);

  // 3. Generate and write at a fixed rate, using the measured time step.
  uint32_t nowUs = micros();
  if ((uint32_t)(nowUs - lastUpdateUs) >= UPDATE_US) {
    float dt = (uint32_t)(nowUs - lastUpdateUs) * 1e-6f;
    lastUpdateUs = nowUs;

    phase += rateHz * dt;
    phase -= floorf(phase);
    // Raised cosine: peaks keep the level, dips go down by `depth`. Never above the level.
    float mod = 1.0f - depth * 0.5f * (1.0f - cosf(2.0f * (float)M_PI * phase));
    int out = alive ? (int)lroundf(level * mod) : 0;
    out = constrain(out, 0, 127);

    if (out != lastWritten) {
      writeReg(REG_RTP, (uint8_t)out);   // all 4 LRA channels (mux has 0xF0 selected)
      lastWritten = out;
      digitalWrite(ACTION_PIN, out > 10 ? HIGH : LOW);
    }
  }

  // 4. Every 5 s print MPU-6050 accelerometer & gyroscope values.
  if ((uint32_t)(nowMs - lastMpuPrintMs) >= MPU_PRINT_MS) {
    lastMpuPrintMs = nowMs;
    printMPUReading();
  }

  // 5. Every 10 s print the IP, handy because the hotspot can hand out a new one.
  if ((uint32_t)(nowMs - lastIpPrintMs) >= IP_PRINT_MS) {
    lastIpPrintMs = nowMs;
    Serial.println("IP: " + WiFi.localIP().toString() + (alive ? "  (receiving)" : "  (no packets)"));
  }
}
