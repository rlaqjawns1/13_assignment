#include <Servo.h>

// Arduino pin assignment
#define PIN_SERVO 10

// configurable parameters
#define _DUTY_MIN 500   // servo full clock-wise position (0 degree)
#define _DUTY_NEU 1500  // servo neutral position (90 degree)
#define _DUTY_MAX 2500  // servo full counter-clockwise position (180 degree)

// **수정 1: 시작/끝 위치를 서보의 물리적 한계로 설정 (180도 구동)**
#define _POS_START _DUTY_MIN    // servo start position (0도)
#define _POS_END   _DUTY_MAX    // servo end position (180도)

#define _SERVO_SPEED 3 // servo speed limit (unit: degree/second)
#define INTERVAL 20     // servo update interval (unit: msec)

// global variables
unsigned long last_sampling_time; // unit: msec

Servo myservo;

// 왕복에 사용되던 toggle_interval 관련 변수는 기능 제거를 위해 그대로 두지만, loop에서는 사용되지 않습니다.
int duty_change_per_interval; // maximum duty difference per interval
int duty_target;    // Target duty time
int duty_curr;      // Current duty time

int toggle_interval; // 토글에 필요한 인터벌 횟수 (setup에서 계산만 함)
int toggle_interval_cnt; // (loop에서 사용하지 않음)

void setup() {
  // initialize GPIO pins
  myservo.attach(PIN_SERVO);  
  
  // 목표 지점을 _POS_END로 설정하고 _POS_START에서 시작 (단방향)
  duty_target = _POS_END; 
  duty_curr = _POS_START; 
  myservo.writeMicroseconds(duty_curr);
  
  // initialize serial port
  Serial.begin(57600);

  // Duty Change = (Duty Range / Angle Range) * Speed * Time Interval
  
  float duty_per_degree = (float)(_DUTY_MAX - _DUTY_MIN) / 180.0f;  
  float target_duty_change = duty_per_degree * _SERVO_SPEED * ( (float)INTERVAL / 1000.0f );

  // 계산 결과가 0이 되는 것을 방지하기 위해 최소 1 microsecond를 보장합니다.
  duty_change_per_interval = (int)(target_duty_change + 0.5f); // 반올림을 위해 0.5f 추가
  if (duty_change_per_interval < 1) {
      duty_change_per_interval = 1; // 최소 1us 이동 보장
  }

  Serial.print("duty_change_per_interval:");
  Serial.println(duty_change_per_interval);
  
  // **왕복 기능은 제거하지만, 기존 변수 선언 유지를 위해 계산 로직은 남깁니다.**
  toggle_interval = (int)(
      (180.0f / _SERVO_SPEED) * 1000.0f / INTERVAL + 0.5f
  );
  toggle_interval_cnt = toggle_interval; // 초기화 로직도 유지
  
  // initialize last sampling time
  last_sampling_time = 0;
}

void loop() {
  // wait until next sampling time. 
  if (millis() < (last_sampling_time + INTERVAL))
    return;

  // **추가: 목표에 도달하면 구동을 중지합니다 (단방향)**
  if (duty_curr == duty_target) {
    return;
  }

  // adjust duty_curr toward duty_target by duty_change_per_interval
  // 단방향 (_POS_START에서 _POS_END) 이동만 처리
  if (duty_target > duty_curr) {
    duty_curr += duty_change_per_interval;
    if (duty_curr > duty_target)
        duty_curr = duty_target;
  } 
  // else 구문은 _POS_END에서 _POS_START로 돌아가는 왕복 기능이었으므로,
  // 목표가 _POS_END인 단방향 구동에서는 사실상 작동하지 않습니다.

  // update servo position
  myservo.writeMicroseconds(duty_curr);

  // output the read value to the serial port
  Serial.print("Step:"); Serial.print(duty_change_per_interval);
  Serial.print(", Target:"); Serial.print(duty_target);
  Serial.print(", Current:"); Serial.println(duty_curr);

  
  // update last sampling time
  last_sampling_time += INTERVAL;
}
