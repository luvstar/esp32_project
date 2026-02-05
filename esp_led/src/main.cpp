#include <Arduino.h>
#include <WiFi.h>
#include "time.h"
#include <Adafruit_NeoPixel.h>

#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

// ==========================================
// 👇 사용자 설정 (와이파이 & 핀 번호)
// ==========================================
const char* ssid     = "uonrobotics_BD_2.4G"; // 여기에 SSID 입력
const char* password = "uon2025!";

#define LED_PIN     15     // LED 데이터 핀
#define speakerpin  12      // 스피커 핀
#define NUM_LEDS    58     // 전체 LED 개수
#define BRIGHTNESS  255     // 밝기 (0~255)

// 시간 설정
#define START_HOUR  9      // 시작 시간 (09시)
#define END_HOUR    18     // 종료 시간 (18시)
#define OFF_HOUR    19     // 소등 시간 (19시)

// 객체 생성
Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// 전역 변수
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 3600 * 9; // 한국 시간 (UTC+9)
const int   daylightOffset_sec = 0;

int current_stacked_count = 0; // 현재 화면에 쌓여있는 LED 개수

// void setup() {
//   // 브라운아웃 끄기 (유지)
//   WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); 
  
//   Serial.begin(115200);
//   delay(1000); 

//   strip.begin();
//   strip.setBrightness(BRIGHTNESS);
//   strip.clear();
//   strip.show();

//   // 와이파이 설정 초기화 (찌꺼기 제거)
//   WiFi.disconnect();
//   delay(100);

//   WiFi.setTxPower(WIFI_POWER_8_5dBm); 
//   WiFi.mode(WIFI_STA); // 스테이션 모드 확실히 설정

//   Serial.println("\n--------------------------------");
//   Serial.printf("연결 시도 중: [%s]\n", ssid);
//   Serial.println("2.4GHz 와이파이가 맞는지 꼭 확인하세요!");
//   Serial.println("--------------------------------");

//   WiFi.begin(ssid, password);
  
//   // 15초 동안만 연결 시도 (무한 대기 방지)
//   int try_count = 0;
//   while (WiFi.status() != WL_CONNECTED) {
//       delay(500);
//       Serial.print("."); // 점이 찍혀야 보드가 살아있는 겁니다.
//       try_count++;
      
//       // 30번(15초) 시도해도 안 되면 포기
//       if (try_count > 30) {
//         Serial.println("\n\n[실패] 와이파이 연결 시간 초과!");
//         Serial.println("1. 와이파이 이름/비번 오타 확인");
//         Serial.println("2. 5GHz 와이파이인지 확인 (2.4GHz만 가능)");
//         Serial.println("3. 공유기가 너무 멀지 않은지 확인");
//         return; // setup 종료 (loop로 넘어감)
//       }
//   }
  
//   Serial.println("\n\n[성공] 와이파이 연결 완료!");
//   Serial.print("할당받은 IP 주소: ");
//   Serial.println(WiFi.localIP());
//   pinMode(speakerpin, OUTPUT);
//   Serial.println("스피커 핀 설정 완료");
//   digitalWrite(speakerpin, LOW);

  
//   digitalWrite(speakerpin,  HIGH);
//   delay(1000);
//   Serial.println("스피커 핀 테스트 완료");
//   digitalWrite(speakerpin, LOW);
//   configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
// }

void setup() {
  // 1. 브라운아웃 감지 비활성화 (전압 불안정 시 재부팅 방지)
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); 
  
  Serial.begin(115200);
  delay(1000); 

  // 2. 네오픽셀 초기화
  strip.begin();
  strip.setBrightness(BRIGHTNESS);
  strip.clear();
  strip.show();

  // 3. 와이파이 설정 초기화
  WiFi.disconnect();
  delay(100);

  // ⚠️ [수정] 와이파이 출력 제한 코드 삭제 (통신 불안정 원인 제거)
  // WiFi.setTxPower(WIFI_POWER_8_5dBm); <--- 이 줄을 지웠습니다. (기본값: 최대 출력)
  
  WiFi.mode(WIFI_STA); 

  Serial.println("\n--------------------------------");
  Serial.printf("연결 시도 중: [%s]\n", ssid);
  Serial.println("--------------------------------");

  WiFi.begin(ssid, password);
  
  // 4. 와이파이 연결 시도 (15초 제한)
  int try_count = 0;
  while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print("."); 
      try_count++;
      
      // 15초(30회) 시도 후 실패 시
      if (try_count > 30) {
        Serial.println("\n\n[실패] 와이파이 연결 시간 초과!");
        Serial.println("공유기 거리, 비번, 2.4GHz 여부를 확인해주세요.");
        // 연결 실패 시 LED를 붉은색으로 켜서 시각적으로 알림
        for(int i=0; i<NUM_LEDS; i++) strip.setPixelColor(i, strip.Color(255, 0, 0));
        strip.show();
        return; // setup 종료
      }
  }
  
  Serial.println("\n\n[성공] 와이파이 연결 완료!");
  Serial.print("IP 주소: ");
  Serial.println(WiFi.localIP());

  // 5. 스피커 테스트
  pinMode(speakerpin, OUTPUT);
  Serial.println("스피커 핀 설정 완료");
  
  // // 소리 테스트 (삐- 소리 1초)
  // digitalWrite(speakerpin, HIGH);
  // delay(1000);
  digitalWrite(speakerpin, LOW);
  Serial.println("스피커 테스트 완료");

  // 6. 시간 설정 요청
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  // ⭐️ [중요 추가] 시간을 받아올 때까지 여기서 기다립니다!
  // 이 부분이 없으면 loop()로 바로 넘어가서 시간 정보를 못 가져오는 오류가 발생합니다.
  Serial.print("시간 동기화 중 (서버 응답 대기)");
  struct tm timeinfo;
  
  int time_retry = 0;
  while(!getLocalTime(&timeinfo)){
    Serial.print(".");
    delay(500);
    time_retry++;
    // 만약 20초(40회)가 지나도 시간을 못 받아오면 무한 대기 방지
    if(time_retry > 40) {
       Serial.println("\n[오류] NTP 서버 응답 없음. (인터넷 방화벽 문제 가능성)");
       break; 
    }
  }
  
  Serial.println("\n[완료] 시간 동기화 성공!");
  Serial.printf("현재 시간: %02d시 %02d분 %02d초\n", timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
  Serial.println("이제 loop() 함수가 실행됩니다.");
}

// ----------------------------------------------------
// 🌠 떨어지는 애니메이션 함수 (핵심 로직)
// target_idx: 이번에 LED가 멈춰야 할 위치 (0부터 시작)
// ----------------------------------------------------
void dropLedAnimation(int target_idx) {
  // 이미 켜진 LED 색상 (노란색/금색 느낌)
  uint32_t color_fixed = strip.Color(255, 255, 0); 
  // 떨어지는 LED 색상 (흰색으로 강조)
  uint32_t color_moving = strip.Color(255, 255, 0);

  // 맨 끝(57번)에서 목표 지점(target_idx)까지 내려옴
  for (int i = NUM_LEDS - 1; i >= target_idx; i--) {
    strip.clear(); // 전체 지우기

    // 1. 이미 쌓여있는 LED 다시 그리기 (지워지지 않게)
    // target_idx 바로 전까지는 이미 쌓인 것들임
    for (int k = 0; k < target_idx; k++) {
      strip.setPixelColor(k, color_fixed);
    }

    // 2. 현재 떨어지고 있는 점 그리기
    strip.setPixelColor(i, color_moving);

    strip.show();
    
    // 떨어지는 속도 (점점 빨라지거나 일정하게)
    // 아래로 갈수록 조금 천천히 떨어지게 하려면 delay를 늘리면 됨. 지금은 일정함.
    delay(20); 
  }
}

// ----------------------------------------------------
// 💡 완료 후 깜빡임 효과
// ----------------------------------------------------
void blinkAll() {
  static bool isOn = false;
  static unsigned long lastBlinkTime = 0;
  
  // 0.5초(500ms)마다 상태 변경
  if (millis() - lastBlinkTime > 500) {
    lastBlinkTime = millis();
    isOn = !isOn;
    
    if (isOn) {
      // 녹색으로 전체 점등
      for(int i=0; i<NUM_LEDS; i++) strip.setPixelColor(i, strip.Color(0, 255, 0));
    } else {
      strip.clear();
    }
    strip.show();
  }
}

// 깜빡임 상태 저장을 위한 전역 변수 (함수 밖이나 static으로 선언)
bool blinkState = false;

void loop() {
  struct tm timeinfo;
  Serial.println("Loop running...");
  // 1. 시간 동기화 체크
  if(!getLocalTime(&timeinfo)){
    Serial.println("시간 정보를 가져오는 중...");
    delay(1000);
    return;
  }

  int current_wday = timeinfo.tm_wday; // 요일 (0:일, 6:토)
  int current_hour = timeinfo.tm_hour;
  int current_min  = timeinfo.tm_min;
  int current_sec  = timeinfo.tm_sec;

  // ==========================================
  // ⛔ 상황 0: 주말 (토, 일) -> 완전 꺼짐
  // ==========================================
  if (current_wday == 0 || current_wday == 6) {
    strip.clear();
    strip.show();
    current_stacked_count = 0; // 월요일을 위해 초기화
    
    // 1분마다 로그 출력 (너무 자주 찍히지 않게)
    static unsigned long lastLog = 0;
    if(millis() - lastLog > 60000) {
      lastLog = millis();
      Serial.println("[주말] 휴무일입니다. LED OFF");
    }
    delay(1000);
    return;
  }

  // ==========================================
  // 🌅 상황 1: 출근 전 (09시 이전, 19시 이후) -> 대기
  // ==========================================
  if (current_hour < START_HOUR || current_hour >= OFF_HOUR) {
    if(current_stacked_count != 0) {
        strip.clear();
        strip.show();
        current_stacked_count = 0;
        Serial.println("[근무 시간 외] LED OFF");
    }
    return;
  }

  // ==========================================
  // 🚨 상황 2: 퇴근 시간 이후 (18:00 ~ 18:59)
  // ==========================================
  else if (current_hour == END_HOUR) {
    if (current_min == 0 && current_sec == 0) {
      digitalWrite(speakerpin, HIGH);// 18시 정각에 스피커 ON
      delay(1000);                   // 1초 대기
      digitalWrite(speakerpin, LOW); // 스피커 OFF
    }

    // 2-1. 18:15분이 넘었으면 -> 완전 소등 및 종료
    if (current_min >= 15) {
      strip.clear();
      strip.show();
      current_stacked_count = 0; // 다음날을 위해 초기화
      delay(1000);
      return;
    }

    // 2-2. 18:00 ~ 18:15 사이 -> 1분마다 빨라지는 깜빡임
    // map 함수가 0~15분의 범위를 2000ms~100ms로 자동 변환해줍니다.
    // 매 분(minute)이 바뀔 때마다 interval 값도 줄어듭니다.
    int interval = map(current_min, 0, 15, 2000, 100);
    
    if (blinkState) {
      // 켜짐 (퇴근 독촉은 빨간색이 더 효과적일 수 있어 Red로 예시 변경, 원하시면 Green으로!)
      for(int i=0; i<NUM_LEDS; i++) strip.setPixelColor(i, strip.Color(255, 0, 0)); 
    } else {
      strip.clear();
    }
    strip.show();
    
    blinkState = !blinkState; // 상태 반전 (ON <-> OFF)
    
    // 계산된 간격의 절반만큼 대기 (ON 시간 + OFF 시간 = 전체 주기)
    delay(interval / 2);
    
    // 디버깅: 현재 몇 분인지와 깜빡임 속도 출력
    if (current_sec % 10 == 0) { // 10초에 한 번만 출력
       Serial.printf("[퇴근 알림] %d분 경과 (속도: %dms 간격)\n", current_min, interval);
    }
    return;
  }
  // ==========================================
  // ⏰ 상황 3: 정오 알림 (12:00:00)
  // ==========================================
  else if((current_hour == 9 || current_hour == 12 || current_hour == 13 ) && current_min == 0 && current_sec == 0) {
    //(12:00:00)에 스피커 울리기
    digitalWrite(speakerpin, HIGH);
    delay(1000); // 1초 대기
    digitalWrite(speakerpin, LOW);
  }
  // else if(current_hour == 15 && current_min == 48 && current_sec == 0) {
  //   //(15:00:00)에 스피커 울리기
  //   digitalWrite(speakerpin, HIGH);
  //   delay(1000); // 1초 대기
  //   digitalWrite(speakerpin, LOW);
  //   Serial.println("15시 25분 알림 스피커 울림");
  // }

  // ==========================================
  // 💼 상황 4: 근무 중 (09:00 ~ 17:59) - 테트리스 효과
  // ==========================================
  
  // 1. 전체 근무 시간 (초)
  long total_work_seconds = (END_HOUR - START_HOUR) * 3600;

  // 2. 흘러간 시간 (초)
  long elapsed_seconds = (current_hour - START_HOUR) * 3600 
                         + current_min * 60 
                         + current_sec;

  Serial.printf("[근무 시간 계산] 총 %ld초, 흘러간 %ld초\n", total_work_seconds, elapsed_seconds);

  // 3. 목표 LED 개수 계산
  int target_count = (int)((float)elapsed_seconds / total_work_seconds * NUM_LEDS);
  if (target_count > NUM_LEDS) target_count = NUM_LEDS;

  // 4. LED 채우기 (떨어지는 효과)
  if (current_stacked_count < target_count) {
    dropLedAnimation(current_stacked_count); // 위에서 떨어지는 애니메이션
    current_stacked_count++;
    
    // 쌓인 것들 색상 유지 (노란색)
    uint32_t color_fixed = strip.Color(255, 255, 0); 
    for (int k = 0; k < current_stacked_count; k++) {
      strip.setPixelColor(k, color_fixed);
    }
    strip.show();
    
  } else {
    // 현상 유지 (깜빡임 방지)
    uint32_t color_fixed = strip.Color(255, 255, 0);
    for (int k = 0; k < current_stacked_count; k++) {
      strip.setPixelColor(k, color_fixed);
    }
    strip.show();
    
    // 1초 대기 (근무 중에는 1초마다 루프)
    delay(1000); 
  }
}