#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// ================= KONFIGURASI =================
const char* ssid = "Wokwi-GUEST";          // Ganti dengan nama Wi-Fi Anda (gunakan "Wokwi-GUEST" jika di Wokwi)
const char* password = "";                 // Kosongkan jika menggunakan Wokwi-GUEST
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;

// Ganti [NIM] dengan NIM Anda
const char* topic_suhu  = "iot/2410010390/sensor/suhu";
const char* topic_relay = "iot/2410010390/aktuator/relay";
const char* topic_pwm   = "iot/2410010390/aktuator/pwm";

// ================= PIN HARDWARE =================
#define DHTPIN 4        // Pin data DHT22
#define DHTTYPE DHT22
#define RELAY_PIN 26    // Pin Relay sesuai instruksi
#define LED_PWM_PIN 2   // Pin LED PWM sesuai instruksi

DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastMsg = 0;
const long interval = 3000; // Interval pengiriman suhu 3 detik

void setup_wifi() {
  delay(10);
  Serial.print("Menghubungkan ke Wi-Fi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi terhubung! IP: " + WiFi.localIP().toString());
}

void callback(char* topic, byte* payload, unsigned int length) {
  String message;
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  message.trim();

  Serial.print("Pesan masuk [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(message);

  // Kontrol Relay pada GPIO 26
  if (String(topic) == topic_relay) {
    if (message == "ON") {
      digitalWrite(RELAY_PIN, HIGH);
      Serial.println("Status Relay: ON (GPIO 26 HIGH)");
    } else if (message == "OFF") {
      digitalWrite(RELAY_PIN, LOW);
      Serial.println("Status Relay: OFF (GPIO 26 LOW)");
    }
  }

  // Kontrol PWM LED pada GPIO 2 (0-255)
  if (String(topic) == topic_pwm) {
    int pwmValue = message.toInt();
    pwmValue = constrain(pwmValue, 0, 255);
    analogWrite(LED_PWM_PIN, pwmValue);
    Serial.print("Nilai PWM LED (GPIO 2): ");
    Serial.println(pwmValue);
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Menghubungkan ke MQTT Broker...");
    String clientId = "ESP32Client-" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("Terhubung!");
      client.subscribe(topic_relay);
      client.subscribe(topic_pwm);
    } else {
      Serial.print("Gagal, rc=");
      Serial.print(client.state());
      Serial.println(" coba lagi dalam 5 detik");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PWM_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  analogWrite(LED_PWM_PIN, 0);

  dht.begin();
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  unsigned long now = millis();
  if (now - lastMsg >= interval) {
    lastMsg = now;
    float suhu = dht.readTemperature();

    if (!isnan(suhu)) {
      String payloadSuhu = String(suhu, 1);
      client.publish(topic_suhu, payloadSuhu.c_str());
      Serial.println("Publish suhu: " + payloadSuhu + " °C");
    } else {
      Serial.println("Gagal membaca sensor DHT22!");
    }
  }
}