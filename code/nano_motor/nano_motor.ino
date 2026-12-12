#include <SPI.h>
#include <Wire.h>
#include <RF24.h>

const bool NO_LINK_FULL_SPEED = true;

const float KP = 2.0;
const float KD = 0.4;
const int MAX_CORR = 60;
const float YAW_SCALE = 0.6;

const int ROLL_SIGN = 1;
const int PITCH_SIGN = 1;
const int YAW_SIGN = 1;

const bool DEBUG_SERIAL = true;

#define AIN1 6
#define BIN1 3
#define AIN1_2 5
#define BIN1_2 9

#define CE_PIN 7
#define CSN_PIN 8

RF24 radio(CE_PIN, CSN_PIN);
const byte address[6] = "00001";

struct DataPacket
{
  int throttle;
  int yaw;
};
DataPacket data = {0, 0};

const unsigned long LINK_TIMEOUT_MS = 500;
bool radioOk = false;
bool linked = false;
unsigned long lastReceive = 0;
unsigned long lastPrint = 0;

const uint8_t MPU_ADDR = 0x68;
bool mpuOk = false;
float gyroOffX = 0, gyroOffY = 0, gyroOffZ = 0;
float roll = 0, pitch = 0;
float rollRate = 0, pitchRate = 0;
unsigned long lastMicros = 0;

int motorOut[4] = {0, 0, 0, 0};

int16_t read16()
{
  int16_t hi = Wire.read();
  int16_t lo = Wire.read();
  return (hi << 8) | lo;
}

bool mpuInit()
{
  Wire.begin();
  Wire.setClock(400000);
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0)
    return false;

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x1A);
  Wire.write(0x03);
  Wire.endTransmission();
  return true;
}

bool mpuRead(int16_t &ax, int16_t &ay, int16_t &az,
             int16_t &gx, int16_t &gy, int16_t &gz)
{
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0)
    return false;
  if (Wire.requestFrom(MPU_ADDR, (uint8_t)14) != 14)
    return false;
  ax = read16();
  ay = read16();
  az = read16();
  read16();
  gx = read16();
  gy = read16();
  gz = read16();
  return true;
}

void calibrateGyro()
{
  long sx = 0, sy = 0, sz = 0;
  int n = 0;
  for (int i = 0; i < 500; i++)
  {
    int16_t ax, ay, az, gx, gy, gz;
    if (mpuRead(ax, ay, az, gx, gy, gz))
    {
      sx += gx;
      sy += gy;
      sz += gz;
      n++;
    }
    delay(3);
  }
  if (n > 0)
  {
    gyroOffX = (float)sx / n;
    gyroOffY = (float)sy / n;
    gyroOffZ = (float)sz / n;
  }
}

void updateAttitude()
{
  unsigned long now = micros();
  float dt = (now - lastMicros) / 1000000.0;
  lastMicros = now;
  if (dt <= 0 || dt > 0.1)
    dt = 0.01;

  int16_t ax, ay, az, gx, gy, gz;
  if (!mpuRead(ax, ay, az, gx, gy, gz))
    return;

  rollRate = (gx - gyroOffX) / 131.0;
  pitchRate = (gy - gyroOffY) / 131.0;

  float accRoll = atan2((float)ay, (float)az) * RAD_TO_DEG;
  float accPitch = atan2(-(float)ax, sqrt((float)ay * ay + (float)az * az)) * RAD_TO_DEG;

  roll = 0.98 * (roll + rollRate * dt) + 0.02 * accRoll;
  pitch = 0.98 * (pitch + pitchRate * dt) + 0.02 * accPitch;
}

void writeMotors(int m1, int m2, int m3, int m4)
{
  motorOut[0] = constrain(m1, 0, 255);
  motorOut[1] = constrain(m2, 0, 255);
  motorOut[2] = constrain(m3, 0, 255);
  motorOut[3] = constrain(m4, 0, 255);
  analogWrite(AIN1, motorOut[0]);
  analogWrite(BIN1, motorOut[1]);
  analogWrite(AIN1_2, motorOut[2]);
  analogWrite(BIN1_2, motorOut[3]);
}

void setAllMotors(int v) { writeMotors(v, v, v, v); }

void setup()
{
  Serial.begin(115200);

  pinMode(AIN1, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(AIN1_2, OUTPUT);
  pinMode(BIN1_2, OUTPUT);

  setAllMotors(0);

  radioOk = radio.begin() && radio.isChipConnected();
  if (radioOk)
  {
    radio.setChannel(100);
    radio.setDataRate(RF24_250KBPS);
    radio.setPALevel(RF24_PA_LOW);
    radio.openReadingPipe(1, address);
    radio.startListening();
    Serial.println(F("[RADIO] OK"));
  }
  else
  {
    Serial.println(F("[RADIO] NRF24L01 nu raspunde!"));
  }

  mpuOk = mpuInit();
  if (mpuOk)
  {
    Serial.println(F("[MPU] OK - calibrez giroscopul, nu misca drona..."));
    calibrateGyro();
    Serial.println(F("[MPU] calibrat"));
  }
  else
  {
    Serial.println(F("[MPU] MPU6050 nu raspunde! Merg fara stabilizare."));
  }

  lastMicros = micros();
  lastReceive = millis();
  Serial.println(F("[START]"));
}

void loop()
{
  if (radioOk && radio.available())
  {
    while (radio.available())
    {
      radio.read(&data, sizeof(data));
    }
    lastReceive = millis();
    if (!linked)
      Serial.println(F("[LINK] conectat"));
    linked = true;
  }
  if (linked && millis() - lastReceive > LINK_TIMEOUT_MS)
  {
    linked = false;
    Serial.println(F("[LINK] pierdut"));
  }

  if (mpuOk)
    updateAttitude();

  if (linked)
  {
    int thr = map(constrain(data.throttle, 0, 100), 0, 100, 0, 255);

    if (thr < 13)
    {
      setAllMotors(0);
    }
    else
    {
      float rollCorr = 0, pitchCorr = 0;
      if (mpuOk)
      {
        rollCorr = ROLL_SIGN * (KP * roll + KD * rollRate);
        pitchCorr = PITCH_SIGN * (KP * pitch + KD * pitchRate);
        rollCorr = constrain(rollCorr, -MAX_CORR, MAX_CORR);
        pitchCorr = constrain(pitchCorr, -MAX_CORR, MAX_CORR);
      }
      float yawCmd = YAW_SIGN * data.yaw * YAW_SCALE;

      int m1 = thr + pitchCorr - rollCorr + yawCmd;
      int m2 = thr + pitchCorr + rollCorr - yawCmd;
      int m3 = thr - pitchCorr - rollCorr - yawCmd;
      int m4 = thr - pitchCorr + rollCorr + yawCmd;
      writeMotors(m1, m2, m3, m4);
    }
  }
  else
  {
    setAllMotors(NO_LINK_FULL_SPEED ? 255 : 0);
  }

  if (DEBUG_SERIAL && millis() - lastPrint > 250)
  {
    lastPrint = millis();
    Serial.print(linked ? F("[ZBOR] ") : F("[FARA LINK] "));
    Serial.print(F("thr="));
    Serial.print(data.throttle);
    Serial.print(F(" yaw="));
    Serial.print(data.yaw);
    Serial.print(F(" roll="));
    Serial.print(roll, 1);
    Serial.print(F(" pitch="));
    Serial.print(pitch, 1);
    Serial.print(F(" | M1="));
    Serial.print(motorOut[0]);
    Serial.print(F(" M2="));
    Serial.print(motorOut[1]);
    Serial.print(F(" M3="));
    Serial.print(motorOut[2]);
    Serial.print(F(" M4="));
    Serial.println(motorOut[3]);
  }
}