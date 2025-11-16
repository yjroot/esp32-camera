# ESP32 Camera HTTPS Upload Test Server

이 문서는 ESP32 카메라에서 전송된 이미지를 수신하기 위한 Flask 기반 HTTPS 테스트 서버 사용 방법을 설명합니다.

## 서버 기능

- HTTPS POST 요청으로 JPEG 이미지 수신
- 타임스탬프가 포함된 파일명으로 자동 저장
- 업로드 상태 JSON 응답
- 웹 인터페이스에서 업로드된 이미지 목록 확인

## 설치

### 1. Python 가상환경 생성 (권장)

```bash
python3 -m venv venv
source venv/bin/activate  # macOS/Linux
# 또는
venv\Scripts\activate  # Windows
```

### 2. 필요한 패키지 설치

```bash
pip install -r requirements.txt
```

## 서버 실행

### 기본 실행 (자체 서명 인증서 사용)

```bash
python3 test_server.py
```

서버가 `https://0.0.0.0:8443`에서 실행됩니다.

### 실행 확인

브라우저에서 다음 주소로 접속:
- https://localhost:8443

참고: 자체 서명 인증서를 사용하므로 브라우저에서 보안 경고가 표시됩니다. "고급" → "계속 진행"을 선택하세요.

## ESP32 설정

ESP32에서 이 서버로 이미지를 전송하려면 `main/config.h` 파일을 다음과 같이 설정하세요:

```c
// 서버가 로컬 네트워크에서 실행 중인 경우
#define HTTPS_SERVER_URL "https://192.168.1.100:8443/upload"

// 서버의 IP 주소를 실제 컴퓨터의 IP로 변경하세요
```

### 컴퓨터의 IP 주소 확인

**macOS/Linux:**
```bash
ifconfig | grep "inet "
# 또는
ip addr show
```

**Windows:**
```cmd
ipconfig
```

## 서버 엔드포인트

### POST /upload

이미지를 업로드합니다.

**요청:**
- Method: POST
- Content-Type: image/jpeg
- Body: Raw JPEG image data

**성공 응답 (200):**
```json
{
  "status": "success",
  "filename": "esp32_image_20250116_143025.jpg",
  "size": 45678
}
```

**오류 응답 (400/500):**
```json
{
  "status": "error",
  "message": "Error description"
}
```

### GET /

웹 인터페이스를 표시합니다. 서버 정보와 최근 업로드된 이미지 목록을 확인할 수 있습니다.

## 업로드된 이미지

모든 이미지는 `uploads/` 디렉토리에 저장됩니다:
- 파일명 형식: `esp32_image_YYYYMMDD_HHMMSS.jpg`
- 예: `esp32_image_20250116_143025.jpg`

## 테스트

서버가 올바르게 작동하는지 테스트하려면:

```bash
# curl을 사용한 테스트 (샘플 이미지 필요)
curl -k -X POST -H "Content-Type: image/jpeg" \
  --data-binary @test_image.jpg \
  https://localhost:8443/upload
```

## 프로덕션 환경

프로덕션 환경에서 사용하려면:

1. **적절한 SSL 인증서 사용**
   - Let's Encrypt 등에서 발급받은 인증서 사용
   - `app.run()`에서 `ssl_context=('cert.pem', 'key.pem')` 지정

2. **WSGI 서버 사용**
   - Gunicorn, uWSGI 등 사용
   - 예: `gunicorn --certfile=cert.pem --keyfile=key.pem -b 0.0.0.0:8443 test_server:app`

3. **Nginx 리버스 프록시**
   - Nginx를 앞단에 두고 SSL 처리

## 문제 해결

### "Address already in use" 오류

포트 8443이 이미 사용 중입니다. 다른 포트를 사용하거나 실행 중인 프로세스를 종료하세요:

```bash
# macOS/Linux
lsof -ti:8443 | xargs kill -9

# Windows
netstat -ano | findstr :8443
# 그 후 작업 관리자에서 PID 종료
```

### ESP32에서 연결 실패

1. **방화벽 확인**
   - 8443 포트가 열려 있는지 확인
   - macOS: 시스템 환경설정 → 보안 및 개인정보보호 → 방화벽
   - Windows: Windows Defender 방화벽 설정

2. **네트워크 확인**
   - ESP32와 서버가 같은 네트워크에 있는지 확인
   - ping으로 연결 테스트: `ping <server-ip>`

3. **IP 주소 확인**
   - config.h의 IP 주소가 정확한지 확인
   - localhost가 아닌 실제 네트워크 IP 사용

### SSL 인증서 오류 (ESP32)

자체 서명 인증서를 사용하는 경우, ESP32 코드에서:
- `skip_cert_common_name_check = true` 설정 (이미 app_main.c에 포함됨)
- 또는 서버 인증서를 `config.h`의 `HTTPS_SERVER_CERT`에 추가

## 로그

서버는 모든 업로드를 콘솔에 기록합니다:

```
[2025-01-16 14:30:25] Image saved: esp32_image_20250116_143025.jpg (45,678 bytes)
[2025-01-16 14:35:30] Image saved: esp32_image_20250116_143530.jpg (47,123 bytes)
```

## 라이선스

이 서버는 테스트 목적으로 제공됩니다. 프로덕션 환경에서는 적절한 보안 조치를 취하세요.
