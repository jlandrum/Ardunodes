#include <DIYables_TFT_Touch_Shield.h>

// HX8357D display output confirmed on this unit.
DIYables_TFT_HX8357D_Shield screen;
const uint16_t background = 0x0841;
const uint16_t ink = 0x07FF;
unsigned long lastSample = 0;
bool clearHeld = false;

void clearCanvas() {
  screen.fillRect(16, 100, 448, 150, 0xFFFF);
  screen.drawRect(16, 100, 448, 150, ink);
}

void setup() {
  Serial.begin(115200);
  screen.begin();
  screen.setRotation(1);
  // Measured on this screen using the four-target calibration tool.
  screen.setTouchCalibration(204, 904, 943, 190);
  screen.fillScreen(background);
  screen.setTextColor(0xFFFF);
  screen.setTextSize(3);
  screen.setCursor(16, 16);
  screen.print("Ardunodes: Touch");
  screen.setTextSize(2);
  screen.setCursor(16, 60);
  screen.print("Draw below with the stylus");
  clearCanvas();
  screen.fillRect(336, 266, 128, 42, 0x001F);
  screen.setCursor(370, 280);
  screen.print("CLEAR");
  Serial.println("Touch demo ready");
}

void loop() {
  const unsigned long now = millis();
  if (now - lastSample < 20) return;
  lastSample = now;
  int x, y;
  const bool touched = screen.getTouch(x, y);
  const bool clearPressed = touched && x >= 336 && x < 464 && y >= 266 && y < 308;
  if (clearPressed && !clearHeld) clearCanvas();
  clearHeld = clearPressed;
  if (!touched) return;

  if (x >= 21 && x < 459 && y >= 105 && y < 245) {
    screen.fillCircle(x, y, 4, 0xF800);
  }
  screen.fillRect(16, 274, 306, 24, background);
  screen.setTextColor(ink);
  screen.setTextSize(2);
  screen.setCursor(16, 278);
  screen.print("X: "); screen.print(x);
  screen.print("  Y: "); screen.print(y);
  Serial.print("Touch: "); Serial.print(x);
  Serial.print(", "); Serial.println(y);
}
