// File: obs_ble_client.ino

#include <Arduino.h>
#include <BLE.h>

#include <Adafruit_GFX.h>
#include <Adafruit_NeoMatrix.h>
#include <Adafruit_NeoPixel.h>
#include <font.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "config.h"

// Max is 255, 32 is a conservative value to not overload
// a USB power supply (500mA) for 12x12 pixels.
// #define BRIGHTNESS 255

 Mode mode = DISTANCE;


// 'obs', 32x8px
const unsigned char epd_bitmap_obs[] PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x01, 0xe3, 0xc3, 0x80, 0x43, 0x32, 0x24, 0x04, 0x42, 0x12, 0x24, 0x04,
    0x7a, 0x13, 0xc3, 0x3c, 0x42, 0x12, 0x20, 0x84, 0x43, 0x32, 0x20, 0x84, 0x01, 0xe3, 0xc7, 0x00};

// 'obs_scroller', 300x8px
const unsigned char epd_bitmap_obs_scroller[] PROGMEM = {
    0x1c, 0x00, 0x00, 0x3c, 0xa0, 0x03, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x01, 0x14, 0x00, 0x01, 0x00,
    0x10, 0x08, 0x00, 0x40, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3e, 0x02,
    0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x22, 0x00, 0x00, 0x22, 0x20, 0x04, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x04, 0x00, 0x01, 0x00, 0x10, 0x08, 0x00, 0x40, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x20, 0x02, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x22, 0xb1, 0xcf, 0x3c,
    0xa4, 0xe3, 0x8e, 0x78, 0xf3, 0x96, 0x00, 0x01, 0x15, 0x8e, 0x59, 0x63, 0x91, 0xcb, 0x1e, 0xe7,
    0x3c, 0x69, 0xed, 0x1c, 0x79, 0xe8, 0xbc, 0x78, 0x1c, 0xd0, 0x38, 0x72, 0xcb, 0x2c, 0x71, 0xa0,
    0x00, 0x00, 0x22, 0xca, 0x28, 0xa2, 0xa9, 0x10, 0x51, 0x45, 0x04, 0x59, 0x07, 0xc1, 0x16, 0x51,
    0x65, 0x94, 0x50, 0x2c, 0xa0, 0x40, 0xa2, 0x9a, 0x0a, 0xa2, 0x82, 0x08, 0xa2, 0x88, 0x02, 0xa8,
    0x20, 0x0b, 0x2c, 0xb2, 0x0a, 0x60, 0x00, 0x00, 0x22, 0x8b, 0xe8, 0xa2, 0xb1, 0xf0, 0x5f, 0x44,
    0xe4, 0x50, 0x00, 0x01, 0x14, 0x5f, 0x41, 0x14, 0x51, 0xe8, 0x9c, 0x47, 0xa2, 0x89, 0xca, 0xbe,
    0x71, 0xc8, 0xa2, 0x88, 0x1e, 0xa8, 0x20, 0x7a, 0x28, 0x20, 0x7a, 0x20, 0x00, 0x00, 0x22, 0xf2,
    0x08, 0xa2, 0xa9, 0x04, 0x50, 0x44, 0x14, 0x50, 0x00, 0x01, 0x14, 0x50, 0x41, 0x14, 0x52, 0x28,
    0x82, 0x48, 0xa2, 0x88, 0x28, 0xa0, 0x08, 0x28, 0xa2, 0x78, 0x22, 0x88, 0x20, 0x8a, 0x28, 0x20,
    0x8a, 0x20, 0x00, 0x00, 0x1c, 0x81, 0xe8, 0xbc, 0xa4, 0xf3, 0x8f, 0x45, 0xe3, 0x90, 0x00, 0x00,
    0xe7, 0x8f, 0x41, 0x13, 0x89, 0xef, 0x3c, 0x27, 0xa2, 0x7b, 0xc8, 0x9e, 0xf3, 0xc7, 0xa2, 0x08,
    0x1e, 0x88, 0x20, 0x7a, 0x28, 0x20, 0x79, 0xe0, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

// When we setup the NeoPixel library, we tell it how many pixels, and which pin to use to send signals.
// Note that for older NeoPixel strips you might need to change the third parameter--see the strandtest
// example for more information on possible values.
Adafruit_NeoMatrix *matrix = new Adafruit_NeoMatrix(mw, mh, PIN,
                                                    HORIZONTAL_START + VERTICAL_START +
                                                        NEO_MATRIX_COLUMNS + NEO_MATRIX_ZIGZAG,
                                                    NEO_GRB + NEO_KHZ800);

// ==== Globals for OBS data ====
// Handlebar offsets (cm), reported as two uint16: left, then right
volatile uint16_t g_offsetLeftCm = 0;
volatile uint16_t g_offsetRightCm = 0;

// If you also want raw values:
volatile uint16_t g_leftDistCm = 0xFFFF;
volatile uint16_t g_rightDistCm = 0xFFFF;
volatile uint16_t g_leftDistanceMedian = 0xFFFF;
volatile unsigned long last_millis = 0x00;

#ifdef RAINBOW
volatile bool rainbow = 1;
#else
volatile bool rainbow = 0;
#endif

// BLE globals
static BTAddress serverAddress;
static volatile bool haveServerAddress = false;
static volatile bool doConnect = false;
static volatile bool connected = false;
static bool display_on = true;
static bool scrolling = false;
static BLEClient client;
static BLERemoteCharacteristic sensorDistChar;
static BLERemoteCharacteristic offsetChar;

volatile uint8_t brightness = 32;

// FreeRTOS task handle for BLE operations
static TaskHandle_t bleTaskHandle = nullptr;

// ===== Helper: parse little-endian uint16/uint32 =====
static uint16_t readLE16(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t readLE32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static inline uint16_t median3(uint16_t a, uint16_t b, uint16_t c)
{
    uint16_t maxab = (a > b) ? a : b;
    uint16_t minab = (a < b) ? a : b;
    uint16_t min_of_max = (maxab < c) ? maxab : c;
    return (min_of_max > minab) ? min_of_max : minab;
}

// ===== Notification callback for Sensor Distance =====
// Payload: time uint32, left uint16, right uint16 (total 8 bytes)
// vibecoded
static void sensorDistanceNotifyCallback(
    BLERemoteCharacteristic characteristic,
    const uint8_t *pData,
    size_t length,
    BLESubscription kind)
{
    static uint8_t current = 0;
    static uint16_t last[3];

    if (length < 8)
    {
        // Unexpected size; ignore
        return;
    }

    uint32_t timeMs = readLE32(pData); // not stored, but available
    uint16_t leftCm = readLE16(pData + 4);
    uint16_t rightCm = readLE16(pData + 6);

    // Store raw values
    g_leftDistCm = leftCm;
    g_rightDistCm = rightCm;
    current++;
    last[current % 3] = leftCm;

    g_leftDistanceMedian = median3(last[0], last[1], last[2]);
    last_millis = millis();
}

// ===== Scan callback: find a device advertising the OBS service =====
// vibecoded
static void onOBSDeviceFound(BLEAdvertisedDevice advertisedDevice)
{
    // Check if this device advertises our OBS service UUID
    if (advertisedDevice.haveServiceUUID() &&
        advertisedDevice.isAdvertisingService(OBS_SERVICE_UUID))
    {

        Serial.print("Found OBS device: ");
        Serial.println(advertisedDevice.getAddress().toString().c_str());

        // Only remember the address here; connecting from inside the scan
        // callback would block the BLE stack task.
        serverAddress = advertisedDevice.getAddress();
        haveServerAddress = true;
        doConnect = true;

        // Stop scanning once we found our device
        BLE.getScan().stop();
    }
}

static void startScan(uint32_t durationMs)
{
    BLEScan scan = BLE.getScan();
    scan.onResult(onOBSDeviceFound);
    // Intervals are in ms (formerly 1349 / 449 in 0.625 ms units)
    scan.setInterval(843);
    scan.setWindow(281);
    scan.setActiveScan(true); // active scan to get more info
    scan.start(durationMs);
}

// ===== Connect and set up remote characteristics, read Offset, enable notify =====
// vibecoded
bool connectToServer()
{
    Serial.print("Connecting to OBS device at ");
    Serial.println(serverAddress.toString().c_str());

    client = BLE.createClient();
    if (!client)
    {
        Serial.println("Failed to create client.");
        return false;
    }

    if (!client.connect(serverAddress))
    {
        Serial.println("Failed to connect.");
        return false;
    }

    Serial.println("Connected to server.");

    if (!client.discoverServices())
    {
        Serial.println("Failed to discover services.");
        client.disconnect();
        return false;
    }

    // Get the OBS service
    BLERemoteService service = client.getService(OBS_SERVICE_UUID);
    if (!service)
    {
        Serial.println("Failed to find OBS service.");
        client.disconnect();
        return false;
    }

    // Get characteristics
    sensorDistChar = service.getCharacteristic(OBS_SENSOR_DIST_UUID);
    offsetChar = service.getCharacteristic(OBS_OFFSET_UUID);

    if (!sensorDistChar || !offsetChar)
    {
        Serial.println("Failed to find required characteristics.");
        client.disconnect();
        return false;
    }

    // --- Read Offset (2 x uint16: left, right) ---
    if (offsetChar.canRead())
    {
        String value = offsetChar.readValue();
        if (value.length() >= 4)
        {
            const uint8_t *data = (const uint8_t *)value.c_str();
            uint16_t leftOffset = readLE16(data + 0);
            uint16_t rightOffset = readLE16(data + 2);

            g_offsetLeftCm = leftOffset;
            g_offsetRightCm = rightOffset;

            Serial.printf("Offset read: left=%u cm, right=%u cm\n",
                          g_offsetLeftCm, g_offsetRightCm);
        }
        else
        {
            Serial.println("Offset characteristic too short.");
        }
    }
    else
    {
        Serial.println("Offset characteristic not readable.");
    }

    // --- Enable notifications for Sensor Distance ---
    if (sensorDistChar.canNotify())
    {
        if (sensorDistChar.subscribe(BLESubscription::Notify, sensorDistanceNotifyCallback))
        {
            Serial.println("Registered for Sensor Distance notifications.");
        }
        else
        {
            Serial.println("Failed to subscribe to Sensor Distance notifications.");
        }
    }
    else
    {
        Serial.println("Sensor Distance characteristic cannot notify.");
    }

    return true;
}

void initReconnect()
{
    connected = false;
    doConnect = false;

    startScan(1000); // scan for 1 second
    last_millis = millis();
}

// ===== FreeRTOS BLE Task =====
// Handles BLE scanning, connection, and reconnection in the background
// vibecoded
void bleTask(void *pvParameters)
{
    // Initialize BLE
    BTStatus initStatus = BLE.begin("ESP32_OBS_Client");
    if (!initStatus)
    {
        Serial.printf("BLE init failed (%s)\n", initStatus.toString());
        vTaskDelete(nullptr);
        return;
    }

    // Start initial scan
    startScan(5000);

    Serial.println("BLE Task: Scanning for OBS device...");

    while (true)
    {
        // If we discovered a server and need to connect
        if (doConnect && !connected && haveServerAddress)
        {
            if (connectToServer())
            {
                Serial.println("BLE Task: Connected to OBS server.");
                connected = true;
            }
            else
            {
                Serial.println("BLE Task: Connection failed; restarting scan.");
                connected = false;
                doConnect = false;
                startScan(5000);
            }
        }

        // Check for connection timeout and reconnect
        if ((millis() - last_millis) > 5000)
        {
            Serial.println("BLE Task: Connection timeout, reconnecting...");
            initReconnect();
        }

        // Yield to other tasks
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

// ===== Arduino setup() =====
// partly vibecoded
void setup()
{
    Serial.begin(115200);
    matrix->begin();
    matrix->setTextWrap(false);
    matrix->setBrightness(brightness);
    // Test full bright of all LEDs. If brightness is too high
    // for your current limit (i.e. USB), decrease it.
    matrix->clear();
    matrix->setFont(&font7pxvar);

    matrix->print(version);
    rainbowify(matrix);
    matrix->show();

    // Configure GPIO pins as inputs with internal pull-ups enabled
    pinMode(15, INPUT_PULLDOWN);
    pinMode(2, INPUT_PULLDOWN);
    pinMode(4, INPUT_PULLDOWN);

    Serial.println("Starting ESP32 OBS BLE client...");

    // Create BLE task on core 0 (core 1 is used by Arduino loop)
    /*xTaskCreatePinnedToCore(
        bleTask,           // Task function
        "BLE_Task",        // Task name
        4096,              // Stack size (bytes)
        nullptr,           // Task parameters
        1,                 // Priority (1 = low)
        &bleTaskHandle,    // Task handle
        0                  // Core ID (0 = PRO core, 1 = APP core)
    );*/
    delay(2000);

    if (digitalRead(4))
    {
        rainbow = !rainbow;
    }
    if (digitalRead(2))
    {
        mode = TEXT;
    }
    
    if (mode == DISTANCE){
        xTaskCreatePinnedToCore(
            bleTask,           // Task function
            "BLE_Task",        // Task name
            4096,              // Stack size (bytes)
            nullptr,           // Task parameters
            1,                 // Priority (1 = low)
            &bleTaskHandle,    // Task handle
            0                  // Core ID (0 = PRO core, 1 = APP core)
        );
    }
}

void setColorByDistance(uint16_t dist)
{
    if ((g_leftDistCm > 600))
    {
        matrix->setTextColor(matrix->Color(160, 160, 160));
    }
    else if (dist < 100)
    {
        matrix->setTextColor(matrix->Color(255, 0, 0));
    }
    else if (dist < 150)
    {
        matrix->setTextColor(matrix->Color(255, 255, 0));
    }
    else
    {
        matrix->setTextColor(matrix->Color(0, 128, 0));
    }
}

void reactToKeys()
{
    static bool k15press, k2press, k4press;
    int pin15State = digitalRead(15);
    int pin2State = digitalRead(2);
    int pin4State = digitalRead(4);

    if (k15press)
    {
        matrix->drawPixel(27, 0, matrix->Color(0, 255, 0));
        matrix->drawPixel(26, 0, matrix->Color(0, 255, 0));
    }
    if (k2press)
    {
        matrix->drawPixel(25, 0, matrix->Color(0, 0, 255));
        matrix->drawPixel(24, 0, matrix->Color(0, 0, 255));
    }
    if (k4press)
    {
        matrix->drawPixel(23, 0, matrix->Color(125, 125, 125));
        matrix->drawPixel(22, 0, matrix->Color(125, 125, 125));
    }
    static long int last_keypress;
    if (millis() - last_keypress < 250)
    {
        return;
    }

    if (pin15State)
    {
        brightness = max(brightness / 2, 1);
        k15press = true;
        last_keypress = millis();
    }
    else
    {
        k15press = false;
    }
    if (pin2State)
    {
        brightness = min(brightness * 2, 255);
        k2press = true;
        last_keypress = millis();
    }
    else
    {
        k2press = false;
    }
    if (pin4State)
    {
        k4press = true;
        last_keypress = millis();
        if (connected)
        {
            display_on = !display_on;
        }
        if (!connected)
        {
            scrolling = !scrolling;
        }
    }
    else
    {
        k4press = false;
    }
    matrix->setBrightness(brightness);
}

std::string UTF8toISO8859_1(const char *in)
{
    std::string out;
    if (in == NULL)
        return out;

    unsigned int codepoint;
    while (*in != 0)
    {
        unsigned char ch = static_cast<unsigned char>(*in);
        if (ch <= 0x7f)
            codepoint = ch;
        else if (ch <= 0xbf)
            codepoint = (codepoint << 6) | (ch & 0x3f);
        else if (ch <= 0xdf)
            codepoint = ch & 0x1f;
        else if (ch <= 0xef)
            codepoint = ch & 0x0f;
        else
            codepoint = ch & 0x07;
        ++in;
        if (((*in & 0xc0) != 0x80) && (codepoint <= 0x10ffff))
        {
            if (codepoint <= 255)
            {
                out.append(1, static_cast<char>(codepoint));
            }
            else
            {
                // do whatever you want for out-of-bounds characters
            }
        }
    }
    return out;
}

void scrolltext(const std::string &text)
{
    // Calculate pixel length: 5 pixels per character is a reasonable estimate
    // for most fixed-width fonts, or use getTextBounds for accurate measurement
    int16_t x1, y1;
    uint16_t w, h;
    matrix->getTextBounds(text.c_str(), 0, 0, &x1, &y1, &w, &h);
    uint16_t pixellength = (w > 0) ? w : text.length() * 5;

    // Calculate shift based on time for smooth scrolling
    uint16_t totalScroll = pixellength + mw; // scroll fully off and back on
    uint16_t shift = (millis() / 50) % totalScroll;

    matrix->setCursor(mw - shift, 6);
    matrix->print(UTF8toISO8859_1(text.c_str()).c_str());
}

void slogan_loop()
{
    scrolltext("1.50 Überholabstand innerorts einhalten!                 441 sind 441 zuviel!                  #StopKillingCyclists                   Mehr Sicherheit jetzt!                   Tempo 30 innerorts jetzt!                   Sichere Schulwege jetzt!                    Sicher sind Wege, auf denen auch dein Kind fahren darf!                 2.00m Überholabstand Außerorts einhalten!                 Wir wollen auch nur Pendeln!                    Wer hupt hat nicht nachgedacht!                   Warum hört der Fahrradweg einfach hier auf?                  Auf sicheren Wegen muss niemand Angst haben.                  Parke nicht auf unseren Wegen.                 Wer radelt lebt gesünder.               Ohne das viele Blech ist die Stadt viel schöner.               Wenn du hinter einem Fahrrad fährst, musst du wenigstens kein Abgas atmen.                  Wo nicht geparkt wird, da ist Platz zum Leben.                ");
    rainbowify(matrix);
}

void distance_display_loop()
{
    static unsigned long lastPrint = 0;
    int dist = max(g_leftDistanceMedian - g_offsetLeftCm, 0);
    char display[16] = {0};

    if (connected)
    {
        if (dist == 0)
        {
            sprintf(display, "xxxxx", dist);
        }
        else
        {
            sprintf(display, "%3dcm", dist);
        }
    }
    else
    {
        if (!scrolling)
            matrix->drawBitmap(0, 0, epd_bitmap_obs, 32, 8, matrix->Color(0, 0, 255));

        if (scrolling)
            matrix->drawBitmap(scrolling * (32 - (millis() / 30) % 332), 0, epd_bitmap_obs_scroller, 300, 8, matrix->Color(0, 0, 255));
    }

    if (connected)
    {
        if ((g_leftDistCm > 600))
        {
            sprintf(display, "---cm", dist);
        }
        setColorByDistance(dist);
        matrix->print(display);
    }

    matrix->show();

    unsigned long now = millis();
    if (now - lastPrint > 2000)
    {
        lastPrint = now;
        Serial.printf("Offsets L/R: %u / %u cm, latest distance: %d cm(L=%u, R=%u)\n",
                      g_offsetLeftCm, g_offsetRightCm,
                      dist, g_leftDistCm, g_rightDistCm);
    }

    // Small delay to prevent watchdog issues and allow other tasks to run
    delay(10);
}

// ===== Arduino loop() =====
// Display and UI only - BLE handled by separate FreeRTOS task
void loop()
{
    reactToKeys();
    matrix->fillScreen(0);
    matrix->setCursor(1, 7);
    if (mode == TEXT) {
        slogan_loop();
    } else if (mode == DISTANCE) {
        distance_display_loop();
    }

    matrix->show();
}

void rainbowify(Adafruit_NeoMatrix *matrix)
{
    if (rainbow)
    {
        for (uint16_t i = 0; i < 256; i++)
        {
            if (matrix->getPixelColor(i) > 0)
            {
                matrix->setPixelColor(i, matrix->ColorHSV((uint16_t)256 * (i - (millis() / 20)), 255, brightness));
            }
        }
    }
}
