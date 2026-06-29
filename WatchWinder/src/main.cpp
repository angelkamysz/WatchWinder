#include <Arduino.h>
#include <AccelStepper.h>

// --- Motor wiring ---
#define IN1 D1
#define IN2 D2
#define IN3 D3
#define IN4 D4
#define STEPS_PER_REV 2048  // 28BYJ-48 gearbox

// AccelStepper in FULL4WIRE mode - Makes it quieter when running
AccelStepper motor(AccelStepper::FULL4WIRE, IN1, IN3, IN2, IN4);

// --- Motion parameters ---
const int    TURNS_PER_DAY   = 800;          // Miyota 9015 ideal TPD
const int    STEPS_PER_TURN  = STEPS_PER_REV;
const float  SECONDS_PER_DAY = 86400.0;
const float  STEPS_PER_DAY   = TURNS_PER_DAY * STEPS_PER_TURN;
const float  STEP_RATE       = STEPS_PER_DAY / SECONDS_PER_DAY; // ≈16.6 steps/s

// --- Cycle timing ---
const int RUN_TIME_SEC  = 30;   // spin duration
const int REST_TIME_SEC = 90;   // rest duration

// --- Soft-ramp tuning ---
const float MAX_SPEED   = STEP_RATE;     // target steady-state speed
const float ACCEL       = STEP_RATE * 5; // ramp up/down rate (higher = faster ramp)
const unsigned long RAMP_END_MARGIN_MS = 1000; // shorten ramp slightly at end

void setup() {
  Serial.begin(115200);
  motor.setMaxSpeed(MAX_SPEED);
  motor.setAcceleration(ACCEL);
  Serial.println("Watch Winder (Miyota 9015, CW only, smooth ramp, ~700 TPD)");
}

void runCycleSmooth() {
  unsigned long startTime = millis();
  unsigned long endTime   = startTime + RUN_TIME_SEC * 1000UL;

  // Acceleration phase
  Serial.println("Ramping up...");
  motor.setSpeed(0);
  for (float s = 0; s < MAX_SPEED; s += ACCEL * 0.02) { // step ramp
    motor.setSpeed(s);
    motor.runSpeed();
    delay(20);
  }

  // Constant-speed phase
  Serial.println("Constant CW speed...");
  while (millis() < endTime - RAMP_END_MARGIN_MS) {
    motor.setSpeed(MAX_SPEED);
    motor.runSpeed();
    yield(); // let Wi-Fi tasks run
  }

  // Deceleration phase
  Serial.println("Ramping down...");
  for (float s = MAX_SPEED; s > 0; s -= ACCEL * 0.02) {
    motor.setSpeed(s);
    motor.runSpeed();
    delay(20);
  }

  Serial.println("Cycle complete. Resting...");
  delay(REST_TIME_SEC * 1000UL);
}

void loop() {
  runCycleSmooth(); // always CW for Miyota 9015
}
