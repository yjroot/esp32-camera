/**
 * ESP32 Camera HTTPS Upload Example
 *
 * This example demonstrates:
 * 1. WiFi connection with retry logic
 * 2. Camera initialization and JPEG capture with flash
 * 3. HTTPS image upload with retry logic
 * 4. Deep sleep for power saving
 */

#include <string.h>
#include <sys/param.h>
#include <esp_log.h>
#include <esp_system.h>
#include <esp_wifi.h>
#include <esp_event.h>
#include <esp_sleep.h>
#include <nvs_flash.h>
#include <esp_http_client.h>
#include <esp_tls.h>
#include <esp_crt_bundle.h>
#include <driver/gpio.h>
#include <driver/ledc.h>
#include <cJSON.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"

#include "esp_camera.h"
#include "config.h"

// support IDF 5.x
#ifndef portTICK_RATE_MS
#define portTICK_RATE_MS portTICK_PERIOD_MS
#endif

static const char *TAG = "https_upload";

// WiFi event group
static EventGroupHandle_t s_wifi_event_group;
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

static int s_retry_num = 0;
static int s_current_ssid_index = 0; // 0 = primary, 1 = fallback
static const char* s_ssid_list[2] = {WIFI_SSID_PRIMARY, WIFI_SSID_FALLBACK};

// Number of retries before switching to alternate SSID
#define SSID_SWITCH_THRESHOLD 1

// Flash LED PWM configuration
#define FLASH_LEDC_TIMER       LEDC_TIMER_1
#define FLASH_LEDC_CHANNEL     LEDC_CHANNEL_1
#define FLASH_LEDC_DUTY_RES    LEDC_TIMER_8_BIT  // 8-bit resolution (0-255)
#define FLASH_LEDC_FREQUENCY   5000               // 5kHz

// Flash brightness (0-255, 0=off, 255=max brightness)
#define FLASH_BRIGHTNESS_DEFAULT  200  // Default brightness (약 78%)
static uint8_t s_flash_brightness = FLASH_BRIGHTNESS_DEFAULT;

// Forward declarations
static void flash_led_init(void);
static void flash_led_on(void);
static void flash_led_off(void);
static void flash_led_set_brightness(uint8_t brightness);

// Camera configuration
static camera_config_t camera_config = {
    .pin_pwdn = CAM_PIN_PWDN,
    .pin_reset = CAM_PIN_RESET,
    .pin_xclk = CAM_PIN_XCLK,
    .pin_sccb_sda = CAM_PIN_SIOD,
    .pin_sccb_scl = CAM_PIN_SIOC,

    .pin_d7 = CAM_PIN_D7,
    .pin_d6 = CAM_PIN_D6,
    .pin_d5 = CAM_PIN_D5,
    .pin_d4 = CAM_PIN_D4,
    .pin_d3 = CAM_PIN_D3,
    .pin_d2 = CAM_PIN_D2,
    .pin_d1 = CAM_PIN_D1,
    .pin_d0 = CAM_PIN_D0,
    .pin_vsync = CAM_PIN_VSYNC,
    .pin_href = CAM_PIN_HREF,
    .pin_pclk = CAM_PIN_PCLK,

    .xclk_freq_hz = 20000000,
    .ledc_timer = LEDC_TIMER_0,
    .ledc_channel = LEDC_CHANNEL_0,

    .pixel_format = PIXFORMAT_JPEG,
    .frame_size = FRAMESIZE_UXGA,  // 1600x1200

    .jpeg_quality = 10,  // 0-63, lower means higher quality
    .fb_count = 1,
    .fb_location = CAMERA_FB_IN_PSRAM,
    .grab_mode = CAMERA_GRAB_WHEN_EMPTY,
};

/**
 * WiFi event handler
 */
static void event_handler(void* arg, esp_event_base_t event_base,
                          int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (s_retry_num < WIFI_MAX_RETRY) {
            s_retry_num++;

            // Switch SSID after threshold retries
            if (s_retry_num % SSID_SWITCH_THRESHOLD == 0) {
                s_current_ssid_index = 1 - s_current_ssid_index; // Toggle between 0 and 1

                ESP_LOGI(TAG, "Switching to alternate SSID: %s", s_ssid_list[s_current_ssid_index]);

                // Update WiFi config with new SSID
                wifi_config_t wifi_config = {
                    .sta = {
                        .password = WIFI_PASSWORD,
                        .threshold.authmode = WIFI_AUTH_WPA2_PSK,
                    },
                };
                strncpy((char *)wifi_config.sta.ssid, s_ssid_list[s_current_ssid_index],
                        sizeof(wifi_config.sta.ssid) - 1);

                esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
            }

            ESP_LOGI(TAG, "Retry to connect to %s (attempt %d/%d)",
                     s_ssid_list[s_current_ssid_index], s_retry_num, WIFI_MAX_RETRY);
            esp_wifi_connect();
        } else {
            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
            ESP_LOGE(TAG, "Failed to connect after %d attempts", WIFI_MAX_RETRY);
        }
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "Got IP:" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

/**
 * Initialize WiFi in station mode
 */
static esp_err_t wifi_init_sta(int ssid_index)
{
    s_wifi_event_group = xEventGroupCreate();
    s_current_ssid_index = ssid_index;
    const char *ssid = s_ssid_list[ssid_index];

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_got_ip));

    wifi_config_t wifi_config = {
        .sta = {
            .password = WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    strncpy((char *)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid) - 1);

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "wifi_init_sta finished. Starting with SSID: %s", ssid);

    // Wait for connection or failure
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
            WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
            pdFALSE,
            pdFALSE,
            portMAX_DELAY);

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "Connected to AP SSID:%s", ssid);
        return ESP_OK;
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGE(TAG, "Failed to connect to SSID:%s", ssid);
        return ESP_FAIL;
    } else {
        ESP_LOGE(TAG, "UNEXPECTED EVENT");
        return ESP_FAIL;
    }
}

/**
 * Connect to WiFi with retry logic
 * Starts with primary SSID, event handler will switch SSIDs if needed
 */
static esp_err_t wifi_connect_with_retry(void)
{
    // Start with primary SSID (index 0)
    ESP_LOGI(TAG, "Starting WiFi connection with primary SSID: %s", s_ssid_list[0]);

    s_retry_num = 0;
    esp_err_t ret = wifi_init_sta(0);

    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "WiFi connected successfully to %s", s_ssid_list[s_current_ssid_index]);
        return ESP_OK;
    }

    ESP_LOGE(TAG, "Failed to connect to WiFi after all attempts");
    return ESP_FAIL;
}

/**
 * Initialize camera with proper reset and stabilization
 */
static esp_err_t init_camera(void)
{
    ESP_LOGI(TAG, "Initializing camera...");

    // Hardware reset using PWDN pin if available
#ifdef CAM_PIN_PWDN
    if (CAM_PIN_PWDN != -1) {
        gpio_set_direction(CAM_PIN_PWDN, GPIO_MODE_OUTPUT);

        // Power down the camera
        gpio_set_level(CAM_PIN_PWDN, 1);
        vTaskDelay(100 / portTICK_RATE_MS);

        // Power up the camera
        gpio_set_level(CAM_PIN_PWDN, 0);
        vTaskDelay(100 / portTICK_RATE_MS);

        ESP_LOGI(TAG, "Camera power cycled");
    }
#endif

    // Initialize camera with retry
    esp_err_t err = ESP_FAIL;
    for (int retry = 0; retry < 3; retry++) {
        err = esp_camera_init(&camera_config);
        if (err == ESP_OK) {
            break;
        }
        ESP_LOGW(TAG, "Camera init attempt %d failed with error 0x%x, retrying...", retry + 1, err);
        vTaskDelay(200 / portTICK_RATE_MS);
    }

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Camera init failed after retries with error 0x%x", err);
        return err;
    }

    ESP_LOGI(TAG, "Camera initialized successfully");

    // Wait for camera to stabilize
    vTaskDelay(500 / portTICK_RATE_MS);

    // Capture and discard a dummy frame to warm up the camera
    ESP_LOGI(TAG, "Warming up camera sensor...");
    camera_fb_t *fb = esp_camera_fb_get();
    if (fb) {
        esp_camera_fb_return(fb);
        ESP_LOGI(TAG, "Camera warmup successful");
    } else {
        ESP_LOGW(TAG, "Camera warmup failed, but continuing...");
    }

    // Wait a bit more for stability
    vTaskDelay(200 / portTICK_RATE_MS);

    // Initialize flash LED PWM
    flash_led_init();

    return ESP_OK;
}

/**
 * Initialize flash LED with PWM
 */
static void flash_led_init(void)
{
#ifdef FLASH_LED_PIN
    // Configure LEDC timer
    ledc_timer_config_t ledc_timer = {
        .speed_mode       = LEDC_LOW_SPEED_MODE,
        .duty_resolution  = FLASH_LEDC_DUTY_RES,
        .timer_num        = FLASH_LEDC_TIMER,
        .freq_hz          = FLASH_LEDC_FREQUENCY,
        .clk_cfg          = LEDC_AUTO_CLK
    };
    ledc_timer_config(&ledc_timer);

    // Configure LEDC channel
    ledc_channel_config_t ledc_channel = {
        .gpio_num       = FLASH_LED_PIN,
        .speed_mode     = LEDC_LOW_SPEED_MODE,
        .channel        = FLASH_LEDC_CHANNEL,
        .intr_type      = LEDC_INTR_DISABLE,
        .timer_sel      = FLASH_LEDC_TIMER,
        .duty           = 0,  // Start with LED off
        .hpoint         = 0
    };
    ledc_channel_config(&ledc_channel);

    ESP_LOGI(TAG, "Flash LED PWM initialized");
#endif
}

/**
 * Set flash LED brightness (0-255)
 */
static void flash_led_set_brightness(uint8_t brightness)
{
#ifdef FLASH_LED_PIN
    ledc_set_duty(LEDC_LOW_SPEED_MODE, FLASH_LEDC_CHANNEL, brightness);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, FLASH_LEDC_CHANNEL);
    ESP_LOGI(TAG, "Flash LED brightness set to %d/255", brightness);
#endif
}

/**
 * Turn on flash LED with configured brightness
 */
static void flash_led_on(void)
{
#ifdef FLASH_LED_PIN
    flash_led_set_brightness(s_flash_brightness);
    ESP_LOGI(TAG, "Flash LED turned on with brightness %d/255", s_flash_brightness);
#endif
}

/**
 * Turn off flash LED
 */
static void flash_led_off(void)
{
#ifdef FLASH_LED_PIN
    flash_led_set_brightness(0);
    ESP_LOGI(TAG, "Flash LED turned off");
#endif
}

/**
 * Capture JPEG image with retry logic and buffer flushing
 */
static camera_fb_t* capture_image(void)
{
    ESP_LOGI(TAG, "Turning on flash...");
    flash_led_on();

    // Wait for flash to stabilize
    vTaskDelay(300 / portTICK_RATE_MS);

    // Flush old frames from buffer by capturing and discarding them
    ESP_LOGI(TAG, "Flushing old frames from camera buffer...");
    for (int i = 0; i < 2; i++) {
        camera_fb_t *dummy_fb = esp_camera_fb_get();
        if (dummy_fb) {
            esp_camera_fb_return(dummy_fb);
            ESP_LOGI(TAG, "Discarded old frame %d/2", i + 1);
        }
        vTaskDelay(100 / portTICK_RATE_MS);
    }

    camera_fb_t *fb = NULL;

    // Now capture the actual fresh frame with retry
    for (int retry = 0; retry < 3; retry++) {
        ESP_LOGI(TAG, "Capturing fresh image (attempt %d/3)...", retry + 1);
        fb = esp_camera_fb_get();

        if (fb) {
            // Check if frame buffer is valid
            if (fb->len > 0 && fb->buf != NULL) {
                ESP_LOGI(TAG, "Image captured successfully: %zu bytes", fb->len);
                break;
            } else {
                ESP_LOGW(TAG, "Captured frame is empty, retrying...");
                esp_camera_fb_return(fb);
                fb = NULL;
            }
        } else {
            ESP_LOGW(TAG, "Camera capture failed on attempt %d, retrying...", retry + 1);
        }

        if (retry < 2) {
            vTaskDelay(500 / portTICK_RATE_MS);
        }
    }

    flash_led_off();

    if (!fb) {
        ESP_LOGE(TAG, "Camera capture failed after all retries");
        return NULL;
    }

    return fb;
}

/**
 * HTTP event handler
 */
static esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    switch(evt->event_id) {
        case HTTP_EVENT_ERROR:
            ESP_LOGD(TAG, "HTTP_EVENT_ERROR");
            break;
        case HTTP_EVENT_ON_CONNECTED:
            ESP_LOGD(TAG, "HTTP_EVENT_ON_CONNECTED");
            break;
        case HTTP_EVENT_HEADER_SENT:
            ESP_LOGD(TAG, "HTTP_EVENT_HEADER_SENT");
            break;
        case HTTP_EVENT_ON_HEADER:
            ESP_LOGD(TAG, "HTTP_EVENT_ON_HEADER, key=%s, value=%s", evt->header_key, evt->header_value);
            break;
        case HTTP_EVENT_ON_DATA:
            ESP_LOGD(TAG, "HTTP_EVENT_ON_DATA, len=%d", evt->data_len);
            break;
        case HTTP_EVENT_ON_FINISH:
            ESP_LOGD(TAG, "HTTP_EVENT_ON_FINISH");
            break;
        case HTTP_EVENT_DISCONNECTED:
            ESP_LOGD(TAG, "HTTP_EVENT_DISCONNECTED");
            break;
        case HTTP_EVENT_REDIRECT:
            ESP_LOGD(TAG, "HTTP_EVENT_REDIRECT");
            break;
    }
    return ESP_OK;
}

/**
 * Upload image to HTTPS server
 */
static esp_err_t upload_image(camera_fb_t *fb)
{
    ESP_LOGI(TAG, "Uploading image to %s", HTTPS_SERVER_URL);

    esp_http_client_config_t config = {
        .url = HTTPS_SERVER_URL,
        .event_handler = http_event_handler,
        .method = HTTP_METHOD_POST,
#ifdef HTTPS_SERVER_CERT
        .cert_pem = HTTPS_SERVER_CERT,
#endif
        .timeout_ms = 30000,
        .is_async = false,
        .disable_auto_redirect = false,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);

    // Set headers
    esp_http_client_set_header(client, "Content-Type", "image/jpeg");

    // Set POST data
    esp_http_client_set_post_field(client, (const char *)fb->buf, fb->len);

    // Perform request
    esp_err_t err = esp_http_client_perform(client);

    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "HTTPS POST Status = %d, content_length = %lld",
                status,
                esp_http_client_get_content_length(client));

        if (status >= 200 && status < 300) {
            err = ESP_OK;
        } else {
            ESP_LOGE(TAG, "Server returned error status: %d", status);
            err = ESP_FAIL;
        }
    } else {
        ESP_LOGE(TAG, "HTTPS POST request failed: %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    return err;
}

/**
 * Upload image with retry logic
 */
static esp_err_t upload_image_with_retry(camera_fb_t *fb)
{
    for (int attempt = 1; attempt <= UPLOAD_MAX_RETRY; attempt++) {
        ESP_LOGI(TAG, "Upload attempt %d/%d", attempt, UPLOAD_MAX_RETRY);

        esp_err_t ret = upload_image(fb);

        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "Image uploaded successfully");
            return ESP_OK;
        }

        ESP_LOGE(TAG, "Upload failed, attempt %d/%d", attempt, UPLOAD_MAX_RETRY);

        if (attempt < UPLOAD_MAX_RETRY) {
            ESP_LOGI(TAG, "Waiting %d seconds before retry...", UPLOAD_RETRY_DELAY_SEC);
            vTaskDelay(UPLOAD_RETRY_DELAY_SEC * 1000 / portTICK_RATE_MS);
        }
    }

    ESP_LOGE(TAG, "Failed to upload image after %d attempts", UPLOAD_MAX_RETRY);
    return ESP_FAIL;
}

/**
 * HTTP response buffer for config
 */
#define CONFIG_BUFFER_SIZE 512
static char config_response_buffer[CONFIG_BUFFER_SIZE];
static int config_response_len = 0;

/**
 * HTTP event handler for config fetch
 */
static esp_err_t config_http_event_handler(esp_http_client_event_t *evt)
{
    switch(evt->event_id) {
        case HTTP_EVENT_ON_DATA:
            if (evt->data_len > 0 && config_response_len + evt->data_len < CONFIG_BUFFER_SIZE) {
                memcpy(config_response_buffer + config_response_len, evt->data, evt->data_len);
                config_response_len += evt->data_len;
                config_response_buffer[config_response_len] = '\0';
            }
            break;
        default:
            break;
    }
    return ESP_OK;
}

/**
 * Fetch sleep configuration from server
 */
static int fetch_sleep_config(void)
{
    int sleep_seconds = DEEP_SLEEP_DURATION_SEC; // Default value

    config_response_len = 0;
    memset(config_response_buffer, 0, CONFIG_BUFFER_SIZE);

    ESP_LOGI(TAG, "Fetching sleep config from server...");

    esp_http_client_config_t config = {
        .url = "https://redhouse.yjroot.kr/api/gas_meter/config",
        .event_handler = config_http_event_handler,
        .method = HTTP_METHOD_GET,
#ifdef HTTPS_SERVER_CERT
        .cert_pem = HTTPS_SERVER_CERT,
#endif
        .timeout_ms = 10000,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_err_t err = esp_http_client_perform(client);

    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "Config fetch status = %d, response: %s", status, config_response_buffer);

        if (status == 200 && config_response_len > 0) {
            // Parse JSON
            cJSON *json = cJSON_Parse(config_response_buffer);
            if (json != NULL) {
                // Parse sleep_seconds
                cJSON *sleep_item = cJSON_GetObjectItem(json, "sleep_seconds");
                if (cJSON_IsNumber(sleep_item)) {
                    sleep_seconds = sleep_item->valueint;
                    ESP_LOGI(TAG, "Received sleep_seconds from server: %d", sleep_seconds);
                } else {
                    ESP_LOGW(TAG, "sleep_seconds not found in JSON, using default: %d", DEEP_SLEEP_DURATION_SEC);
                }

                // Parse flash_brightness
                cJSON *brightness_item = cJSON_GetObjectItem(json, "flash_brightness");
                if (cJSON_IsNumber(brightness_item)) {
                    int brightness_value = brightness_item->valueint;
                    if (brightness_value >= 0 && brightness_value <= 255) {
                        s_flash_brightness = (uint8_t)brightness_value;
                        ESP_LOGI(TAG, "Received flash_brightness from server: %d", s_flash_brightness);
                    } else {
                        ESP_LOGW(TAG, "flash_brightness out of range (0-255): %d, using default: %d",
                                 brightness_value, FLASH_BRIGHTNESS_DEFAULT);
                    }
                } else {
                    ESP_LOGW(TAG, "flash_brightness not found in JSON, using default: %d", FLASH_BRIGHTNESS_DEFAULT);
                }

                cJSON_Delete(json);
            } else {
                ESP_LOGE(TAG, "Failed to parse JSON, using defaults");
            }
        } else {
            ESP_LOGW(TAG, "Server returned non-200 status, using default: %d", DEEP_SLEEP_DURATION_SEC);
        }
    } else {
        ESP_LOGE(TAG, "Failed to fetch config: %s, using default: %d", esp_err_to_name(err), DEEP_SLEEP_DURATION_SEC);
    }

    esp_http_client_cleanup(client);
    return sleep_seconds;
}

/**
 * Enter deep sleep with proper camera power-off
 */
static void enter_deep_sleep(int sleep_seconds)
{
    ESP_LOGI(TAG, "Preparing for deep sleep...");

    // Ensure camera is deinitialized
    esp_camera_deinit();
    ESP_LOGI(TAG, "Camera deinitialized");

    // Hardware power-off camera using PWDN pin
#ifdef CAM_PIN_PWDN
    if (CAM_PIN_PWDN != -1) {
        gpio_set_direction(CAM_PIN_PWDN, GPIO_MODE_OUTPUT);
        gpio_set_level(CAM_PIN_PWDN, 1);  // Power down camera
        ESP_LOGI(TAG, "Camera powered down via PWDN pin");
    }
#endif

    // Turn off flash LED
    flash_led_off();

    ESP_LOGI(TAG, "Entering deep sleep for %d seconds...", sleep_seconds);

    // Configure deep sleep
    esp_sleep_enable_timer_wakeup(sleep_seconds * 1000000ULL);

    // Enter deep sleep
    esp_deep_sleep_start();
}

void app_main(void)
{
    ESP_LOGI(TAG, "ESP32 Camera HTTPS Upload Example");

    int sleep_seconds = DEEP_SLEEP_DURATION_SEC; // Default value

    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Initialize camera
    if (init_camera() != ESP_OK) {
        ESP_LOGE(TAG, "Camera initialization failed, entering deep sleep...");
        enter_deep_sleep(sleep_seconds);
        return;
    }

    // Connect to WiFi
    if (wifi_connect_with_retry() != ESP_OK) {
        ESP_LOGE(TAG, "WiFi connection failed, entering deep sleep...");
        enter_deep_sleep(sleep_seconds);
        return;
    }

    // Fetch sleep configuration from server
    sleep_seconds = fetch_sleep_config();

    // Capture image
    camera_fb_t *fb = capture_image();
    if (!fb) {
        ESP_LOGE(TAG, "Image capture failed, entering deep sleep...");
        esp_wifi_stop();
        esp_wifi_deinit();
        enter_deep_sleep(sleep_seconds);
        return;
    }

    // Upload image
    esp_err_t upload_result = upload_image_with_retry(fb);

    // Return frame buffer
    esp_camera_fb_return(fb);

    // Clean up WiFi (camera will be cleaned up in enter_deep_sleep)
    esp_wifi_stop();
    esp_wifi_deinit();

    if (upload_result == ESP_OK) {
        ESP_LOGI(TAG, "All tasks completed successfully!");
    } else {
        ESP_LOGE(TAG, "Upload failed, but entering deep sleep anyway...");
    }

    // Enter deep sleep
    enter_deep_sleep(sleep_seconds);
}
