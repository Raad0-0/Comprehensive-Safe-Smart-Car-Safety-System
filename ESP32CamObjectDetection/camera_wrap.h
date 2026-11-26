#ifndef CAMERA_WRAP_H
#define CAMERA_WRAP_H

#include "esp_camera.h"
#include <Arduino.h>

int initCamera();
esp_err_t grabImage(size_t& jpg_buf_len, uint8_t *jpg_buf);

#endif // CAMERA_WRAP_H
