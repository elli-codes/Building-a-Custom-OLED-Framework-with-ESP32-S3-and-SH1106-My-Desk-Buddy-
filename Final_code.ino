#include <Wire.h>
#include <math.h>
#include <string.h>

const uint8_t OLED_ADDR = 0x3C;

#define OLED_WIDTH   128
#define OLED_HEIGHT  64
#define OLED_OFFSET  2

#define DRAW_BOW 1

// =====================================
// Framebuffer
// =====================================

uint8_t framebuffer[8][128];


// =====================================
// Send Command
// =====================================

uint8_t sendCommand(uint8_t cmd)
{
    Wire.beginTransmission(OLED_ADDR);
    Wire.write(0x00);
    Wire.write(cmd);

    return Wire.endTransmission();
}


// =====================================
// Send Display Data
// =====================================

uint8_t sendData(uint8_t data)
{
    Wire.beginTransmission(OLED_ADDR);
    Wire.write(0x40);
    Wire.write(data);

    return Wire.endTransmission();
}


// =====================================
// Select Page
// =====================================

uint8_t setPage(uint8_t page)
{
    if (page > 7)
        return 1;

    return sendCommand(0xB0 | page);
}


// =====================================
// Select Column
// =====================================

uint8_t setColumn(uint8_t column)
{
    if (column > 131)
        return 1;

    uint8_t error;

    error = sendCommand(column & 0x0F);

    if (error != 0)
        return error;

    error = sendCommand(0x10 | (column >> 4));

    return error;
}


// =====================================
// Clear Framebuffer
// =====================================

void clearBuffer()
{
    for (uint8_t page = 0; page < 8; page++)
    {
        for (uint8_t column = 0; column < OLED_WIDTH; column++)
        {
            framebuffer[page][column] = 0x00;
        }
    }
}


// =====================================
// Draw Pixel
// =====================================

void drawPixel(int16_t x, int16_t y, uint8_t color)
{
    if (x < 0 || x >= OLED_WIDTH ||
        y < 0 || y >= OLED_HEIGHT)
        return;

    uint8_t page = y / 8;
    uint8_t bit = y % 8;

    uint8_t mask = 1 << bit;

    if (color)
        framebuffer[page][x] |= mask;
    else
        framebuffer[page][x] &= (uint8_t)~mask;
}


// =====================================
// Draw Line
// =====================================

void drawLine(int16_t x0, int16_t y0,
              int16_t x1, int16_t y1,
              uint8_t color)
{
    int16_t dx = abs(x1 - x0);
    int16_t dy = abs(y1 - y0);

    int16_t sx = (x0 < x1) ? 1 : -1;
    int16_t sy = (y0 < y1) ? 1 : -1;

    int16_t err = dx - dy;

    while (true)
    {
        drawPixel(x0, y0, color);

        if (x0 == x1 && y0 == y1)
            break;

        int16_t e2 = 2 * err;

        if (e2 > -dy)
        {
            err -= dy;
            x0 += sx;
        }

        if (e2 < dx)
        {
            err += dx;
            y0 += sy;
        }
    }
}


// =====================================
// Draw Ring
// =====================================

void drawRing(int16_t cx, int16_t cy,
              int16_t r, int16_t thickness,
              uint8_t color)
{
    int16_t rIn = r - thickness;

    for (int16_t y = -r; y <= r; y++)
    {
        for (int16_t x = -r; x <= r; x++)
        {
            int16_t d = x * x + y * y;

            if (d <= r * r && d > rIn * rIn)
                drawPixel(cx + x, cy + y, color);
        }
    }
}


// =====================================
// Fill Circle
// =====================================

void fillCircle(int16_t cx, int16_t cy,
                int16_t r, uint8_t color)
{
    for (int16_t y = -r; y <= r; y++)
    {
        for (int16_t x = -r; x <= r; x++)
        {
            if (x * x + y * y <= r * r)
                drawPixel(cx + x, cy + y, color);
        }
    }
}


// =====================================
// Fill Ellipse
// =====================================

void fillEllipse(int16_t cx, int16_t cy,
                 int16_t rx, int16_t ry,
                 uint8_t color)
{
    int32_t rx2 = (int32_t)rx * rx;
    int32_t ry2 = (int32_t)ry * ry;

    for (int16_t y = -ry; y <= ry; y++)
    {
        for (int16_t x = -rx; x <= rx; x++)
        {
            if ((int32_t)x * x * ry2 +
                (int32_t)y * y * rx2 <= rx2 * ry2)
            {
                drawPixel(cx + x, cy + y, color);
            }
        }
    }
}


// =====================================
// Draw Blush
// =====================================

void drawBlush(int16_t cx, int16_t cy,
               int16_t rx, int16_t ry)
{
    int32_t rx2 = (int32_t)rx * rx;
    int32_t ry2 = (int32_t)ry * ry;

    for (int16_t y = -ry; y <= ry; y++)
    {
        for (int16_t x = -rx; x <= rx; x++)
        {
            if ((int32_t)x * x * ry2 +
                (int32_t)y * y * rx2 <= rx2 * ry2)
            {
                if (((cx + x + cy + y) & 1) == 0)
                    drawPixel(cx + x, cy + y, 1);
            }
        }
    }
}


// =====================================
// Draw Eye Lash
// =====================================

void drawEyeLash(int16_t ecx, int16_t ecy,
                 int16_t rx, int16_t ry,
                 int16_t angleDeg, int16_t len,
                 uint8_t color)
{
    float a = angleDeg * 3.14159265f / 180.0f;

    float ux = cosf(a);
    float uy = -sinf(a);

    float px = ecx + rx * ux;
    float py = ecy + ry * uy;

    int16_t x0 = (int16_t)roundf(px);
    int16_t y0 = (int16_t)roundf(py);

    int16_t x1 = (int16_t)roundf(px + len * ux);
    int16_t y1 = (int16_t)roundf(py + len * uy);

    drawLine(x0, y0, x1, y1, color);
}


// =====================================
// Draw Animated Eye
// =====================================

void drawEye(int16_t cx, int16_t cy,
             int16_t open,
             int16_t gazeX,
             int16_t gazeY)
{
    const int16_t RX = 8;

    int16_t RY = (11 * open) / 100;

    if (RY < 1)
        RY = 1;

    // White eye
    fillEllipse(cx, cy, RX, RY, 1);

    // Eyelashes
    drawEyeLash(cx, cy, RX, RY, 40, 5, 1);
    drawEyeLash(cx, cy, RX, RY, 65, 5, 1);
    drawEyeLash(cx, cy, RX, RY, 90, 4, 1);
    drawEyeLash(cx, cy, RX, RY, 115, 5, 1);
    drawEyeLash(cx, cy, RX, RY, 140, 5, 1);

    // Pupil
    if (open >= 45)
    {
        fillEllipse(cx + gazeX,
                    cy + gazeY,
                    3, 4, 0);

        // Sparkles
        drawPixel(cx + gazeX - 1,
                  cy + gazeY - 2, 1);

        drawPixel(cx + gazeX + 2,
                  cy + gazeY + 2, 1);
    }
}


// =====================================
// Animated Smile
// =====================================

void drawSmile(uint8_t amount)
{
    const int16_t cx = 64;

    if (amount > 100)
        amount = 100;

    for (int16_t x = -10; x <= 10; x++)
    {
        float upper = 53.0f - (x * x) / 55.0f;

        float depth = 1.0f + (amount * 5.0f / 100.0f);

        float lower = upper +
                      depth * (1.0f - (x * x) / 121.0f);

        int16_t y0 = (int16_t)roundf(upper);
        int16_t y1 = (int16_t)roundf(lower);

        for (int16_t y = y0; y <= y1; y++)
            drawPixel(cx + x, y, 1);
    }
}


// =====================================
// Draw Tilted Ring
// =====================================

void drawTiltedRing(int16_t cx, int16_t cy,
                    int16_t rx, int16_t ry,
                    int16_t angleDeg, uint8_t color)
{
    float a = angleDeg * 3.14159265f / 180.0f;

    float c = cosf(a);
    float s = sinf(a);

    float rxo = (float)rx * rx;
    float ryo = (float)ry * ry;

    float rxi = (float)(rx - 1) * (rx - 1);
    float ryi = (float)(ry - 1) * (ry - 1);

    int16_t ext = rx + 1;

    for (int16_t y = -ext; y <= ext; y++)
    {
        for (int16_t x = -ext; x <= ext; x++)
        {
            float u = x * c - y * s;
            float v = x * s + y * c;

            float fo = (u * u) / rxo + (v * v) / ryo;
            float fi = (u * u) / rxi + (v * v) / ryi;

            if (fo <= 1.0f && fi > 1.0f)
                drawPixel(cx + x, cy + y, color);
        }
    }
}


// =====================================
// Draw Bow
// =====================================

void drawBow()
{
    const int16_t kx = 14;
    const int16_t ky = 8;
    const int16_t tilt = 25;

    float a = tilt * 3.14159265f / 180.0f;

    int16_t ox = (int16_t)roundf(7.0f * cosf(a));
    int16_t oy = (int16_t)roundf(7.0f * sinf(a));

    drawTiltedRing(kx + ox, ky - oy, 6, 4, tilt, 1);
    drawTiltedRing(kx - ox, ky + oy, 6, 4, tilt, 1);

    fillCircle(kx, ky, 2, 1);

    drawLine(kx - 1, ky + 2, kx - 6, ky + 10, 1);
    drawLine(kx, ky + 2, kx - 5, ky + 10, 1);

    drawLine(kx + 1, ky + 2, kx + 4, ky + 7, 1);
    drawLine(kx + 2, ky + 2, kx + 5, ky + 7, 1);
}


// =====================================
// Draw Curved Bridge
// =====================================

void drawBridge(int16_t x0, int16_t y0,
                int16_t x1, int16_t y1,
                int16_t cx, int16_t cy)
{
    const uint8_t STEPS = 24;

    int16_t px = x0;
    int16_t py = y0;

    for (uint8_t i = 1; i <= STEPS; i++)
    {
        float t = (float)i / STEPS;
        float m = 1.0f - t;

        int16_t x = (int16_t)roundf(
            m * m * x0 + 2 * m * t * cx + t * t * x1
        );

        int16_t y = (int16_t)roundf(
            m * m * y0 + 2 * m * t * cy + t * t * y1
        );

        drawLine(px, py, x, y, 1);
        drawLine(px, py + 1, x, y + 1, 1);

        px = x;
        py = y;
    }
}


// =====================================
// Draw Face
// =====================================

void drawFace(int16_t eyeOpen,
              int16_t gazeX,
              int16_t gazeY,
              uint8_t smileAmount)
{
    const int16_t LX = 32;
    const int16_t RX = 96;
    const int16_t CY = 30;
    const int16_t R = 19;

    // Glasses
    drawRing(LX, CY, R, 2, 1);
    drawRing(RX, CY, R, 2, 1);

    // Bridge
    drawBridge(LX + R - 1, CY - 1,
               RX - R + 1, CY - 1,
               64, CY - 10);

    // Left eye
    drawEye(LX, CY + 2,
            eyeOpen, gazeX, gazeY);

    // Right eye
    drawEye(RX, CY + 2,
            eyeOpen, gazeX, gazeY);

    // Smile
    drawSmile(smileAmount);

    // Blush
    drawBlush(LX - 14, 54, 5, 3);
    drawBlush(RX + 14, 54, 5, 3);

    // Bow
#if DRAW_BOW
    drawBow();
#endif
}


// =====================================
// Update Display
// =====================================

uint8_t updateDisplay()
{
    uint8_t error;

    for (uint8_t page = 0; page < 8; page++)
    {
        error = setPage(page);

        if (error != 0)
            return error;

        error = setColumn(OLED_OFFSET);

        if (error != 0)
            return error;

        for (uint8_t x = 0; x < OLED_WIDTH; x += 16)
        {
            Wire.beginTransmission(OLED_ADDR);
            Wire.write(0x40);

            for (uint8_t i = 0; i < 16; i++)
                Wire.write(framebuffer[page][x + i]);

            error = Wire.endTransmission();

            if (error != 0)
                return error;
        }
    }

    return 0;
}


// =====================================
// Show Face
// =====================================

void showFace(int16_t eyeOpen,
              int16_t gazeX,
              int16_t gazeY,
              uint8_t smileAmount)
{
    clearBuffer();

    drawFace(eyeOpen,
             gazeX,
             gazeY,
             smileAmount);

    updateDisplay();
}


// =====================================
// HI! FONT - 5x7
// =====================================

void getHiBitmap(char c, uint8_t bitmap[5])
{
    switch (c)
    {
        case 'H':
            {
                uint8_t b[] = {0x7F,0x08,0x08,0x08,0x7F};
                memcpy(bitmap, b, 5);
                break;
            }

        case 'I':
            {
                uint8_t b[] = {0x00,0x41,0x7F,0x41,0x00};
                memcpy(bitmap, b, 5);
                break;
            }

        // Lowercase i, used in "Hiii!"
        case 'i':
            {
                uint8_t b[] = {0x00,0x00,0x7D,0x00,0x00};
                memcpy(bitmap, b, 5);
                break;
            }

        case '!':
            {
                uint8_t b[] = {0x00,0x00,0x5F,0x00,0x00};
                memcpy(bitmap, b, 5);
                break;
            }

        default:
            memset(bitmap, 0, 5);
            break;
    }
}


// =====================================
// Draw HI Character
// =====================================

void drawHiChar(char c,
                int16_t x,
                int16_t y,
                uint8_t scale)
{
    uint8_t bitmap[5];

    getHiBitmap(c, bitmap);

    for (uint8_t col = 0; col < 5; col++)
    {
        for (uint8_t row = 0; row < 7; row++)
        {
            if (bitmap[col] & (1 << row))
            {
                for (uint8_t sx = 0; sx < scale; sx++)
                {
                    for (uint8_t sy = 0; sy < scale; sy++)
                    {
                        drawPixel(x + col * scale + sx,
                                  y + row * scale + sy,
                                  1);
                    }
                }
            }
        }
    }
}


// =====================================
// Draw HI Text
// =====================================

void drawHiText(const char *text,
                int16_t x,
                int16_t y,
                uint8_t scale)
{
    while (*text)
    {
        drawHiChar(*text, x, y, scale);

        x += 6 * scale;

        text++;
    }
}


// =====================================
// SUBSCRIBE FONT - 4x7
// =====================================

void getSubscribeBitmap(char c, uint8_t bitmap[4])
{
    switch (c)
    {
        case '(':
            {
                uint8_t b[] = {0x1C,0x22,0x41,0x00};
                memcpy(bitmap,b,4);
                break;
            }

        case ')':
            {
                uint8_t b[] = {0x41,0x22,0x1C,0x00};
                memcpy(bitmap,b,4);
                break;
            }

        case ':':
            {
                uint8_t b[] = {0x00,0x36,0x36,0x00};
                memcpy(bitmap,b,4);
                break;
            }

        case 'S':
            {
                uint8_t b[] = {0x26,0x49,0x49,0x32};
                memcpy(bitmap,b,4);
                break;
            }

        case 'U':
            {
                uint8_t b[] = {0x3F,0x40,0x40,0x3F};
                memcpy(bitmap,b,4);
                break;
            }

        case 'B':
            {
                uint8_t b[] = {0x7F,0x49,0x49,0x36};
                memcpy(bitmap,b,4);
                break;
            }

        case 'C':
            {
                uint8_t b[] = {0x3E,0x41,0x41,0x22};
                memcpy(bitmap,b,4);
                break;
            }

        case 'R':
            {
                uint8_t b[] = {0x7F,0x09,0x19,0x66};
                memcpy(bitmap,b,4);
                break;
            }

        case 'I':
            {
                uint8_t b[] = {0x41,0x7F,0x41,0x00};
                memcpy(bitmap,b,4);
                break;
            }

        case 'E':
            {
                uint8_t b[] = {0x7F,0x49,0x49,0x41};
                memcpy(bitmap,b,4);
                break;
            }

        default:
            memset(bitmap, 0, 4);
            break;
    }
}


// =====================================
// Draw SUBSCRIBE Character
// =====================================

void drawSubscribeChar(char c,
                       int16_t x,
                       int16_t y,
                       uint8_t scale)
{
    uint8_t bitmap[4];

    getSubscribeBitmap(c, bitmap);

    for (uint8_t col = 0; col < 4; col++)
    {
        for (uint8_t row = 0; row < 7; row++)
        {
            if (bitmap[col] & (1 << row))
            {
                for (uint8_t sx = 0; sx < scale; sx++)
                {
                    for (uint8_t sy = 0; sy < scale; sy++)
                    {
                        drawPixel(x + col * scale + sx,
                                  y + row * scale + sy,
                                  1);
                    }
                }
            }
        }
    }
}


// =====================================
// Draw SUBSCRIBE Text
// =====================================

void drawSubscribeText(const char *text,
                       int16_t x,
                       int16_t y,
                       uint8_t scale)
{
    while (*text)
    {
        drawSubscribeChar(*text, x, y, scale);

        // Four pixels for character + one pixel spacing
        x += 5 * scale;

        text++;
    }
}


// =====================================
// Show Animated Text
// =====================================

void showAnimatedText(const char *message)
{
    bool isHi = (strcmp(message, "Hiii!") == 0);

    // HI! uses scale 2 and 3
    // SUBSCRIBE uses scale 1 and 2
    const uint8_t hiScales[] = {2, 3, 3, 2};
    const uint8_t subScales[] = {1, 2, 2, 1};

    for (uint8_t i = 0; i < 4; i++)
    {
        clearBuffer();

        uint8_t scale;

        if (isHi)
            scale = hiScales[i];
        else
            scale = subScales[i];

        int16_t textWidth;
        int16_t textHeight = 7 * scale;

        if (isHi)
        {
            uint8_t length = strlen(message);

            textWidth = length * 6 * scale - scale;
        }
        else
        {
            uint8_t length = strlen(message);

            textWidth = length * 5 * scale - scale;
        }

        int16_t x = (OLED_WIDTH - textWidth) / 2;
        int16_t y = (OLED_HEIGHT - textHeight) / 2;

        if (isHi)
            drawHiText(message, x, y, scale);
        else
            drawSubscribeText(message, x, y, scale);

        updateDisplay();

        delay(500);
    }
}

// blink 

void blink(uint8_t smileAmount)
{
    const int16_t seq[] = {100, 60, 25, 5, 25, 60, 100};

    for (uint8_t i = 0; i < 7; i++)
    {
        showFace(seq[i], 0, 0, smileAmount);
        delay(35);
    }
}

// =====================================
// SETUP
// =====================================

void setup()
{
    Serial.begin(115200);

   // Wire.begin();
    Wire.begin(8,9);
    Wire.setClock(400000);

    delay(100);

    // Display ON
    sendCommand(0xAF);

    clearBuffer();

    showFace(100, 0, 0, 35);

    Serial.println("MOCHI is alive!");

    Serial.print("Display Error: ");
    Serial.println(updateDisplay());
}


// =====================================
// LOOP
// =====================================

void loop()
{
    // 1. Look straight
    showFace(100, 0, 0, 35);
    delay(1000);

    // 2. Look left
    showFace(100, -2, 0, 50);
    delay(600);

    // 3. Look right
    showFace(100, 2, 0, 50);
    delay(600);

    // 4. Look straight and smile
    showFace(100, 0, 0, 100);
    delay(900);

     // 5. Double blink
    blink(65);
    delay(150);
    blink(65);

    // 6. Small smile
    showFace(100, 0, 0, 20);
    delay(700);

    // 7. Show greeting
    showAnimatedText("Hiii!");
    delay(1000);

    // 8. Show Subscribe with a correctly drawn smile symbol
    showAnimatedText("SUBSCRIBE :)");
    delay(500);

    // 9. Return to MOCHI's face with a big smile
    showFace(100, 0, 0, 100);
    delay(2000);
}
