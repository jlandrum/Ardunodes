#include <DIYables_TFT_Touch_Shield.h>
DIYables_TFT_HX8357D_Shield screen;
const int px[] = {24, 455, 455, 24};
const int py[] = {24, 24, 295, 295};
int rx[4], ry[4];
int corner = 0;

void target() {
  screen.fillScreen(0x0841);
  screen.setTextColor(0xFFFF);
  screen.setTextSize(2);
  screen.setCursor(80, 100);
  screen.print("Hold the red target");
  screen.setCursor(80, 130);
  screen.print("until it turns green");
  screen.setCursor(80, 160);
  screen.print("Then release. Step "); screen.print(corner + 1);
  screen.drawCircle(px[corner], py[corner], 14, 0xF800);
  screen.drawLine(px[corner]-18, py[corner], px[corner]+18, py[corner], 0xF800);
  screen.drawLine(px[corner], py[corner]-18, px[corner], py[corner]+18, 0xF800);
}

void setup() {
  Serial.begin(115200);
  screen.begin();
  screen.setRotation(1);
  target();
}

void loop() {
  long sx = 0, sy = 0;
  int count = 0;
  while (count < 20) {
    int x, y, z;
    screen.readTouchRaw(x, y, z);
    if (z > 10) { sx += x; sy += y; ++count; }
    else { sx = sy = 0; count = 0; }
    delay(20);
  }
  rx[corner] = sx / count;
  ry[corner] = sy / count;
  screen.fillCircle(px[corner], py[corner], 12, 0x07E0);
  // Require a sustained release before advancing to prevent duplicate captures.
  int released = 0;
  while (released < 10) {
    int x, y, z;
    screen.readTouchRaw(x, y, z);
    released = z <= 10 ? released + 1 : 0;
    delay(20);
  }
  if (++corner < 4) { target(); return; }

  // Rotation 1 maps raw Y to screen X, raw X to screen Y.
  // Extrapolate inset targets to the actual edges, avoiding a scale error.
  long rawTop = (rx[0] + rx[1]) / 2;
  long rawBottom = (rx[2] + rx[3]) / 2;
  long rawLeft = (ry[0] + ry[3]) / 2;
  long rawRight = (ry[1] + ry[2]) / 2;
  int minX = rawTop - (rawBottom - rawTop) * 24 / 271;
  int maxX = rawBottom + (rawBottom - rawTop) * 24 / 271;
  int minY = rawLeft - (rawRight - rawLeft) * 24 / 431;
  int maxY = rawRight + (rawRight - rawLeft) * 24 / 431;
  screen.fillScreen(0x0841);
  screen.setTextColor(0xFFFF);
  screen.setTextSize(2);
  screen.setCursor(20, 40); screen.print("Calibration complete");
  screen.setCursor(20, 90); screen.print("Send these four values:");
  screen.setCursor(20, 140);
  screen.print(minX); screen.print(", "); screen.print(maxX);
  screen.print(", "); screen.print(minY); screen.print(", "); screen.print(maxY);
  Serial.print("setTouchCalibration("); Serial.print(minX); Serial.print(", ");
  Serial.print(maxX); Serial.print(", "); Serial.print(minY); Serial.print(", ");
  Serial.print(maxY); Serial.println(");");
  while (true) delay(100);
}
