/*
  Arduino BMM150 - Simple Magnetometer

  This example reads the magnetic field values from the BMM150
  sensor and continuously prints them to the Serial Monitor
  or Serial Plotter.

  The circuit:
  - Arduino Nano 33 BLE Sense Rev2

  created 10 Jul 2019
  by Riccardo Rizzo

  This example code is in the public domain.
*/

#include "Arduino_BMI270_BMM150.h"
#include "math.h"

struct KalmanFilter {
  float angle;  // Filtered angle
  float bias;   // Gyro bias estimate
  float P[2][2]; // Error covariance matrix
};

KalmanFilter kalmanPitch;
KalmanFilter kalmanRoll;

// Tuning parameters
const float Q_angle = 0.001;   // Process noise (angle)
const float Q_bias  = 0.003;   // Process noise (gyro bias)
const float R_measure = 0.03;  // Measurement noise (accel)


// Offsets from calibration
const float offset_x = 22.00;
const float offset_y = -24.50;
const float offset_z = -23.00;


// Scales from calibration
const float scale_x = 48.00;
const float scale_y = 48.50;
const float scale_z = 47.00;

// Gyroscope bias values (in deg/s), from calibration
const float GYRO_BIAS_X = -0.191956;
const float GYRO_BIAS_Y =  0.023193;
const float GYRO_BIAS_Z =  0.034790;

float pitchM;
float rollM;
float pitchFold = 0;
float pitchFnew;
float rollFold = 0;
float rollFnew;

float pitchG=0;
float rollG=0;
float dt;
unsigned long millisOld;

float pitch;
float roll;

float pitch_rad;
float roll_rad;
float heading;

void setup() {
  Serial.begin(115200);
  delay(1000);
  while (!Serial);
  Serial.println("Started");

  if (!IMU.begin()) {
    Serial.println("Failed to initialize IMU!");
    while (1);
  }
  kalmanPitch.angle = 0.0;
  kalmanPitch.bias = 0.0;
  kalmanPitch.P[0][0] = 0;
  kalmanPitch.P[0][1] = 0;
  kalmanPitch.P[1][0] = 0;
  kalmanPitch.P[1][1] = 0;

  kalmanRoll = kalmanPitch; // Same initial values

  millisOld =millis();
  // Serial.print("Magnetic field sample rate = ");
  // Serial.print(IMU.magneticFieldSampleRate());
  // Serial.println(" Hz");
  // Serial.println();
  // Serial.println("Calibrated Magnetic Field (Normalized) in uT");
  // Serial.println("X\tY\tZ\tHeading");
  // Serial.print("Accelerometer sample rate = ");
  // Serial.print(IMU.accelerationSampleRate());
  // Serial.println(" Hz");
  // Serial.println();
  // Serial.println("Acceleration in G's");
  // Serial.println("X\tY\tZ");

}
float kalmanUpdate(KalmanFilter &kf, float newAngle, float newRate, float dt) {
  // Predict
  kf.angle += dt * (newRate - kf.bias);

  kf.P[0][0] += dt * (dt*kf.P[1][1] - kf.P[0][1] - kf.P[1][0] + Q_angle);
  kf.P[0][1] -= dt * kf.P[1][1];
  kf.P[1][0] -= dt * kf.P[1][1];
  kf.P[1][1] += Q_bias * dt;

  // Update
  float y = newAngle - kf.angle;
  float S = kf.P[0][0] + R_measure;
  float K0 = kf.P[0][0] / S;
  float K1 = kf.P[1][0] / S;

  kf.angle += K0 * y;
  kf.bias += K1 * y;

  float P00_temp = kf.P[0][0];
  float P01_temp = kf.P[0][1];

  kf.P[0][0] -= K0 * P00_temp;
  kf.P[0][1] -= K0 * P01_temp;
  kf.P[1][0] -= K1 * P00_temp;
  kf.P[1][1] -= K1 * P01_temp;

  return kf.angle;
}


void loop() {
  float acc_x, acc_y, acc_z;
  float cal_x, cal_y, cal_z;
  
  // float pitch;
  // float roll;
  float mag_x,mag_y,mag_z;
  float gyro_x, gyro_y, gyro_z;
  
  

  if (IMU.accelerationAvailable() && IMU.gyroscopeAvailable()) {
    IMU.readAcceleration(acc_x, acc_y, acc_z);
    IMU.readGyroscope(gyro_x, gyro_y, gyro_z);
    float acc_x_trans = -acc_y;   // Example: swap X and Y
    float acc_y_trans = -acc_x;   // Example: Y becomes Z
    float acc_z_trans = acc_z;

    gyro_x -= GYRO_BIAS_X;
    gyro_y -= GYRO_BIAS_Y;
    gyro_z -= GYRO_BIAS_Z;

    float gyro_x_trans = -gyro_y;
    float gyro_y_trans = -gyro_x;
    float gyro_z_trans = gyro_z;

      
        

    pitchM = atan2(acc_z_trans, acc_y_trans)/(2*3.14)*360;
    rollM = atan2(acc_x_trans, acc_y_trans)/(2*3.14)*360;

    rollFnew = .9*rollFold+.1*rollM;
    pitchFnew=.9*pitchFold+.1*pitchM;

    dt = (millis()-millisOld)/1000.0;
    millisOld=millis();
    // pitch = (pitchG - gyro_x_trans*dt)*.75+pitchM*.25;
    // roll = (rollG + gyro_z_trans*dt)*.75 + rollM*.25;

    // pitchG=pitchG - gyro_x_trans*dt;
    // rollG=rollG + gyro_z_trans*dt;

    // // Integrate gyro to estimate angle
    //   pitchG += -gyro_x_trans * dt;
    //   rollG  += gyro_z_trans * dt;

    //   // Apply complementary filter
    //   float alpha = 0.60;
    //   pitch = alpha * pitchG + (1 - alpha) * pitchM;
    //   roll  = alpha * rollG + (1 - alpha) * rollM;

    pitch = kalmanUpdate(kalmanPitch, pitchM, -gyro_x_trans, dt);
    roll  = kalmanUpdate(kalmanRoll, rollM, gyro_z_trans, dt);




  //   // Serial.print(x);
  //   // Serial.print('\t');
  //   // Serial.print(y);
  //   // Serial.print('\t');
  //   // Serial.print(z);
  //   // Serial.print('\t');
  //   // Serial.print(acc_x_transformed);
  //   // Serial.print('\t');
  //   // Serial.print(acc_y_transformed);
  //   // Serial.print('\t');
  //   // Serial.println(acc_z_transformed);
  // Serial.print(pitchM);  
  // Serial.print('\t');
  // Serial.print(rollM);
  // Serial.print('\t');
  // Serial.print(rollFnew);
  // Serial.print('\t');
  // Serial.print(pitchFnew);
  // Serial.print('\t');
    // Serial.print(gyro_x_trans);
    // Serial.print('\t');
    // Serial.print(gyro_y_trans);
    // Serial.print('\t');
    // Serial.println(gyro_z_trans);
    // Serial.print(pitchG);
    // Serial.print('\t');
    // Serial.println(rollG);
    // Serial.print(pitch);
    // Serial.print('\t');
    // Serial.println(roll);

  rollFold=rollFnew;
  pitchFold=pitchFnew;
  }

  if (IMU.magneticFieldAvailable()) {
    IMU.readMagneticField(mag_x, mag_y, mag_z);

    // Apply calibration
    cal_x = (mag_x - offset_x) / scale_x;
    cal_y = (mag_y - offset_y) / scale_y;
    cal_z = (mag_z - offset_z) / scale_z;

    // // Heading calculation using X and Z (depends on orientation!)
    // heading = atan2(cal_z, cal_x) / (2*3.14)*360;

    pitch_rad = pitch/360*(2*3.14159265);
    roll_rad = roll/360*(2*3.14159265);

    float cosPitch = cos(pitch_rad);
    float sinPitch = sin(pitch_rad);
    float cosRoll = cos(roll_rad);
    float sinRoll = sin(roll_rad);

    // // Step 2: Compensate magnetometer

    // float mz = cal_z * cosPitch - cal_x*sinRoll*sinPitch + cal_y*cosRoll*sinPitch;
    // float mx = cal_x * cosRoll + cal_y * sinRoll;
    // float mag_z_comp = cal_z * cosRoll - cal_x * sinRoll;
    // float mag_x_comp = cal_x * cosRoll + cal_z * sinRoll * sinPitch;

    // float mz = cal_z * cosPitch - cal_x*sinRoll*sinPitch + cal_y*cosRoll*sinPitch;
    // float mx = cal_x * cosRoll + cal_y * sinRoll;

    float mx = cal_x * cos(roll_rad) * cos(pitch_rad) 
         + cal_y * sin(roll_rad) 
         + cal_z * cos(roll_rad) * sin(pitch_rad);

    float mz = cal_x * sin(pitch_rad) 
            - cal_z * cos(pitch_rad) ;

    // 3. Project onto X-Z plane and calculate heading
    heading = -atan2(mz, mx) / (2*3.14)*360;
    

    // heading = atan2(cal_z, cal_x) / (2*3.14)*360;
    // heading = atan2(mag_z_comp, mag_x_comp) / (2*3.14)*360;   
    // heading = atan2(mx, mz) / (2*3.14)*360;

    // Output
    // Serial.print(cal_x, 3);
    // Serial.print('\t');
    // Serial.print(cal_y, 3);
    // Serial.print('\t');
    // Serial.print(cal_z, 3);
    // Serial.print('\t');
    // Serial.println(heading, 2);
      Serial.println(heading);
  }

  // Serial.print(heading);
  // Serial.print('\t');
  // Serial.print(pitch);  
  // Serial.print('\t');
  // Serial.println(roll);
  
}