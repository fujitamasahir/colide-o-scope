#include <WiFi.h>
#include <WiFiUdp.h>

const char* SSID = "MeltyDebug";
const char* PASSWORD = "meltybrain";

IPAddress groundIP(192,168,4,1);

const uint16_t PORT = 5005;
const uint32_t MAGIC = 0xEFBEADDE;

HardwareSerial telemetrySerial(1);
WiFiUDP udp;

struct TelemetryPacket {
    uint32_t magic;

    float accel_x;
    float accel_y;
    float accel_z;
    float rpm;
    float rpm_adjustment_factor;
    float rotation_us;
    float target_rpm;
    long milli;
};

struct WifiPacket {
    uint32_t magic;
    uint32_t seq;
    uint32_t millis_stamp;
    TelemetryPacket telemetry;
};

WifiPacket wifiPacket;

uint32_t sequenceNumber = 0;

bool findPacketStart()
{
    static uint32_t shiftReg = 0;

    while(telemetrySerial.available())
    {   
        //DEBUG
        /*Serial.println(telemetrySerial.available());

        uint8_t b = telemetrySerial.read();
        Serial.printf("%02X ", b);
        Serial.print("\n");*/ 

        shiftReg <<= 8;
        shiftReg |= telemetrySerial.read();


        if(shiftReg == MAGIC)
        {
            Serial.printf(
                "Packet received at %lu\n",
                millis()
            );
            return true;

        }
    }

    

    return false;
}

void connectWifi()
{
    Serial.println("Connecting...");

    int n = WiFi.scanNetworks();

    Serial.printf("%d networks found\n", n);

    for(int i = 0; i < n; i++)
    {
        Serial.printf(
            "%s  RSSI:%d  CH:%d\n",
            WiFi.SSID(i).c_str(),
            WiFi.RSSI(i),
            WiFi.channel(i)
        );
    }

    WiFi.begin(SSID, PASSWORD);

    unsigned long start = millis();

    while (
        WiFi.status() != WL_CONNECTED &&
        millis() - start < 10000
    )
    {
        Serial.printf(
            "Status = %d\n",
            WiFi.status()
        );

        delay(500);
    }

    Serial.printf(
        "Final status = %d\n",
        WiFi.status()
    );

    if(WiFi.status() == WL_CONNECTED)
    {
        Serial.println("Connected!");
        Serial.println(WiFi.localIP());
    }
}


void setup()
{
    Serial.begin(115200);

    telemetrySerial.begin(
        115200,
        SERIAL_8N1,
        3, //RX
        4 //tx
    );

    WiFi.mode(WIFI_STA);

    connectWifi();
}

void loop()
{
    static unsigned long lastReconnect = 0;

    /*if(
        WiFi.status() != WL_CONNECTED &&
        millis() - lastReconnect > 1000
    )
    {
        lastReconnect = millis();
        connectWifi();
    }*/

    if(findPacketStart())
    {
        TelemetryPacket telemetry;

        ((uint32_t*)&telemetry)[0] = MAGIC;

        size_t remaining =
            sizeof(TelemetryPacket) - sizeof(uint32_t);

        if(
            telemetrySerial.readBytes(
                ((char*)&telemetry) + sizeof(uint32_t),
                remaining
            ) == remaining
        )
        {
            wifiPacket.magic = MAGIC;
            wifiPacket.seq = sequenceNumber++;
            wifiPacket.millis_stamp = millis();
            wifiPacket.telemetry = telemetry;

            udp.beginPacket(
                groundIP,
                PORT
            );

            udp.write(
                (uint8_t*)&wifiPacket,
                sizeof(wifiPacket)
            );

            udp.endPacket();
        }
    }
}