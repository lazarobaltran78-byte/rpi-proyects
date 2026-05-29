#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <MPU6050.h>

// ── Configuración WiFi y UDP ──────────────────────────────────────────────────
const char* WIFI_SSID     = "Wokwi-GUEST";   // AP virtual en Wokwi; cambia en hardware real
const char* WIFI_PASSWORD = "";               // Sin contraseña en Wokwi
const char* UDP_HOST      = "192.168.4.255";  // Broadcast en la subred Wokwi
// En hardware real con RPi: usa la IP fija de la RPi, ej. "192.168.1.100"
const uint16_t UDP_PORT   = 5005;

// ── Pines I2C (ESP32 DevKit por defecto) ─────────────────────────────────────
// SDA = GPIO 21 | SCL = GPIO 22

MPU6050 mpu;
WiFiUDP  udp;

// ── Intervalo de muestreo ─────────────────────────────────────────────────────
// MPU6050 en modo default devuelve hasta ~1 kHz; 5 ms = 200 Hz, suficiente
// para el proyecto base de orientación.
const uint16_t SAMPLE_MS = 5;

// ── Reconexión WiFi ───────────────────────────────────────────────────────────
void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("[WiFi] Conectando");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\n[WiFi] Conectado. IP: %s\n", WiFi.localIP().toString().c_str());
}

void setup() {
  Serial.begin(115200);
  Wire.begin();          // SDA=21, SCL=22 por defecto en ESP32

  mpu.initialize();
  if (!mpu.testConnection()) {
    Serial.println("[MPU6050] ERROR: sin respuesta en I2C");
    while (true) delay(1000);
  }
  Serial.println("[MPU6050] OK");

  connectWiFi();
  udp.begin(UDP_PORT);
  Serial.printf("[UDP] Enviando a %s:%d\n", UDP_HOST, UDP_PORT);
}

void loop() {
  // Reconexión automática
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WiFi] Reconectando...");
    connectWiFi();
  }

  int16_t ax, ay, az, gx, gy, gz;
  mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

  uint32_t t = millis();

  // Escala raw → unidades físicas:
  //   Acelerómetro: ±2g  → LSB/g = 16384  → dividir / 16384.0
  //   Giroscopio:   ±250°/s → LSB/(°/s) = 131 → dividir / 131.0
  float axf = ax / 16384.0f;
  float ayf = ay / 16384.0f;
  float azf = az / 16384.0f;
  float gxf = gx / 131.0f;
  float gyf = gy / 131.0f;
  float gzf = gz / 131.0f;

  // JSON compacto — mismo formato que el proyecto principal
  char buf[160];
  int len = snprintf(buf, sizeof(buf),
    "{\"t\":%lu,\"ax\":%.4f,\"ay\":%.4f,\"az\":%.4f,"
    "\"gx\":%.3f,\"gy\":%.3f,\"gz\":%.3f}",
    t, axf, ayf, azf, gxf, gyf, gzf);

  udp.beginPacket(UDP_HOST, UDP_PORT);
  udp.write((uint8_t*)buf, len);
  udp.endPacket();

  Serial.println(buf);   // debug en Serial Monitor de Wokwi

  delay(SAMPLE_MS);
}
