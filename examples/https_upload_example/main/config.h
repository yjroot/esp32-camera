/**
 * Configuration file for ESP32 Camera HTTPS Upload Example
 *
 * Please modify this file according to your setup.
 */

#ifndef CONFIG_H
#define CONFIG_H

// ============================================================================
// WiFi Configuration
// ============================================================================

// WiFi credentials - Primary and Fallback
#define WIFI_SSID_PRIMARY      "YJROOT-CAR-2.4G"
#define WIFI_SSID_FALLBACK     "red-house-2.4G"
#define WIFI_PASSWORD          "1qaz2wsx"

// WiFi retry settings
#define WIFI_MAX_RETRY        10   // Maximum number of WiFi connection attempts
#define WIFI_RETRY_DELAY_SEC  10   // Delay between retry attempts (seconds)

// ============================================================================
// HTTPS Server Configuration
// ============================================================================

// Server URL for image upload
#define HTTPS_SERVER_URL "https://redhouse.yjroot.kr/api/gas_meter/upload"

// Optional: Server certificate for verification
// If not defined, certificate bundle will be used
#define HTTPS_SERVER_CERT "-----BEGIN CERTIFICATE-----\n" \
"MIIE/zCCA+egAwIBAgISBZ49yBCQ8eKInIoPwcgiORCBMA0GCSqGSIb3DQEBCwUA\n" \
"MDMxCzAJBgNVBAYTAlVTMRYwFAYDVQQKEw1MZXQncyBFbmNyeXB0MQwwCgYDVQQD\n" \
"EwNSMTIwHhcNMjUxMTA0MTMyNTQ2WhcNMjYwMjAyMTMyNTQ1WjAdMRswGQYDVQQD\n" \
"ExJyZWRob3VzZS55anJvb3Qua3IwggEiMA0GCSqGSIb3DQEBAQUAA4IBDwAwggEK\n" \
"AoIBAQDd2z2iDRdCfIuD1WCIC4AjiVpN4HZll6llrKPWdlfUacj3BtUaqdmRFfUW\n" \
"5/6dp5yoLmLp0ttSPrIxlJHGfFs5dXPCyjHr29afVBwTH/wPxAlDXgSkV5PU9Fkq\n" \
"CB3wXo4KMYekFXg4Y/Jj9J7TsPTjjQWOFqNDYR9k2/3mUdY1sAF+G2SET/MFDo8z\n" \
"7cc6ZZI9c5qypz/CSywci3bNhtcRpzYxUq63kqCDeF+IC/pjjbG6d7cGQcS1SknV\n" \
"nByN9KTUNc94IcxWUcZJvSjbNwI5dtux7C4Ezv4+eSh6gdEtI4g4SoK9JSiusXRx\n" \
"JDGenkATmsUcXeLz/j1y4wK2zEyrAgMBAAGjggIhMIICHTAOBgNVHQ8BAf8EBAMC\n" \
"BaAwHQYDVR0lBBYwFAYIKwYBBQUHAwEGCCsGAQUFBwMCMAwGA1UdEwEB/wQCMAAw\n" \
"HQYDVR0OBBYEFDLKxIABNj/SH+wtLiLIHkoYiJroMB8GA1UdIwQYMBaAFAC1KfIt\n" \
"jm8x6JtMrXg++tzpDNHSMDMGCCsGAQUFBwEBBCcwJTAjBggrBgEFBQcwAoYXaHR0\n" \
"cDovL3IxMi5pLmxlbmNyLm9yZy8wHQYDVR0RBBYwFIIScmVkaG91c2UueWpyb290\n" \
"LmtyMBMGA1UdIAQMMAowCAYGZ4EMAQIBMC0GA1UdHwQmMCQwIqAgoB6GHGh0dHA6\n" \
"Ly9yMTIuYy5sZW5jci5vcmcvMi5jcmwwggEEBgorBgEEAdZ5AgQCBIH1BIHyAPAA\n" \
"dgBJnJtp3h187Pw23s2HZKa4W68Kh4AZ0VVS++nrKd34wwAAAZpPQRT8AAAEAwBH\n" \
"MEUCIQCM3lnnIsqlwbL4RJLJ4h87FULhvYoLg4LL7i0suClZzAIgKeownUjm3raK\n" \
"0wHjNQP/jmmeqic/kJrNcIS37K7uq28AdgCWl2S/VViXrfdDh2g3CEJ36fA61fak\n" \
"8zZuRqQ/D8qpxgAAAZpPQRU8AAAEAwBHMEUCIQCzxVKel71zYdCtHOYSqQJVBvsO\n" \
"33+NGxeLvQmfDOCrJgIgOlX86Ug5LWfzfwefOqBzYZKd6UYRVl2zJXutGzXw6wYw\n" \
"DQYJKoZIhvcNAQELBQADggEBAAyPQA5ZchScJHoNRrMPczk/2rQuv6lcceYdQkyA\n" \
"kIEwOUTHyXcXCgNJhs742JgytzS6NDaSEEghTrImGkDRafJhLbGB8Wz5FNgtuo0j\n" \
"DmCDPoYJqSZkwhuejeaqZBmx7EBcPNZ/obmlMdPSVNSyNjmnvrWZ81XxcHpEk04l\n" \
"blu6sztXLnbzrYNymx/53/9MoJALzxS7gk5GU1It8yfEZQeemRJB4XMn9jH3wWm5\n" \
"FBI97F/7802w4LZjI3YcR1WCMe+XgbvfvSKBqLLT+MqV4KA7xWo2DMQOeE4HgJi7\n" \
"tNBoUuCBBaKSFDQbQTnlyJGvyjyQGUfyQmSyJzGr3sfTqxM=\n" \
"-----END CERTIFICATE-----\n" \
"-----BEGIN CERTIFICATE-----\n" \
"MIIFBjCCAu6gAwIBAgIRAMISMktwqbSRcdxA9+KFJjwwDQYJKoZIhvcNAQELBQAw\n" \
"TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh\n" \
"cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMjQwMzEzMDAwMDAw\n" \
"WhcNMjcwMzEyMjM1OTU5WjAzMQswCQYDVQQGEwJVUzEWMBQGA1UEChMNTGV0J3Mg\n" \
"RW5jcnlwdDEMMAoGA1UEAxMDUjEyMIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIB\n" \
"CgKCAQEA2pgodK2+lP474B7i5Ut1qywSf+2nAzJ+Npfs6DGPpRONC5kuHs0BUT1M\n" \
"5ShuCVUxqqUiXXL0LQfCTUA83wEjuXg39RplMjTmhnGdBO+ECFu9AhqZ66YBAJpz\n" \
"kG2Pogeg0JfT2kVhgTU9FPnEwF9q3AuWGrCf4yrqvSrWmMebcas7dA8827JgvlpL\n" \
"Thjp2ypzXIlhZZ7+7Tymy05v5J75AEaz/xlNKmOzjmbGGIVwx1Blbzt05UiDDwhY\n" \
"XS0jnV6j/ujbAKHS9OMZTfLuevYnnuXNnC2i8n+cF63vEzc50bTILEHWhsDp7CH4\n" \
"WRt/uTp8n1wBnWIEwii9Cq08yhDsGwIDAQABo4H4MIH1MA4GA1UdDwEB/wQEAwIB\n" \
"hjAdBgNVHSUEFjAUBggrBgEFBQcDAgYIKwYBBQUHAwEwEgYDVR0TAQH/BAgwBgEB\n" \
"/wIBADAdBgNVHQ4EFgQUALUp8i2ObzHom0yteD763OkM0dIwHwYDVR0jBBgwFoAU\n" \
"ebRZ5nu25eQBc4AIiMgaWPbpm24wMgYIKwYBBQUHAQEEJjAkMCIGCCsGAQUFBzAC\n" \
"hhZodHRwOi8veDEuaS5sZW5jci5vcmcvMBMGA1UdIAQMMAowCAYGZ4EMAQIBMCcG\n" \
"A1UdHwQgMB4wHKAaoBiGFmh0dHA6Ly94MS5jLmxlbmNyLm9yZy8wDQYJKoZIhvcN\n" \
"AQELBQADggIBAI910AnPanZIZTKS3rVEyIV29BWEjAK/duuz8eL5boSoVpHhkkv3\n" \
"4eoAeEiPdZLj5EZ7G2ArIK+gzhTlRQ1q4FKGpPPaFBSpqV/xbUb5UlAXQOnkHn3m\n" \
"FVj+qYv87/WeY+Bm4sN3Ox8BhyaU7UAQ3LeZ7N1X01xxQe4wIAAE3JVLUCiHmZL+\n" \
"qoCUtgYIFPgcg350QMUIWgxPXNGEncT921ne7nluI02V8pLUmClqXOsCwULw+PVO\n" \
"ZCB7qOMxxMBoCUeL2Ll4oMpOSr5pJCpLN3tRA2s6P1KLs9TSrVhOk+7LX28NMUlI\n" \
"usQ/nxLJID0RhAeFtPjyOCOscQBA53+NRjSCak7P4A5jX7ppmkcJECL+S0i3kXVU\n" \
"y5Me5BbrU8973jZNv/ax6+ZK6TM8jWmimL6of6OrX7ZU6E2WqazzsFrLG3o2kySb\n" \
"zlhSgJ81Cl4tv3SbYiYXnJExKQvzf83DYotox3f0fwv7xln1A2ZLplCb0O+l/AK0\n" \
"YE0DS2FPxSAHi0iwMfW2nNHJrXcY3LLHD77gRgje4Eveubi2xxa+Nmk/hmhLdIET\n" \
"iVDFanoCrMVIpQ59XWHkzdFmoHXHBV7oibVjGSO7ULSQ7MJ1Nz51phuDJSgAIU7A\n" \
"0zrLnOrAj/dfrlEWRhCvAgbuwLZX1A2sjNjXoPOHbsPiy+lO1KF8/XY7\n" \
"-----END CERTIFICATE-----\n"

// Upload retry settings
#define UPLOAD_MAX_RETRY        10   // Maximum number of upload attempts
#define UPLOAD_RETRY_DELAY_SEC  10   // Delay between retry attempts (seconds)

// ============================================================================
// Deep Sleep Configuration
// ============================================================================

// Deep sleep duration (10 seconds for testing)
#define DEEP_SLEEP_DURATION_SEC 10

// ============================================================================
// Camera Pin Configuration
// ============================================================================

// Uncomment the board you are using:
// #define BOARD_WROVER_KIT
#define BOARD_ESP32CAM_AITHINKER
// #define BOARD_ESP32S3_WROOM
// #define BOARD_ESP32S3_XIAO

// WROVER-KIT PIN Map
#ifdef BOARD_WROVER_KIT

#define CAM_PIN_PWDN   -1   // Power down is not used
#define CAM_PIN_RESET  -1   // Software reset will be performed
#define CAM_PIN_XCLK   21
#define CAM_PIN_SIOD   26
#define CAM_PIN_SIOC   27

#define CAM_PIN_D7     35
#define CAM_PIN_D6     34
#define CAM_PIN_D5     39
#define CAM_PIN_D4     36
#define CAM_PIN_D3     19
#define CAM_PIN_D2     18
#define CAM_PIN_D1     5
#define CAM_PIN_D0     4
#define CAM_PIN_VSYNC  25
#define CAM_PIN_HREF   23
#define CAM_PIN_PCLK   22

// Flash LED (if available)
// #define FLASH_LED_PIN  X

#endif

// ESP32Cam (AiThinker) PIN Map
#ifdef BOARD_ESP32CAM_AITHINKER

#define CAM_PIN_PWDN   32
#define CAM_PIN_RESET  -1   // Software reset will be performed
#define CAM_PIN_XCLK   0
#define CAM_PIN_SIOD   26
#define CAM_PIN_SIOC   27

#define CAM_PIN_D7     35
#define CAM_PIN_D6     34
#define CAM_PIN_D5     39
#define CAM_PIN_D4     36
#define CAM_PIN_D3     21
#define CAM_PIN_D2     19
#define CAM_PIN_D1     18
#define CAM_PIN_D0     5
#define CAM_PIN_VSYNC  25
#define CAM_PIN_HREF   23
#define CAM_PIN_PCLK   22

// Flash LED pin for ESP32-CAM
#define FLASH_LED_PIN  4

#endif

// ESP32S3 (WROOM) PIN Map
#ifdef BOARD_ESP32S3_WROOM

#define CAM_PIN_PWDN   38
#define CAM_PIN_RESET  -1   // Software reset will be performed
#define CAM_PIN_VSYNC  6
#define CAM_PIN_HREF   7
#define CAM_PIN_PCLK   13
#define CAM_PIN_XCLK   15
#define CAM_PIN_SIOD   4
#define CAM_PIN_SIOC   5
#define CAM_PIN_D0     11
#define CAM_PIN_D1     9
#define CAM_PIN_D2     8
#define CAM_PIN_D3     10
#define CAM_PIN_D4     12
#define CAM_PIN_D5     18
#define CAM_PIN_D6     17
#define CAM_PIN_D7     16

// Flash LED (if available)
// #define FLASH_LED_PIN  X

#endif

// ESP32S3 (XIAO) PIN Map
#ifdef BOARD_ESP32S3_XIAO

#define CAM_PIN_PWDN   -1
#define CAM_PIN_RESET  -1   // Software reset will be performed
#define CAM_PIN_VSYNC  38
#define CAM_PIN_HREF   47
#define CAM_PIN_PCLK   13
#define CAM_PIN_XCLK   10
#define CAM_PIN_SIOD   40
#define CAM_PIN_SIOC   39
#define CAM_PIN_D0     15
#define CAM_PIN_D1     17
#define CAM_PIN_D2     18
#define CAM_PIN_D3     16
#define CAM_PIN_D4     14
#define CAM_PIN_D5     12
#define CAM_PIN_D6     11
#define CAM_PIN_D7     48

// Flash LED (if available)
// #define FLASH_LED_PIN  X

#endif

#endif // CONFIG_H
