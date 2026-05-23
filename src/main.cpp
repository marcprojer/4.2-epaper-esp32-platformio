#include <Arduino.h>
#include <LittleFS.h>
#include <GxEPD2_BW.h>
#include <GxEPD2_3C.h>
#include <GxEPD2_4C.h>
#include <memory>

// ESP32 CS(SS)=5,SCL(SCK)=18,SDA(MOSI)=23,BUSY=4,RES(RST)=17,DC=16
#define CS_PIN (5)
#define BUSY_PIN (4)
#define RES_PIN (16)
#define DC_PIN (17)

// 4.2'' EPD Module (black/white/red)
GxEPD2_3C<GxEPD2_420c_GDEY042Z98, GxEPD2_420c_GDEY042Z98::HEIGHT>
  display(GxEPD2_420c_GDEY042Z98(/*CS=5*/ CS_PIN, /*DC=*/ DC_PIN,
                  /*RES=*/ RES_PIN, /*BUSY=*/ BUSY_PIN));

static uint16_t readU16(const uint8_t* ptr) {
  return static_cast<uint16_t>(ptr[0] | (static_cast<uint16_t>(ptr[1]) << 8));
}

static uint32_t readU32(const uint8_t* ptr) {
  return static_cast<uint32_t>(ptr[0]) |
         (static_cast<uint32_t>(ptr[1]) << 8) |
         (static_cast<uint32_t>(ptr[2]) << 16) |
         (static_cast<uint32_t>(ptr[3]) << 24);
}

static uint16_t mapBmpPixelToEpaperColor(uint8_t blue, uint8_t green, uint8_t red) {
  const uint16_t luminance = static_cast<uint16_t>((30u * red + 59u * green + 11u * blue) / 100u);
  if (red > 150 && red > green + 35 && red > blue + 35) {
    return GxEPD_RED;
  }
  if (luminance < 110) {
    return GxEPD_BLACK;
  }
  return GxEPD_WHITE;
}

static bool showBmp3Color(const char* path) {
  File file = LittleFS.open(path, "r");
  if (!file) {
    return false;
  }

  uint8_t header[54];
  if (file.read(header, sizeof(header)) != static_cast<size_t>(sizeof(header))) {
    return false;
  }

  if (header[0] != 'B' || header[1] != 'M') {
    return false;
  }

  const uint32_t pixelOffset = readU32(&header[10]);
  const uint32_t dibSize = readU32(&header[14]);
  const int32_t rawWidth = static_cast<int32_t>(readU32(&header[18]));
  const int32_t rawHeight = static_cast<int32_t>(readU32(&header[22]));
  const uint16_t planes = readU16(&header[26]);
  const uint16_t bitsPerPixel = readU16(&header[28]);
  const uint32_t compression = readU32(&header[30]);

  if (dibSize < 40 || planes != 1 || bitsPerPixel != 24 || compression != 0 ||
      rawWidth <= 0 || rawHeight == 0) {
    return false;
  }

  const bool bottomUp = rawHeight > 0;
  const uint16_t width = static_cast<uint16_t>(rawWidth);
  const uint16_t height = static_cast<uint16_t>(rawHeight > 0 ? rawHeight : -rawHeight);
  const size_t srcRowBytes = ((static_cast<size_t>(width) * 3u + 3u) / 4u) * 4u;

  std::unique_ptr<uint8_t[]> row(new uint8_t[srcRowBytes]);

  file.seek(pixelOffset, SeekSet);
  display.setRotation(1);
  display.setFullWindow();
  const int16_t outW = display.width();
  const int16_t outH = display.height();
  const uint16_t drawW = (static_cast<uint32_t>(width) * outH <= static_cast<uint32_t>(height) * outW)
                             ? static_cast<uint16_t>((static_cast<uint32_t>(width) * outH) / height)
                             : static_cast<uint16_t>(outW);
  const uint16_t drawH = (static_cast<uint32_t>(width) * outH <= static_cast<uint32_t>(height) * outW)
                             ? static_cast<uint16_t>(outH)
                             : static_cast<uint16_t>((static_cast<uint32_t>(height) * outW) / width);
  const int16_t offsetX = (outW - static_cast<int16_t>(drawW)) / 2;
  const int16_t offsetY = (outH - static_cast<int16_t>(drawH)) / 2;

  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    int32_t lastSrcRow = -1;
    for (int16_t y = 0; y < static_cast<int16_t>(drawH); ++y) {
      const uint16_t srcY = static_cast<uint16_t>((static_cast<uint32_t>(y) * height) / drawH);
      if (static_cast<int32_t>(srcY) != lastSrcRow) {
        const uint32_t fileRow = bottomUp ? (height - 1u - srcY) : srcY;
        if (!file.seek(pixelOffset + (fileRow * srcRowBytes), SeekSet)) {
          return false;
        }
        if (file.read(row.get(), srcRowBytes) != srcRowBytes) {
          return false;
        }
        lastSrcRow = static_cast<int32_t>(srcY);
      }

      for (int16_t x = 0; x < static_cast<int16_t>(drawW); ++x) {
        const uint16_t srcX = static_cast<uint16_t>((static_cast<uint32_t>(x) * width) / drawW);
        const uint8_t* pixel = row.get() + (static_cast<size_t>(srcX) * 3u);
        const uint16_t color = mapBmpPixelToEpaperColor(pixel[0], pixel[1], pixel[2]);
        if (color != GxEPD_WHITE) {
          display.drawPixel(offsetX + x, offsetY + y, color);
        }
      }
    }
  } while (display.nextPage());

  return true;
}

static void showImageScreen() {
  if (!showBmp3Color("/schnegge.bmp")) {
    display.setRotation(1);
    display.setFullWindow();
    display.firstPage();
    do {
      display.fillScreen(GxEPD_WHITE);
    } while (display.nextPage());
  }
}

void setup() {
  Serial.begin(115200);
  LittleFS.begin(true);
  display.init(115200, true, 50, false);
  showImageScreen();
  display.hibernate();
}

void loop() {
}
