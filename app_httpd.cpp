#include "Arduino.h"
#include "esp_http_server.h"
#include "esp_timer.h"
#include "esp_camera.h"
#include "img_converters.h"
#include "fb_gfx.h"
#include "human_face_detect_msr01.hpp"
#include "human_face_detect_mnp01.hpp"

#define PART_BOUNDARY "123456789000000000000987654321"
static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* _STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char* _STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

httpd_handle_t stream_httpd = NULL;

static esp_err_t stream_handler(httpd_req_t *req) {
    camera_fb_t *fb = NULL;
    esp_err_t res = ESP_OK;
    size_t _jpg_buf_len = 0;
    uint8_t *_jpg_buf = NULL;
    char *part_buf[64];

    HumanFaceDetectMSR01 s1(0.3F, 0.5F, 10, 0.2F);

    res = httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);
    if (res != ESP_OK) {
        return res;
    }

    while (true) {
        fb = esp_camera_fb_get();
        if (!fb) {
            Serial.println("Camera capture failed");
            res = ESP_FAIL;
        } else {
            bool detected = false;
            int face_x = 0;
            int face_y = 0;

            if (fb->format == PIXFORMAT_JPEG) {
                size_t out_len = fb->width * fb->height * 3;
                uint8_t *out_buf = (uint8_t*)malloc(out_len);
                if (out_buf) {
                    if (fmt2rgb888(fb->buf, fb->len, fb->format, out_buf)) {
                        std::list<dl::detect::result_t> &results = s1.infer((uint8_t *)out_buf, {(int)fb->height, (int)fb->width, 3});
                        if (results.size() > 0) {
                            detected = true;
                            int x = (int)results.front().box[0];
                            int y = (int)results.front().box[1];
                            int w = (int)results.front().box[2] - x + 1;
                            int h = (int)results.front().box[3] - y + 1;
                            
                            face_x = x + (w / 2);
                            face_y = y + (h / 2);
                        }
                    }
                    free(out_buf);
                }
            }

            if (detected) {
                Serial.printf("FACE:%d,%d\n", face_x, face_y);
            } else {
//                Serial.println("NO_FACE");
            }

            _jpg_buf_len = fb->len;
            _jpg_buf = fb->buf;
        }

        if (res == ESP_OK) {
            res = httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
        }
        if (res == ESP_OK) {
            size_t hlen = snprintf((char *)part_buf, 64, _STREAM_PART, _jpg_buf_len);
            res = httpd_resp_send_chunk(req, (const char *)part_buf, hlen);
        }
        if (res == ESP_OK) {
            res = httpd_resp_send_chunk(req, (const char *)_jpg_buf, _jpg_buf_len);
        }

        if (fb) {
            esp_camera_fb_return(fb);
            fb = NULL;
            _jpg_buf = NULL;
        }

        if (res != ESP_OK) {
            break;
        }
    }
    return res;
}

void startCameraServer() {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;

    httpd_uri_t stream_uri = {
        .uri = "/stream",
        .method = HTTP_GET,
        .handler = stream_handler,
        .user_ctx = NULL
    };

    if (httpd_start(&stream_httpd, &config) == ESP_OK) {
        httpd_register_uri_handler(stream_httpd, &stream_uri);
    }
}
