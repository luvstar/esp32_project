#include <Arduino.h>
#include "BluetoothA2DPSource.h"
#include "sound_data.h" 
#define STEREO_SOUND
BluetoothA2DPSource a2dp_source;

const int TRIGGER_PIN = 15; // 버튼 핀
const int LED_PIN = 2;      // ESP32 내장 LED (보드에 따라 다를 수 있음)

bool is_playing = false;
int sound_byte_position = 0;
uint8_t volume = 127; // 최대 볼륨

#ifdef STEREO_SOUND
int32_t get_sound_data(Frame *data, int32_t frame_count) {
  int bytes_needed = frame_count * 4; 

  if (is_playing && sound_byte_position < bell_sound_len) {
    int bytes_to_copy = bell_sound_len - sound_byte_position;
    if (bytes_to_copy > bytes_needed) bytes_to_copy = bytes_needed;

    memcpy((uint8_t*)data, bell_sound + sound_byte_position, bytes_to_copy);
    sound_byte_position += bytes_to_copy;

    if (bytes_to_copy < bytes_needed) {
      memset((uint8_t*)data + bytes_to_copy, 0, bytes_needed - bytes_to_copy);
    }
    return bytes_to_copy / 4;
  } else {
    is_playing = false;
    sound_byte_position = 0;
    memset(data, 0, bytes_needed);
    return frame_count;
  }
}
#endif

#ifdef MONO_SOUND
// 모노(Mono) 데이터를 읽어서 스테레오(Stereo)로 변환하여 전송
int32_t get_sound_data(Frame *data, int32_t frame_count) {
  // 우리가 가진 데이터가 더 이상 없으면 끝냄
  if (!is_playing || sound_byte_position >= bell_sound_len) {
    is_playing = false;
    sound_byte_position = 0;
    memset(data, 0, frame_count * 4); // 무음 채우기
    return frame_count;
  }

  int frames_to_copy = frame_count;
  
  // 남은 데이터가 요청량보다 적으면 줄임 (Mono는 1샘플당 2바이트)
  int remaining_bytes = bell_sound_len - sound_byte_position;
  int remaining_frames = remaining_bytes / 2; 

  if (frames_to_copy > remaining_frames) {
    frames_to_copy = remaining_frames;
  }

  // [핵심] 모노 -> 스테레오 변환 루프
  // bell_sound 배열을 16비트(2바이트) 포인터로 취급해서 읽음
  int16_t *pcm_data = (int16_t *)(bell_sound + sound_byte_position);

  for (int i = 0; i < frames_to_copy; i++) {
    int16_t sample = pcm_data[i]; 
    data[i].channel1 = sample; // 왼쪽 스피커에 넣기
    data[i].channel2 = sample; // 오른쪽 스피커에 넣기 (복사)
  }

  // 읽은 만큼 위치 이동 (Mono니까 프레임당 2바이트씩 이동)
  sound_byte_position += frames_to_copy * 2;

  // 데이터가 모자랐던 부분은 0으로 채움 (노이즈 방지)
  if (frames_to_copy < frame_count) {
     // 남은 부분은 0으로 초기화
     memset((uint8_t*)(data + frames_to_copy), 0, (frame_count - frames_to_copy) * 4);
  }

  return frame_count;
}
#endif

// 연결 상태가 변할 때 호출되는 함수 (디버깅용)
void connection_state_changed(esp_a2d_connection_state_t state, void *ptr){
  Serial.println(a2dp_source.to_str(state));
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIGGER_PIN, INPUT_PULLDOWN); // 버튼 핀 설정
  pinMode(LED_PIN, OUTPUT); // LED 핀 설정

  // 상태 변화 콜백 설정
  a2dp_source.set_on_connection_state_changed(connection_state_changed);

  // 1. 연결 시도 시작
  Serial.println("블루투스 스피커 찾는 중...");
  // 스피커 이름을 정확히 입력하세요
  a2dp_source.start("JBL GO", get_sound_data);  
  a2dp_source.set_volume(volume); // 최대 볼륨 설정

  // 2. [핵심] 연결될 때까지 무한 대기 (LED 깜빡임)
  while(!a2dp_source.is_connected()){
    Serial.print(".");     // 시리얼 모니터에 점 찍기
    digitalWrite(LED_PIN, HIGH); // LED 켜짐
    delay(200);
    digitalWrite(LED_PIN, LOW);  // LED 꺼짐
    delay(800);
    // 아직 연결 안 됐으면 루프 반복
  }

  // 3. 연결 성공 시
  //a2dp_source.set_sample_rate(22050);
  Serial.println("\n연결 성공! (Ready)");
  digitalWrite(LED_PIN, HIGH); // 연결되면 LED를 계속 켜둠
}

void loop() {
  // 연결이 끊어졌다면 다시 깜빡이도록 처리 (선택 사항)
  if(!a2dp_source.is_connected()){
      digitalWrite(LED_PIN, LOW);
      delay(500);
      digitalWrite(LED_PIN, HIGH);
      delay(500);
      return; // 연결 없으면 버튼 눌러도 소리 안 나게 리턴
  } else {
      digitalWrite(LED_PIN, HIGH); // 연결 중엔 켜둠
  }

  // 버튼 작동 로직
  if (digitalRead(TRIGGER_PIN) == HIGH && !is_playing) {
    Serial.println("Play Bell...");
    sound_byte_position = 0;
    is_playing = true;
    delay(1000); 
  }
  delay(10); 
}