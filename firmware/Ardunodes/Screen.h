#pragma once
#include <Arduino.h>

// Calibration is in the driver's raw, current-orientation coordinate space.
struct Calibration { int16_t x0, x1, y0, y1; };
struct Touch { int16_t x, y; };
class Screen {
public:
  virtual ~Screen() = default;
  virtual void begin() = 0;
  virtual bool available() const = 0;
  virtual int width() const = 0;
  virtual int height() const = 0;
  virtual void clear(uint16_t color) = 0;
  virtual void rect(int x, int y, int w, int h, uint16_t color) = 0;
  virtual void dot(int x, int y, int radius, uint16_t color) = 0;
  virtual void text(int x, int y, const char* value, uint8_t size, uint16_t color) = 0;
  virtual bool touch(Touch& point) = 0;
  virtual bool canCalibrate() const { return false; }
  virtual bool rawTouch(Touch& point) { return false; }
  virtual void calibrate(const Calibration&) {}
};
Screen& deviceScreen();
