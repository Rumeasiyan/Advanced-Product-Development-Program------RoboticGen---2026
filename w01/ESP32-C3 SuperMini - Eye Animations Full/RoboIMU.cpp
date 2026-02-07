/*
  RoboIMU.cpp - Implementation of IMU math
*/
#include "RoboIMU.h"
#include <math.h>

RoboIMU::RoboIMU() {
  _roll = 0;
  _pitch = 0;
  _yaw = 0;
  _lastTime = millis();
}

void RoboIMU::update(float ax, float ay, float az, float gx, float gy, float gz) {
  // 1. Calculate Time Elapsed (dt)
  unsigned long currentTime = millis();
  float dt = (currentTime - _lastTime) / 1000.0;
  _lastTime = currentTime;

  // 2. Calculate Roll & Pitch (Accelerometer only)
  // Roll: Rotation around X-axis
  // Pitch: Rotation around Y-axis
  float roll_rad = atan2(ay, az);
  float pitch_rad = atan2(-ax, sqrt(ay * ay + az * az));

  // Convert to degrees
  _roll = roll_rad * 180.0 / PI;
  _pitch = pitch_rad * 180.0 / PI;

  // 3. Calculate Yaw (Gyroscope Integration)
  // Gyro Z is in radians/second. Convert to degrees/second then multiply by time.
  float gyroZ_deg = gz * 180.0 / PI;
  _yaw += gyroZ_deg * dt;
}

float RoboIMU::getRoll() {
  return _roll;
}

float RoboIMU::getPitch() {
  return _pitch;
}

float RoboIMU::getYaw() {
  return _yaw;
}