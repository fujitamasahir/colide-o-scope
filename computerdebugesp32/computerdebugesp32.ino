#include <WiFi.h>
#include <WiFiUdp.h>

const char* SSID = "MeltyDebug";
const char* PASSWORD = "meltybrain";

const uint16_t PORT = 5005;
const uint32_t MAGIC = 0xDEADBEEF;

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

WifiPacket packet;

uint32_t lastSeq = 0;
unsigned long lastPacketTime = 0;

void setup()
{
    Serial.begin(115200);
    delay(2000);
    Serial.println("Begining");

    WiFi.mode(WIFI_AP);

    WiFi.softAP(
        SSID,
        PASSWORD,
        6
    );

    udp.begin(PORT);

    Serial.println();
    Serial.print("AP IP: ");
    Serial.println(WiFi.softAPIP());
}

void loop()
{
    int packetSize = udp.parsePacket();

    if(packetSize == sizeof(WifiPacket))
    {
        udp.read(
            (char*)&packet,
            sizeof(packet)
        );

        if(packet.magic != MAGIC)
        {
            return;
        }

        if(
            lastSeq &&
            packet.seq != lastSeq + 1
        )
        {
            Serial.printf(
                "DROPPED %lu\n",
                packet.seq - lastSeq - 1
            );
        }

        lastSeq = packet.seq;
        lastPacketTime = millis();

        Serial.printf(
            "RPM %.1f | TARGET %.1f | AX %.3f | AY %.3f | AZ %.3f\n",
            packet.telemetry.rpm,
            packet.telemetry.target_rpm,
            packet.telemetry.accel_x,
            packet.telemetry.accel_y,
            packet.telemetry.accel_z
        );
    }

    if(
        millis() - lastPacketTime > 1000 &&
        lastPacketTime != 0
    )
    {
        Serial.println("TELEMETRY LOST");
        lastPacketTime = millis();
    }
}