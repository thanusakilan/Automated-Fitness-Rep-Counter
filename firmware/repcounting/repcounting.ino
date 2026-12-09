#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

Adafruit_MPU6050 mpu;

const int SDA_PIN = 5;
const int SCL_PIN = 4;
const unsigned long SAMPLE_INTERVAL_MS = 20;
const unsigned long REP_TIMEOUT_MS = 5000;

// The Adafruit library reports acceleration in m/s².
const float HIGH_THRESHOLD = 10.8;
const float LOW_THRESHOLD = 8.8;
const float REST_MIN = 9.4;
const float REST_MAX = 10.2;
const int REST_SAMPLES = 5;

enum class Phase {
  WaitForPull,
  WaitForTopBraking,
  WaitForTopPause,
  WaitForLowering,
  WaitForBottomBraking,
  WaitForHang
};

Phase phase = Phase::WaitForPull;
unsigned long lastSampleMs = 0;
unsigned long repStartMs = 0;
int restSamples = 0;
int reps = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);

  if (!mpu.begin()) {
    Serial.println("MPU6050 not detected");
    while (true) {
      delay(100);
    }
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_10_HZ);

  Serial.println("MPU6050 ready. Rep count: 0");
}

void loop() {
  //only progesses every 20 msec
  const unsigned long now = millis();
  if (now - lastSampleMs < SAMPLE_INTERVAL_MS) {
    return;
  }
  lastSampleMs = now;

  sensors_event_t acceleration, gyro, temperature;
  mpu.getEvent(&acceleration, &gyro, &temperature);

  const float y = acceleration.acceleration.y;

  // Rest is classified as when you are at a dead hang or at the top isometric.
  // both must be true for near rest to be classified
  const bool nearRest = y >= REST_MIN && y <= REST_MAX;

  // The first condition is false whenever phase is WaitForPull.
  // It checks the stored phase, so the timer only applies after a pull has been detected.
  //  now - repStartMs >= REP_TIMEOUT_MS, means you have 5 seconds from the moment you start a pull up to complete it
  if (phase != Phase::WaitForPull && now - repStartMs >= REP_TIMEOUT_MS) {
    phase = Phase::WaitForPull;
    restSamples = 0;
    return;
  }

  switch (phase) {
    // at dead hang this case is chosen
    case Phase::WaitForPull:
      // this will only activate if the pull-up has begun (y-value > 10.8 m/s^2)
      if (y > HIGH_THRESHOLD) {
        // then repStartMs tracks the starting time
        repStartMs = now;

        // sets current phase to look out for when the top is reached
        phase = Phase::WaitForTopBraking;
      }
      break;

    // case for when the pull-up is in effect
    case Phase::WaitForTopBraking:
      // this flags true when the sensor notices you slowing down near the top,
      // which signifies you are about to pause
      if (y < LOW_THRESHOLD) {
        restSamples = 0;

        // now that you are slowing down, set phase to 'waiting for a pause'
        phase = Phase::WaitForTopPause;
      }
      break;

    case Phase::WaitForTopPause:
      // restsamples measures how long you rest for.
      // It adds one every 20ms of rest and resets it if not in rest.
      restSamples = (nearRest ? restSamples + 1 : 0);

      // restsamples must have 5 consectutive readings of rest to classify the state as a "pause".
      // Remember that a rest is classified if y is within the 9.4-10.2 m/s^2 range
      if (restSamples >= REST_SAMPLES) {
        // once rest has been achieved for ~0.1 seconds, set phase to 'look for lowering'
        phase = Phase::WaitForLowering;
      }
      break;

    // Executes when sensor confirmed you paused at the top
    case Phase::WaitForLowering:
      // When you lower, your y value drops below 8.8 m/s^2,
      // indicating you are below the lowering threshold
      if (y < LOW_THRESHOLD) {
        // set phase to watch for braking during the downward motion
        phase = Phase::WaitForBottomBraking;
      }
      break;

    // Now in phase where sensor looking for you to slow down as you approach the bottom
    case Phase::WaitForBottomBraking:
      // y-values greater than HIGH_THRESHOLD indicate you are slowing down at the bottom
      if (y > HIGH_THRESHOLD) {
        restSamples = 0;

        // Once slowing down motion detected, set phase to look out for "dead hanging state"
        phase = Phase::WaitForHang;
      }
      break;

    // Now in phase where sensor is looking for a dead hang
    case Phase::WaitForHang:
      // evaulates true when y-values are within the resting range, and so restSamples is incremented
      restSamples = (nearRest ? restSamples + 1 : 0);

      // If restSamples is >= 5, meaning you held pause for 0.1 seconds, 1 rep is counted!
      if (restSamples >= REST_SAMPLES) {
        reps++;
        Serial.print("Rep count: ");
        Serial.println(reps);

        //sets the sensor to detect the next rep, and the accumulated rep count is kept.
        phase = Phase::WaitForPull;
      }
      break;
  }
}