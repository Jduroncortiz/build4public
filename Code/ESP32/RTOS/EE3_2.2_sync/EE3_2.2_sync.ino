#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <SPIFFS.h>
#include <LiquidCrystal_I2C.h>

// --- i2c pins ---
// SCL -> 9
// SDA -> 8

// --- WiFi credentials ---
const char* ssid = "BUILD4_wifi";
const char* pass = "JJPST2025";

// --- Objetos globales ---
WebServer server(80);
WebSocketsServer webSocket(81);
LiquidCrystal_I2C lcd(0x27, 16, 2);

// --- WebSocket callback ---
void onWebSocketEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length) {
  if (type == WStype_CONNECTED) {
    IPAddress ip = webSocket.remoteIP(num);
    Serial.printf("[%u] Connected from %s\n", num, ip.toString().c_str());
  } else if (type == WStype_TEXT) {
    String msg = String((char*)payload);
    Serial.printf("[%u] Got: %s\n", num, msg.c_str());
    webSocket.sendTXT(num, "ACK:" + msg);
  }
}

void setup() {
  Serial.begin(115200);

  // --- Inicializa LCD ---
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting...");
  Serial.println("LCD OK");

  // --- Monta SPIFFS ---
  if (!SPIFFS.begin(true)) {
    Serial.println("Error montando SPIFFS");
    lcd.clear();
    lcd.print("SPIFFS Error");
    return;
  }

  // --- WiFi ---
  WiFi.begin(ssid, pass);
  Serial.printf("Connecting to %s", ssid);

  int dotCount = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    dotCount++;
    if (dotCount % 4 == 0) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Connecting...");
      dotCount = 0;
    }
  }

  String ipStr = WiFi.localIP().toString();
  Serial.printf("\nConnected! IP: %s\n", ipStr.c_str());

  // --- Muestra IP en LCD ---
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi Connected");
  lcd.setCursor(0, 1);
  lcd.print(ipStr.c_str());

  // --- Servidor web ---
  server.on("/", HTTP_GET, []() {
    File file = SPIFFS.open("/index.html", "r");
    if (!file) {
      server.send(404, "text/plain", "Archivo no encontrado");
      return;
    }
    server.streamFile(file, "text/html");
    file.close();
  });
  server.begin();
  Serial.println("Servidor web iniciado.");

  // --- WebSocket ---
  webSocket.begin();
  webSocket.onEvent(onWebSocketEvent);
  Serial.println("WebSocket iniciado en puerto 81.");
}

void loop() {
  server.handleClient();
  webSocket.loop();
}
