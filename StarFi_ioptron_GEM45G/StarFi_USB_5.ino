
/*
 * ============================================================
 * STARFI V3 - ESP8266 / iOptron GEM45G
 * ============================================================
 *
 * USB UART       : 115200 bauds
 * Mount UART     : 9600 bauds (configurable)
 * WiFi TCP       : 10.10.100.254:8899
 *
 * ESP8266 Wemos D1 Mini R2
 *
 * USB:
 *   RX = GPIO3 (D0? No: UART0 RX)
 *   TX = GPIO1 (UART0 TX)
 *
 * Mount UART - SoftwareSerial:
 *   RX = D6 / GPIO12
 *   TX = D7 / GPIO13
 *
 * FEATURES:
 *   - USB and WiFi simultaneous connections
 *   - Independent circular buffers
 *   - Source arbitration
 *   - Mount responses forwarded to USB and WiFi
 *   - TCP NoDelay
 *   - Partial TCP write management
 *   - Buffer overflow counters
 *   - No debug messages on USB data channel
 *
 * IMPORTANT:
 *   Only one control application should issue commands
 *   at a time. Both interfaces can remain connected.
 *
 * ============================================================
 */

#include <ESP8266WiFi.h>
#include <SoftwareSerial.h>

// ============================================================
// CONFIGURATION
// ============================================================

#define USB_BAUD          115200
#define MOUNT_BAUD        9600
#define TCP_PORT          8899

#define MOUNT_RX_PIN      D6
#define MOUNT_TX_PIN      D7

#define BUFFER_SIZE       2048

#define USB_READ_LIMIT    128
#define WIFI_READ_LIMIT   128
#define MOUNT_WRITE_LIMIT 48
#define TCP_WRITE_LIMIT   256

// Source lock duration
#define SOURCE_HOLD_MS    700

// WiFi configuration
const char *ssid = "StarFi";

IPAddress localIP(10, 10, 100, 254);
IPAddress gateway(10, 10, 100, 254);
IPAddress subnet(255, 255, 255, 0);

// ============================================================
// OBJECTS
// ============================================================

SoftwareSerial mountSerial(
    MOUNT_RX_PIN,
    MOUNT_TX_PIN
);

WiFiServer server(TCP_PORT);
WiFiClient wifiClient;

// ============================================================
// RING BUFFER
// ============================================================

struct RingBuffer
{
    uint8_t data[BUFFER_SIZE];

    uint16_t head = 0;
    uint16_t tail = 0;
};

RingBuffer usbToMount;
RingBuffer wifiToMount;

RingBuffer mountToUsb;
RingBuffer mountToWifi;

// ============================================================
// STATISTICS
// ============================================================

uint32_t usbRxCount = 0;
uint32_t wifiRxCount = 0;

uint32_t mountRxCount = 0;

uint32_t usbTxCount = 0;
uint32_t wifiTxCount = 0;
uint32_t mountTxCount = 0;

uint32_t usbOverflow = 0;
uint32_t wifiOverflow = 0;

uint32_t mountUsbOverflow = 0;
uint32_t mountWifiOverflow = 0;

// ============================================================
// SOURCE MANAGEMENT
// ============================================================

enum Source
{
    SOURCE_NONE,
    SOURCE_USB,
    SOURCE_WIFI
};

Source activeSource = SOURCE_NONE;

unsigned long lastOwnerActivity = 0;

// ============================================================
// LED
// ============================================================

#define LED_PIN LED_BUILTIN

unsigned long lastLedUpdate = 0;
bool ledState = false;

// ============================================================
// BUFFER FUNCTIONS
// ============================================================

bool bufferPush(RingBuffer &b, uint8_t c)
{
    uint16_t next = (b.head + 1) % BUFFER_SIZE;

    if (next == b.tail)
        return false;

    b.data[b.head] = c;
    b.head = next;

    return true;
}

// ------------------------------------------------------------

bool bufferPop(RingBuffer &b, uint8_t &c)
{
    if (b.head == b.tail)
        return false;

    c = b.data[b.tail];

    b.tail = (b.tail + 1) % BUFFER_SIZE;

    return true;
}

// ------------------------------------------------------------

uint16_t bufferCount(RingBuffer &b)
{
    if (b.head >= b.tail)
        return b.head - b.tail;

    return BUFFER_SIZE - b.tail + b.head;
}

// ------------------------------------------------------------

bool bufferAvailable(RingBuffer &b)
{
    return b.head != b.tail;
}

// ------------------------------------------------------------

void bufferClear(RingBuffer &b)
{
    b.head = 0;
    b.tail = 0;
}

// ------------------------------------------------------------

size_t bufferPeek(
    RingBuffer &b,
    uint8_t *dst,
    size_t maxSize
)
{
    size_t count = 0;

    uint16_t pos = b.tail;

    while (
        pos != b.head &&
        count < maxSize
    )
    {
        dst[count++] = b.data[pos];

        pos = (pos + 1) % BUFFER_SIZE;
    }

    return count;
}

// ------------------------------------------------------------

void bufferDiscard(
    RingBuffer &b,
    size_t count
)
{
    while (
        count > 0 &&
        b.tail != b.head
    )
    {
        b.tail = (b.tail + 1) % BUFFER_SIZE;

        count--;
    }
}

// ============================================================
// WIFI INITIALIZATION
// ============================================================

void setupWiFi()
{
    WiFi.persistent(false);

    WiFi.mode(WIFI_AP);

    WiFi.setSleepMode(WIFI_NONE_SLEEP);

    WiFi.softAPConfig(
        localIP,
        gateway,
        subnet
    );

    WiFi.softAP(
        ssid,
        nullptr,
        6,
        false,
        1
    );

    server.begin();

    server.setNoDelay(true);
}

// ============================================================
// SETUP
// ============================================================

void setup()
{
    pinMode(LED_PIN, OUTPUT);

    digitalWrite(LED_PIN, HIGH);

    // USB data interface
    Serial.begin(USB_BAUD);

    // Mount UART
    mountSerial.begin(MOUNT_BAUD);

    setupWiFi();

    digitalWrite(LED_PIN, LOW);
}

// ============================================================
// WIFI CONNECTION MANAGEMENT
// ============================================================

void checkWiFiConnection()
{
    if (wifiClient && !wifiClient.connected())
    {
        wifiClient.stop();

        // Remove pending data belonging to old client
        bufferClear(wifiToMount);
        bufferClear(mountToWifi);
    }

    if (!wifiClient || !wifiClient.connected())
    {
        WiFiClient newClient = server.available();

        if (newClient)
        {
            wifiClient = newClient;

            wifiClient.setNoDelay(true);
        }
    }
}

// ============================================================
// USB INPUT
// ============================================================

void readUSB()
{
    uint16_t processed = 0;

    while (
        Serial.available() &&
        processed < USB_READ_LIMIT
    )
    {
        int value = Serial.read();

        if (value < 0)
            break;

        if (bufferPush(
            usbToMount,
            (uint8_t)value
        ))
        {
            usbRxCount++;

            if (activeSource == SOURCE_USB)
                lastOwnerActivity = millis();
        }
        else
        {
            usbOverflow++;
            break;
        }

        processed++;
    }
}

// ============================================================
// WIFI INPUT
// ============================================================

void readWiFi()
{
    if (!wifiClient || !wifiClient.connected())
        return;

    uint16_t processed = 0;

    while (
        wifiClient.available() &&
        processed < WIFI_READ_LIMIT
    )
    {
        int value = wifiClient.read();

        if (value < 0)
            break;

        if (bufferPush(
            wifiToMount,
            (uint8_t)value
        ))
        {
            wifiRxCount++;

            if (activeSource == SOURCE_WIFI)
                lastOwnerActivity = millis();
        }
        else
        {
            wifiOverflow++;
            break;
        }

        processed++;
    }
}

// ============================================================
// SOURCE ARBITRATION
// ============================================================

void selectActiveSource()
{
    unsigned long now = millis();

    // Release current source after inactivity
    if (activeSource == SOURCE_USB)
    {
        if (
            !bufferAvailable(usbToMount) &&
            now - lastOwnerActivity > SOURCE_HOLD_MS
        )
        {
            activeSource = SOURCE_NONE;
        }
    }

    if (activeSource == SOURCE_WIFI)
    {
        if (
            !bufferAvailable(wifiToMount) &&
            now - lastOwnerActivity > SOURCE_HOLD_MS
        )
        {
            activeSource = SOURCE_NONE;
        }
    }

    // Select a new source
    if (activeSource == SOURCE_NONE)
    {
        if (bufferAvailable(wifiToMount))
        {
            activeSource = SOURCE_WIFI;
            lastOwnerActivity = now;
        }
        else if (bufferAvailable(usbToMount))
        {
            activeSource = SOURCE_USB;
            lastOwnerActivity = now;
        }
    }
}

// ============================================================
// SEND COMMANDS TO MOUNT
// ============================================================

void sendToMount()
{
    uint8_t c;

    uint16_t processed = 0;

    if (activeSource == SOURCE_USB)
    {
        while (
            processed < MOUNT_WRITE_LIMIT &&
            bufferPop(usbToMount, c)
        )
        {
            mountSerial.write(c);

            mountTxCount++;

            processed++;
        }
    }

    else if (activeSource == SOURCE_WIFI)
    {
        while (
            processed < MOUNT_WRITE_LIMIT &&
            bufferPop(wifiToMount, c)
        )
        {
            mountSerial.write(c);

            mountTxCount++;

            processed++;
        }
    }

    if (processed > 0)
        yield();
}

// ============================================================
// READ MOUNT
// ============================================================

void readMount()
{
    uint16_t processed = 0;

    while (
        mountSerial.available() &&
        processed < 256
    )
    {
        int value = mountSerial.read();

        if (value < 0)
            break;

        uint8_t c = (uint8_t)value;

        mountRxCount++;

        // Always forward mount responses to USB
        if (!bufferPush(mountToUsb, c))
            mountUsbOverflow++;

        // Forward responses to WiFi when connected
        if (
            wifiClient &&
            wifiClient.connected()
        )
        {
            if (!bufferPush(mountToWifi, c))
                mountWifiOverflow++;
        }

        processed++;
    }
}

// ============================================================
// MOUNT -> USB
// ============================================================

void sendMountToUSB()
{
    if (!bufferAvailable(mountToUsb))
        return;

    int available = Serial.availableForWrite();

    if (available <= 0)
        return;

    uint8_t packet[TCP_WRITE_LIMIT];

    size_t count = bufferPeek(
        mountToUsb,
        packet,
        min(
            (size_t)available,
            (size_t)TCP_WRITE_LIMIT
        )
    );

    if (count == 0)
        return;

    size_t written = Serial.write(
        packet,
        count
    );

    bufferDiscard(
        mountToUsb,
        written
    );

    usbTxCount += written;
}

// ============================================================
// MOUNT -> WIFI
// ============================================================

void sendMountToWiFi()
{
    if (
        !wifiClient ||
        !wifiClient.connected()
    )
        return;

    if (!bufferAvailable(mountToWifi))
        return;

    int available = wifiClient.availableForWrite();

    if (available <= 0)
        return;

    uint8_t packet[TCP_WRITE_LIMIT];

    size_t count = bufferPeek(
        mountToWifi,
        packet,
        min(
            (size_t)available,
            (size_t)TCP_WRITE_LIMIT
        )
    );

    if (count == 0)
        return;

    size_t written = wifiClient.write(
        packet,
        count
    );

    bufferDiscard(
        mountToWifi,
        written
    );

    wifiTxCount += written;
}

// ============================================================
// LED
// ============================================================

void updateLED()
{
    unsigned long now = millis();

    if (now - lastLedUpdate >= 1000)
    {
        lastLedUpdate = now;

        ledState = !ledState;

        digitalWrite(
            LED_PIN,
            ledState ? LOW : HIGH
        );
    }
}

// ============================================================
// MAIN LOOP
// ============================================================

void loop()
{
    checkWiFiConnection();

    // 1. Read incoming commands
    readUSB();

    readWiFi();

    // 2. Select command source
    selectActiveSource();

    // 3. Forward commands to mount
    sendToMount();

    // 4. Read mount responses
    readMount();

    // 5. Forward responses
    sendMountToUSB();

    sendMountToWiFi();

    // 6. LED
    updateLED();

    yield();
}
