#include <WiFi.h>
#include <HTTPClient.h>
#include <SPI.h>
#include <MFRC522.h>

// Pines RFID (adaptados para ESP32)
#define SS_PIN    5   // SDA
#define RST_PIN   27  // RST
#define RELAY_PIN 21  // Control del rele

// Datos WiFi
const char* ssid     = "inwi Home 4G E2F379";
const char* password = "46389619";

// IP del servidor local (donde se encuentra api.php)
const char* serverUrl = "http://10.26.22.52/api.php";
const unsigned long timeout = 5000; // Tiempo de espera HTTP en ms

MFRC522 rfid(SS_PIN, RST_PIN); // Inicializacion del lector RFID

void setup() {
  Serial.begin(9600);
  delay(1000);

  SPI.begin();           // Inicializacion SPI
  rfid.PCD_Init();       // Inicializacion del modulo RFID

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Rele desactivado al inicio

  // Conexion WiFi
  WiFi.begin(ssid, password);
  Serial.print("Conectando a WiFi");

  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 10000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nError de conexion WiFi");
  } else {
    Serial.println("\nConectado. IP: " + WiFi.localIP().toString());
  }
}

void loop() {
  // Verifica si hay una nueva tarjeta
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    delay(10);
    return;
  }

  // Leer el UID de la tarjeta
  String uid = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    char buffer[3];
    sprintf(buffer, "%02X", rfid.uid.uidByte[i]);
    uid += buffer;
  }

  Serial.println("UID detectado: " + uid);

  // Enviar el UID al servidor
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClient client;
    HTTPClient http;

    // Construir la URL con el parametro GET
    String fullUrl = String(serverUrl) + "?uid=" + uid;
    http.begin(client, fullUrl);
    http.setTimeout(timeout);

    int httpCode = http.GET();

    if (httpCode == HTTP_CODE_OK) {
      String response = http.getString();
      response.trim();
      Serial.println("Respuesta del servidor: " + response);

      if (response.equalsIgnoreCase("GRANTED")) {
        activateRelay(3000);  // Activa el rele durante 3 segundos
      } else {
        Serial.println("Acceso denegado");
      }
    } else {
      Serial.printf("Error HTTP: %d\n", httpCode);
    }

    http.end();
  } else {
    Serial.println("Sin conexion WiFi");
  }

  // Fin de la comunicacion con la tarjeta
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  delay(200);
}

void activateRelay(unsigned int duration) {
  digitalWrite(RELAY_PIN, HIGH);
  Serial.println("Rele ACTIVADO");
  delay(duration);
  digitalWrite(RELAY_PIN, LOW);
  Serial.println("Rele DESACTIVADO");
}
