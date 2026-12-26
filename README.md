# Building-a-Custom-OLED-Framework-with-ESP32-S3-and-SH1106-My-Desk-Buddy-
A step-by-step project that brings up a 1.3-inch 128x64 SH1106 OLED (4-pin I2C module) using only the datasheet and Arduino's built-in Wire library. It starts with a single I2C command and ends with a small graphics engine and an animated robot face with glasses and eyelashes.


🖥️📽️ YouTube Tutorial Video Link: https://youtu.be/OUU_SRjm3ac

What you need

Part	Notes
ESP32-S3 SuperMini	An ESP32 DevKit also works, see the pin table below
1.3" 128x64 I2C OLED (4-pin, SH1106)	Pins are labeled on the board, check the order
Breadboard and jumper wires	
USB-C data cable	A charge-only cable will not work for uploading

Datasheets used

SH1106 controller datasheet, V2.2: https://ssd1306.readthedocs.io/en/1.5.0/_downloads/SH1106.pdf
Page numbers in this README ("p.") are the numbers printed on the pages.
1.3" OLED module datasheet: https://cdn.sparkfun.com/assets/2/6/8/9/7/1.3inch-SH1106-OLED_Datasheet.pdf
Section numbers ("§") come from its table of contents.

The module datasheet names the driver IC "SSD1106G" or "SSD1306" in a few places. These are typos; the controller is the SH1106.


Wiring

Use the labels printed on your module. The order of the four pins differs between modules, and swapping power and ground can destroy the display.


OLED pin	ESP32-S3 SuperMini	ESP32 DevKit V1
VCC / VDD	3V3	3V3
GND	GND	GND
SDA	GPIO 8	GPIO 21
SCL (SCK)	GPIO 9	GPIO 22

Power the OLED from 3.3 V. The controller supply is rated for 1.65 V to 3.5 V (p.35 of the controller datasheet), and the I2C pull-ups must follow the same supply (p.11 and p.48).


The sketches in steps 1 to 3 call Wire.begin() with default pins. On the S3 SuperMini, use Wire.begin(8, 9); (the final sketch already does). On a DevKit V1, Wire.begin(21, 22); is the default.


Arduino IDE settings for the ESP32-S3 SuperMini

Setting	Value
Board	ESP32S3 Dev Module
USB CDC On Boot	Enabled
USB Mode	Hardware CDC and JTAG
PSRAM	Disabled (not needed here)
Flash Size	4MB

If the board keeps connecting and disconnecting over USB: unplug it, hold the BOOT button, plug it in, wait about a second, release BOOT, then upload again. The blinking BAT LED is the battery charger LED and is unrelated to the code.


Repository layout

01_first_command/            one I2C message: Display ON + Entire Display ON
02_send_command_and_data/    sendCommand() and sendData()
03_page_and_column/          setPage(), setColumn(), first pixels
04_final_code/               framebuffer, graphics engine, animation

Each sketch folder has the same name as its .ino file, as the Arduino IDE requires.


Step 0: Find the OLED address

Upload an I2C scanner (for example the one from https://randomnerdtutorials.com/esp32-i2c-communication-arduino-ide/) and open the Serial Monitor at 115200 baud. The scanner tries every address from 1 to 126 and prints those that answer with an ACK.


Expected output: I2C device found at address 0x3C.


Datasheet: SH1106 p.13 lists the two reserved 7-bit slave addresses, 0111100 (0x3C) and 0111101 (0x3D). The last bit is set by the SA0 input, which the module datasheet describes as the D/C# pin (module §1.5). Many modules have a solder jumper to switch between them.


Step 1: Send the first command

Folder: 01_first_command
Datasheet: SH1106 p.13 and p.14 (I2C protocol, control byte, Fig. 7), p.21 (Entire Display ON), p.23 (Display ON/OFF), p.18 (reset defaults)


The I2C frame

Every message to the OLED looks like this:


S | 0x3C + W | ACK | control byte | ACK | byte 1 | ACK | byte 2 | ACK | ... | P

S is the START condition, P the STOP condition, and every byte is followed by an ACK from the OLED.


The control byte

The first byte after the address is the control byte. Bit 7 is Co and bit 6 is D/C#. The other six bits are zero.


Co	D/C#	Control byte	Meaning
0	0	0x00	All following bytes are commands
0	1	0x40	All following bytes are pixel data for the display RAM
1	0	0x80	One command byte, then another control byte
1	1	0xC0	One data byte, then another control byte

Co = 0 means "this is the last control byte; only data bytes follow".
D/C# = 0 means the byte is a command that the chip decodes. D/C# = 1 means the byte is stored in the display RAM.

(SH1106 p.13 to p.14, Fig. 7 and Note 1.)


The code, line by line

Code	What it does
#include <Wire.h>	Arduino's built-in I2C library (not an OLED library)
OLED_ADDR = 0x3C	The address found by the scanner
Wire.begin()	Starts I2C. On the S3 SuperMini use Wire.begin(8, 9)
delay(100)	Gives the OLED time to power up
Wire.beginTransmission(OLED_ADDR)	Starts building the message. Nothing is on the wire yet.
Wire.write(0x00)	Control byte: Co=0, D/C#=0, so every byte after it is a command
Wire.write(0xAF)	Command: Display ON (p.23)
Wire.write(0xA5)	Command: Entire Display ON (p.21), forces every pixel on
Wire.endTransmission()	Sends everything: START, address, bytes, ACKs, STOP. Returns 0 on success
Serial.println(err)	Prints the result. 0 means every byte was acknowledged

Why two commands?

0xAF turns the panel on. After power-up the display is off by default (p.23, p.18).
0xA5 forces all pixels on regardless of the RAM content, and the RAM is kept intact. Together they prove that I2C, the address, the control byte and the panel all work, before anything is drawn. The opposite command is 0xA4, which returns to normal display (showing the RAM).

Expected result: the whole screen lights up and the Serial Monitor prints err = 0.


Common mistakes

Writing binary as 010101001001. In C++ a leading zero means octal. Use 0b01010101 or 0x55.
Forgetting the control byte. The chip then treats your command as the control byte.
endTransmission(false). This skips the STOP. Use endTransmission().
Sending a command that is not in the command table (SH1106 p.30 and p.31). The datasheet warns that undefined commands can make the system malfunction.
Not power-cycling between experiments. The 4-pin module has no reset pin, so the previous state stays until you unplug the power.

Step 2: Wrap the pattern in functions

Folder: 02_send_command_and_data
Datasheet: SH1106 p.13 and p.14 (control byte), p.23 (Display OFF and sleep mode)


Step 1 repeats the same five lines for every command. The two functions below hide that pattern. The only difference between them is the control byte.


Function	Control byte	Meaning
sendCommand(cmd)	0x00	The next byte is a command
sendData(data)	0x40	The next byte is pixel data (8 vertical pixels)

Both return the value of endTransmission(), so the caller can check for errors.


The sketch turns the display on, waits one second, and turns it off. Display OFF (0xAE) puts the chip into sleep mode: the oscillator and DC-DC circuit stop, but the display RAM is kept and the microcontroller can still write to it (p.23).


sendData() is defined here but not used yet. It is used in step 3.


Expected result: the screen shows random-looking pixels for one second (the display RAM was never initialized), then goes dark. The Serial Monitor prints Command 1: 0 and Command 2: 0.


Step 3: Pages and columns

Folder: 03_page_and_column
Datasheet: SH1106 p.14 to p.16 (display RAM, Fig. 8), p.15 (column pointer), p.19 (column address commands), p.23 (page address command); module §1.3 and §4.4.2


How the display memory is organized

The RAM has 8 pages, each a horizontal strip 8 pixels tall (page 3 = rows 24 to 31).
Each page has 132 columns (0 to 131).
One data byte = one column of one page = 8 vertical pixels. In this setup bit 0 (D0) is the top pixel and bit 7 (D7) is the bottom one, so 0xFF lights all eight.
After each data byte, the column address moves to the next column automatically (p.15).

Choosing the position

Function	Command(s)	Example
setPage(page)	0xB0 | page	setPage(3) sends 0xB3
setColumn(col)	low nibble: col & 0x0F, then high nibble: 0x10 | (col >> 4)	column 37 = 0x25, so it sends 0x05 then 0x12

The column number does not fit in one command, so it is split into two (p.19).


The 2-pixel offset

The controller has 132 columns but the panel shows only 128. The module datasheet (§1.3) connects the panel to segments 2 to 129, and its example code starts writing at column 0x02 (§4.4.2). So:


Visible columns: 2 to 129
Screen x = column - 2 (column 37 appears at x = 35)
Columns 0, 1, 130 and 131 are not visible

The final sketch handles this with OLED_OFFSET 2. If you use SSD1306 code on this display, the image shifts by two pixels and shows noise at the edge.


The code

The sketch turns the display on, selects page 3 and column 37, and writes 0xFF. That draws a vertical line 8 pixels tall.


Expected result: an 8-pixel vertical line in the third page, at column 37. The Serial Monitor prints three lines ending in 0.


Optional: make the line easy to see

This sketch does not clear the display RAM, so the random start-up pixels can hide the line. Clear the RAM before turning the display on (the module datasheet §4.2.1 uses the order: initialization, clear screen, display ON). This helper is not part of the original sketch:


// Write zeros to all 8 pages (132 columns each)
void clearDisplay()
{
    for (uint8_t page = 0; page < 8; page++)
    {
        setPage(page);
        setColumn(0);

        for (uint8_t col = 0; col < 132; col++)
            sendData(0x00);
    }
}

Call clearDisplay(); in setup() before sendCommand(0xAF);.


Things to try

Write 0x01, 0x80, 0x0F and 0xF0 and see which pixels light up.
Write 0xFF at columns 0, 1, 2, 129, 130 and 131. Which ones are visible?
Send several data bytes in a row without changing the column. Where do they land?

Step 4: The framebuffer and the Mochi face

Folder: 04_mochi_face
Datasheet: SH1106 p.14 to p.16 (RAM and Fig. 8), p.43 (I2C timing, 400 kHz maximum); module §1.3 and §4.2.1


The idea

Sending one byte per I2C message is slow and clumsy, so the sketch keeps a copy of the screen in the microcontroller's memory and draws into that copy.


Clear the framebuffer.
Draw shapes into it.
Send the whole frame to the display, page by page.

Framebuffer and drawPixel

uint8_t framebuffer[8][128] has the same layout as the display RAM: 8 pages of 128 columns, one byte per column.


drawPixel(x, y, color) finds the right bit:


page = y / 8        // which page (strip of 8 rows)
bit  = y % 8        // which bit inside the byte (0 = top)
mask = 1 << bit

Set a pixel with |= mask and clear it with &= ~mask. The other seven bits stay untouched. Coordinates outside the screen are ignored, which protects the memory.


updateDisplay

For each of the 8 pages: setPage(page), then setColumn(OLED_OFFSET) (column 2), then 128 data bytes sent in chunks of 16. Each chunk is one I2C message with control byte 0x40 followed by 16 bytes. Chunking keeps every message small enough for the Wire library's internal buffer, and the control byte counts toward that buffer. The column pointer advances by itself, so the chunks line up one after another.


Speed estimate (measure it yourself with micros()): every byte takes 9 clock cycles (8 bits plus the ACK), and a full frame is roughly 1,100 bytes including addresses, control bytes and commands. At 400 kHz (Wire.setClock(400000), the maximum allowed by p.43) that is about 28 ms. At the default 100 kHz it is about 110 ms.


The graphics engine

Function	How it works
drawLine	Bresenham's algorithm: integer-only, one pixel per step
drawRing	Checks every pixel in a square around the center and keeps those whose distance squared (x*x + y*y) is between the inner and outer radius
fillCircle	Same distance test, filled
fillEllipse	The ellipse equation x²/rx² + y²/ry² <= 1, multiplied out so it uses integers only
drawTiltedRing	Rotates each point with sin and cos, then tests it against two ellipses
drawBridge	A quadratic Bezier curve (24 steps) for the bridge between the glasses, drawn twice with a one-pixel offset to make it thicker
drawEyeLash	Finds a point on the upper edge of the eye from an angle, then draws a line outward
drawSmile	Two parabolas; the amount parameter changes how thick the smile is
drawBlush	A filled ellipse where only every other pixel is lit (a checkerboard), which looks gray on a one-color display

Eyes and animation

drawEye(cx, cy, open, gazeX, gazeY): open goes from 0 to 100 and sets the eye height. The pupil moves with gazeX and gazeY and is only drawn when open >= 45.
blink() plays open values 100, 60, 25, 5, 25, 60, 100. The double blink in loop() is two blink() calls.
showFace() clears the buffer, draws the face and updates the display.
loop() plays a script: look straight, left, right, smile, double blink, small smile, "Hiii!", "SUBSCRIBE :)", and back to the face.

Fonts

Each character is a list of bytes, and each byte is one column with bit 0 at the top. This is the same orientation as the display RAM (Fig. 8). drawHiChar and drawSubscribeChar read the bits and draw scale x scale blocks, and showAnimatedText changes the scale from frame to frame for a pulsing effect. Only the characters used in the demo are defined.


Expected result: an animated robot face with round glasses, eyelashes, blush and a bow, which blinks twice and then shows the greeting text.


Known limitations and next steps

The sketch relies on the controller's power-on defaults and has no full initialization sequence. It works on the tested hardware (ESP32-S3 SuperMini and a 1.3" module). A complete init sequence is described in the module datasheet §4.4.2 and in SH1106 p.32. It would also let you change contrast (p.20), flip the image (p.21 and p.24) or invert the colors (p.21).
In setup(), Display ON (0xAF) is sent before the buffer is cleared and drawn, which can flash random pixels at start-up. The module datasheet §4.2.1 clears the RAM first.
setup() updates the display twice, because showFace() already calls updateDisplay().
The animation uses delay(), which blocks everything else. A non-blocking millis() state machine is the next improvement.
Planned additions: a buzzer, a touch sensor and battery power with a switch.

License


