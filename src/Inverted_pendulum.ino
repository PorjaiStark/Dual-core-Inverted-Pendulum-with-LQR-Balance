#include <PicoEncoder.h>
#include "hardware/timer.h"
#include <cmath>

// constant num
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// encoder val
PicoEncoder encoder_arm;
PicoEncoder encoder_pendu;

// pin
#define ARM_A   14
#define PENDU_A 12
#define PIN_PWM  26
#define PIN_IN1  18
#define PIN_IN2  19
#define PIN_STBY 17

// control val
#define sat 3.0f
#define dt  0.001f
#define AVG_N 20

#define PUSH_TIME 148
#define REST_TIME 5000
float current_pwm = 4.2f;
volatile int tick = 0;

// calibration
const float STEPS_ARM   = 33601.0f;
const float STEPS_PENDU = 4000.0f;

// state
enum State {MODE_SWINGUP, MODE_BALANCE };
volatile State current_state = MODE_SWINGUP;

// shared state val across core in main board
volatile float theta_a = 0;
volatile float theta_p = 0;
volatile float theta_a_dot = 0;
volatile float theta_p_dot = 0;
volatile float u_out = 0;

// LQR gain
float K1 = -0.3097;
float K2 = -0.4177;
float K3 = 6.7703;
float K4 = 0.1652;

// motor
void drive_motor(float v) {
  if (v > 0) {
    digitalWrite(PIN_IN1, HIGH);
    digitalWrite(PIN_IN2, LOW);
  } else if (v < 0) {
    digitalWrite(PIN_IN1, LOW);
    digitalWrite(PIN_IN2, HIGH);
  } else {
    digitalWrite(PIN_IN1, LOW);
    digitalWrite(PIN_IN2, LOW);
  }
  int pwm = (int)(std::min(std::abs(v), 12.0f) / 12.0f * 255.0f);
  analogWrite(PIN_PWM, pwm);
}

// LQR
float LQR(float a, float a_dot, float p, float p_dot) {
  return -(K1*a + K2*a_dot + K3*p + K4*p_dot);
}

float wrap_pi(float x) {
  while (x > M_PI) x -= 2.0f * M_PI;
  while (x < -M_PI) x += 2.0f * M_PI;
  return x;
}//for angle in range [-pi,pi]

// Core 1 control logic
repeating_timer_t timer;
float prev_a = 0;
float prev_p = 0;
float a_dot_buf[AVG_N] = {0};
float p_dot_buf[AVG_N] = {0};
int avg_idx = 0;

bool control_callback(repeating_timer_t *rt) {
  encoder_arm.update();
  encoder_pendu.update();

  long s_arm = encoder_arm.step;
  long s_pendu = encoder_pendu.step;

  // position calculate
    //arm
  float a = (s_arm * 2.0f * M_PI) / STEPS_ARM;
  //pendulum
  float raw_p = (s_pendu * 2.0f * M_PI) / STEPS_PENDU;
  float p = wrap_pi(raw_p + M_PI);

  // raw velocity 
  float a_dot_raw = (a - prev_a) / dt;
  float p_dot_raw = (p - prev_p) / dt;

  //for velocity next round
  prev_a = a;
  prev_p = p;

  // buffer
  a_dot_buf[avg_idx] = a_dot_raw;
  p_dot_buf[avg_idx] = p_dot_raw;

  // moving average
  float sum_a = 0;
  float sum_p = 0;
  for (int i = 0; i < AVG_N; i++) {
    sum_a += a_dot_buf[i];
    sum_p += p_dot_buf[i];
  }
  float a_dot_f = sum_a / AVG_N;
  float p_dot_f = sum_p / AVG_N;

  // update index
  avg_idx++;
  if (avg_idx >= AVG_N) avg_idx = 0;

  //save state val
  theta_a = a;
  theta_p = p;
  theta_a_dot = a_dot_f;
  theta_p_dot = p_dot_f;

  float u_command = 0.0f; // val for add voltage to system
  if (current_state == MODE_BALANCE) {
    u_command = LQR(theta_a, theta_a_dot, theta_p, theta_p_dot);
    if (u_command > sat) u_command = sat;
    else if (u_command < -sat) u_command = -sat;
  } 
  else if (current_state == MODE_SWINGUP) {
    if ((theta_p > M_PI/2 + 0.1f) || (theta_p < M_PI/2 - 0.1f)) {
      if ((theta_p_dot > 0.05f) && (theta_p_dot < 50.0f)) u_command = -2.0f;
      else if ((theta_p_dot < -0.05f) && (theta_p_dot > -50.0f)) u_command = 2.0f;
      else if (theta_p_dot == 0.0f) u_command = -sat;
      }
    else {
      u_command = 0;
    }
  } 
  else {
    u_command = 0;
  }
  drive_motor(u_command);
  u_out = u_command; 
  
  return true;
}

void setup1() {
  pinMode(PIN_PWM, OUTPUT);
  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);
  pinMode(PIN_STBY, OUTPUT);
  digitalWrite(PIN_STBY, HIGH);

  encoder_arm.begin(ARM_A);
  encoder_pendu.begin(PENDU_A);
  
  add_repeating_timer_us(-1000, control_callback, NULL, &timer);
}

void loop1() {
  
}
void setup() {
  Serial.begin(115200);
}

void loop() {
  static unsigned long last_check = 0;
  if (millis() - last_check > 10) { 
    
    if (current_state == MODE_SWINGUP && std::abs(theta_p) < 1.5f) {
      current_state = MODE_BALANCE;
      Serial.println(">> Entering BALANCE Mode"); 
    }
    else if (current_state == MODE_BALANCE && std::abs(theta_p) > 1.5f) {
      current_state = MODE_SWINGUP;
      Serial.println(">> Entering SWINGUP Mode");
      tick = 0; 
    }
    Serial.print(theta_a); Serial.print(",");
    Serial.print(theta_p); Serial.print(",");
    Serial.print(theta_a_dot); Serial.print(",");
    Serial.print(theta_p_dot); Serial.print(",");
    Serial.print(u_out); Serial.print(",");
    Serial.println(current_state); 
  
    last_check = millis(); 
  }
}
