# ESP32 Camera HTTPS Upload Example

이 예제는 ESP32에서 OV2640 카메라로 JPEG 이미지를 캡처하고 HTTPS 서버로 업로드한 후 딥슬립 모드로 들어가는 전체 워크플로우를 보여줍니다.

## 기능

1. **WiFi 연결**: 실패 시 10초 간격으로 최대 10회 재시도
2. **카메라 JPEG 캡처**: 플래시를 켜고 JPEG 이미지 캡처
3. **HTTPS 업로드**: 실패 시 10초 간격으로 최대 10회 재시도
4. **딥슬립**: 1시간(3600초) 동안 딥슬립
5. **반복**: 웨이크업 후 위 과정 반복

## 하드웨어 요구사항

- ESP32 보드 (ESP32-CAM 권장)
- OV2640 카메라 모듈
- PSRAM이 포함된 보드 (4MB 이상 권장)

## 지원 보드

다음 보드 중 하나를 선택할 수 있습니다:

- `BOARD_WROVER_KIT` - ESP32 WROVER-KIT
- `BOARD_ESP32CAM_AITHINKER` - ESP32-CAM (AiThinker) - **기본값**
- `BOARD_ESP32S3_WROOM` - ESP32-S3 WROOM
- `BOARD_ESP32S3_XIAO` - ESP32-S3 XIAO

## 설정

### 1. 설정 파일 수정

`main/config.h` 파일을 열고 다음 항목을 수정하세요:

```c
// WiFi 자격 증명
#define WIFI_SSID      "YOUR_WIFI_SSID"
#define WIFI_PASSWORD  "YOUR_WIFI_PASSWORD"

// HTTPS 서버 URL
#define HTTPS_SERVER_URL "https://your-server.com/upload"

// 보드 선택 (사용 중인 보드의 주석을 해제)
#define BOARD_ESP32CAM_AITHINKER
```

### 2. 선택 사항: 세부 설정

필요에 따라 다음 값들을 조정할 수 있습니다:

```c
// WiFi 재시도 설정
#define WIFI_MAX_RETRY        10   // 최대 재시도 횟수
#define WIFI_RETRY_DELAY_SEC  10   // 재시도 간격 (초)

// 업로드 재시도 설정
#define UPLOAD_MAX_RETRY        10   // 최대 재시도 횟수
#define UPLOAD_RETRY_DELAY_SEC  10   // 재시도 간격 (초)

// 딥슬립 설정
#define DEEP_SLEEP_DURATION_SEC 3600  // 1시간 = 3600초
```

### 3. HTTPS 서버 인증서 (선택 사항)

특정 서버 인증서를 사용하려면 `config.h`에서 `HTTPS_SERVER_CERT`를 정의하세요:

```c
#define HTTPS_SERVER_CERT "-----BEGIN CERTIFICATE-----\n" \
                          "MIIDdzCCAl+gAwIBAgIEAgAAuTANBgkqhkiG9w0BAQUFADBaMQswCQYDVQQGEwJJ\n" \
                          "... (your certificate here) ...\n" \
                          "-----END CERTIFICATE-----\n"
```

정의하지 않으면 ESP-IDF의 기본 인증서 번들을 사용합니다.

## 빌드 및 플래시

### ESP-IDF 사용

```bash
# 예제 프로젝트 생성
idf.py create-project-from-example "espressif/esp32-camera:https_upload_example"

# 또는 기존 저장소에서
cd examples/https_upload_example

# 빌드
idf.py build

# 플래시 및 모니터
idf.py -p /dev/ttyUSB0 flash monitor
```

### PlatformIO 사용

1. 이 예제 폴더를 PlatformIO 프로젝트로 복사
2. `platformio.ini` 파일 생성:

```ini
[env:esp32cam]
platform = espressif32
board = esp32cam
framework = espidf

monitor_speed = 115200

build_flags =
    -DBOARD_ESP32CAM_AITHINKER

lib_deps =
    espressif/esp32-camera
```

3. 빌드 및 업로드:

```bash
pio run -t upload
pio device monitor
```

## 서버 구현 예제

이미지를 수신할 서버가 필요합니다. 다음은 간단한 Python Flask 서버 예제입니다:

```python
from flask import Flask, request
import datetime
import os

app = Flask(__name__)

@app.route('/upload', methods=['POST'])
def upload():
    if request.method == 'POST':
        # 이미지 데이터 받기
        image_data = request.data

        # 타임스탬프로 파일명 생성
        timestamp = datetime.datetime.now().strftime('%Y%m%d_%H%M%S')
        filename = f'image_{timestamp}.jpg'

        # 이미지 저장
        with open(os.path.join('uploads', filename), 'wb') as f:
            f.write(image_data)

        print(f'Image saved: {filename} ({len(image_data)} bytes)')
        return {'status': 'success', 'filename': filename}, 200

if __name__ == '__main__':
    os.makedirs('uploads', exist_ok=True)

    # HTTPS용 SSL 컨텍스트 설정
    app.run(host='0.0.0.0', port=443, ssl_context='adhoc')
```

필요한 패키지:
```bash
pip install flask pyopenssl
```

## 동작 흐름

```
시작
  ↓
NVS 초기화
  ↓
카메라 초기화
  ↓
WiFi 연결 (최대 10회 재시도)
  ↓
플래시 켜기
  ↓
JPEG 이미지 캡처
  ↓
플래시 끄기
  ↓
HTTPS 업로드 (최대 10회 재시도)
  ↓
리소스 정리
  ↓
딥슬립 (1시간)
  ↓
웨이크업 → 처음부터 반복
```

## 전력 소비 최적화

이 예제는 배터리 구동 애플리케이션을 위해 최적화되어 있습니다:

- **딥슬립 모드**: 1시간 동안 딥슬립 상태로 전력 소비 최소화
- **빠른 실행**: 웨이크업 후 빠르게 작업 완료하고 다시 딥슬립
- **리소스 정리**: 딥슬립 전 모든 주변장치 끄기

예상 전류 소비:
- 활성 모드 (WiFi + 카메라): ~200-300mA
- 딥슬립 모드: ~10-50μA

## 문제 해결

### PSRAM 오류

```
E (xxx) spiram: SPI RAM enabled but initialization failed
```

**해결 방법**: `menuconfig`에서 PSRAM이 활성화되어 있는지 확인:
```bash
idf.py menuconfig
# Component config → ESP32-specific → Support for external SPI-connected RAM
```

### WiFi 연결 실패

```
E (xxx) https_upload: Failed to connect to WiFi after 10 attempts
```

**해결 방법**:
- SSID와 비밀번호가 올바른지 확인
- WiFi 신호가 충분히 강한지 확인
- 라우터가 2.4GHz를 지원하는지 확인 (ESP32는 5GHz 미지원)

### HTTPS 업로드 실패

```
E (xxx) https_upload: HTTPS POST request failed
```

**해결 방법**:
- 서버 URL이 올바른지 확인
- 서버가 실행 중이고 접근 가능한지 확인
- 방화벽 설정 확인
- 서버 인증서가 유효한지 확인

### 카메라 초기화 실패

```
E (xxx) https_upload: Camera init failed
```

**해결 방법**:
- 카메라 모듈이 올바르게 연결되어 있는지 확인
- 올바른 보드 정의를 사용하고 있는지 확인
- 카메라 핀 설정이 하드웨어와 일치하는지 확인

## 라이선스

이 예제는 Apache License 2.0에 따라 라이선스가 부여됩니다.

## 기여

개선 사항이나 버그 수정은 환영합니다! 풀 리퀘스트를 제출해 주세요.
