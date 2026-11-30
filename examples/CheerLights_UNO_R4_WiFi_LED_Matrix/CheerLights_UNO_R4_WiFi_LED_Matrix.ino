/*
'CheerLights_UNO_R4_WiFi_LED_Matrix' scrolls the current CheerLights color name across the 12 by 8 LED matrix
on the Arduino UNO R4 WiFi, in CheerLights Pixel, the CheerLights 5 by 7 pixel font.

Put your Wi-Fi name and password in secrets.h.
cheerlights_pixel.h is CheerLights Pixel 1.0.0 (https://github.com/cheerlights/cheerlights-pixel-font),
under the SIL Open Font License 1.1.

To join the CheerLights community, visit https://cheerlights.com.
*/

#include <CheerLights.h>
#include "Arduino_LED_Matrix.h"
#include "cheerlights_pixel.h"
#include "secrets.h"

CheerLights CheerLights;
ArduinoLEDMatrix matrix;

const int WIDTH = 12;
const int HEIGHT = 8;
const unsigned long UPDATE_INTERVAL_MS = 15000;  // how often to ask for the current color
const unsigned long SCROLL_STEP_MS = 80;         // one column every 80 ms

// Shown while the board connects to Wi-Fi.
byte cheerLightsIcon[HEIGHT][WIDTH] = {
  { 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0 },
  { 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0 },
  { 1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1 },
  { 1, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 1 },
  { 1, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 1 },
  { 1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1 },
  { 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0 },
  { 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0 }
};

uint8_t frame[HEIGHT][WIDTH];
uint8_t columns[200];  // the laid-out text, one byte per column, bit 0 the top row
int columnCount = 0;
int offset = -WIDTH;   // the text's first column starts just off the right edge
char shownName[32] = "";
char nextName[32] = "";
unsigned long lastUpdate = 0;
unsigned long lastStep = 0;

// Turn UTF-8 text into columns of pixels, with one dark column between letters.
void layOut(const char* text) {
  columnCount = 0;
  int joins = 0;
  for (const char* p = text; *p;) {
    cl_pixel_glyph glyph;
    uint32_t code = cl_pixel_next(&p);
    if (cl_pixel_ignored(code)) continue;
    if (!cl_pixel_find(code, &glyph) && !cl_pixel_find('?', &glyph)) continue;
    int join = glyph.flags & CL_PIXEL_JOIN;
    if (columnCount && !(joins && join) && columnCount < (int)sizeof columns) columns[columnCount++] = 0;
    for (uint8_t x = 0; x < glyph.width && columnCount < (int)sizeof columns; x++) {
      columns[columnCount++] = cl_pixel_column(&glyph, x);
    }
    joins = join;
  }
}

void drawFrame() {
  for (int x = 0; x < WIDTH; x++) {
    int c = offset + x;
    uint8_t bits = (c >= 0 && c < columnCount) ? columns[c] : 0;
    for (int y = 0; y < HEIGHT; y++) frame[y][x] = bits >> y & 1;
  }
  matrix.renderBitmap(frame, HEIGHT, WIDTH);
}

void updateColor() {
  CheerLights.getCurrentColor();
  const char* name = CheerLights.currentColorName();
  if (strcmp(name, nextName) != 0) {
    strncpy(nextName, name, sizeof nextName - 1);
    Serial.print("CheerLights: ");
    Serial.println(nextName);
  }
}

void setup() {
  Serial.begin(115200);
  matrix.begin();
  matrix.renderBitmap(cheerLightsIcon, HEIGHT, WIDTH);

  CheerLights.begin(SECRET_SSID, SECRET_PASSWORD);
  updateColor();
  lastUpdate = millis();
}

void loop() {
  unsigned long now = millis();

  if (now - lastUpdate >= UPDATE_INTERVAL_MS) {
    lastUpdate = now;
    updateColor();
  }

  if (now - lastStep >= SCROLL_STEP_MS) {
    lastStep = now;
    // A new color takes over when the current name has scrolled off, so the text never jumps.
    if (offset == -WIDTH && strcmp(shownName, nextName) != 0) {
      strncpy(shownName, nextName, sizeof shownName - 1);
      layOut(shownName);
    }
    if (columnCount == 0) return;  // no color yet: the icon stays up
    drawFrame();
    offset++;
    if (offset >= columnCount) offset = -WIDTH;
  }
}
