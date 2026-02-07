/*
  RoboIMU.h - Library for handling IMU math (Roll, Pitch, Yaw)
  Created for ESP32 Super Mini
*/
#ifndef RoboIMU_h
#define RoboIMU_h

#include "Arduino.h"

class RoboIMU {
  public:
    // Constructor
    RoboIMU();

    // The main function to crunch numbers. Call this every loop.
    // Inputs: Acceleration (m/s^2) and Gyro (rad/s)
    void update(float ax, float ay, float az, float gx, float gy, float gz);

    // Getters to read the calculated angles (in Degrees)
    float getRoll();
    float getPitch();
    float getYaw();

  private:
    // Variables to store the current state
    float _roll, _pitch, _yaw;
    unsigned long _lastTime;

    // --- FUTURE KALMAN VARIABLES ---
    // When you implement Kalman later, you will add covariance matrices here
    // float _P[2][2]; // Error covariance
    // float _K[2];    // Kalman gain
};

#endif