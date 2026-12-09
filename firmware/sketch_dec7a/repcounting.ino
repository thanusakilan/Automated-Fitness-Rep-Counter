#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h> 

// MPU6050 object
Adafruit_MPU6050 mpu;
int SCL_PIN;
int SDA_PIN;

void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);
  Serial.print("STARTING UP");




 // Declaring the I2C communication
  SCL_PIN = 4;
  SDA_PIN = 5;
  Wire.begin(SDA_PIN, SCL_PIN); 

  if (!mpu.begin()) {
    Serial.println("MPU6050 NOT detected");
    while (1) {
      delay(10);
    }
  }
  Serial.println("MPU6050 detected!");

  Serial.println("MPU6050 Found!");

  // set accelerometer range to +-4G
  mpu.setAccelerometerRange(MPU6050_RANGE_4_G);

  // set gyro range to +- 500 deg/s
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);

  // set filter bandwidth to 10 Hz
  mpu.setFilterBandwidth(MPU6050_BAND_10_HZ);

  // Add a delay for stability
  delay(100);



}

void loop() {
  // put your main code here, to run repeatedly:

}
