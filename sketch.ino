#include <WiFi.h>
#include <PubSubClient.h>
#include <ESP32Servo.h>

// =====================================
// KONFIGURASI WIFI WOKWI
// =====================================
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// =====================================
// KONFIGURASI MQTT BROKER
// =====================================
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;

// ID unik perangkat
const String DEVICE_ID = "arm_iot_01";

// =====================================
// OBJEK WIFI DAN MQTT
// =====================================
WiFiClient espClient;
PubSubClient client(espClient);

// =====================================
// DEKLARASI OBJEK SERVO
// =====================================
Servo servoBase;
Servo servoShoulder;
Servo servoElbow;
Servo servoGripper;

// =====================================
// KONFIGURASI PIN ESP32
// =====================================
const int pinBase = 13;
const int pinShoulder = 14;
const int pinElbow = 27;
const int pinGripper = 26;
const int pinLedStatus = 2;

// =====================================
// KONEKSI WIFI
// =====================================
void setup_wifi() {
  delay(10);

  Serial.println();
  Serial.print("Menghubungkan ke Wi-Fi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Wi-Fi Terhubung!");

  Serial.print("Alamat IP: ");
  Serial.println(WiFi.localIP());
}

// =====================================
// CALLBACK MQTT
// MENERIMA PERINTAH SUDUT SERVO
// =====================================
void callback(char* topic, byte* payload, unsigned int length) {

  String topikStr = String(topic);
  String pesanStr = "";

  for (unsigned int i = 0; i < length; i++) {
    pesanStr += (char)payload[i];
  }

  pesanStr.trim();

  // Validasi pesan harus berupa angka
  if (pesanStr.length() == 0) {
    Serial.println("Pesan MQTT kosong!");
    return;
  }

  for (unsigned int i = 0; i < pesanStr.length(); i++) {
    if (!isDigit(pesanStr[i])) {
      Serial.println("Pesan tidak valid! Harus berupa angka.");
      return;
    }
  }

  int sudut = constrain(pesanStr.toInt(), 0, 180);

  Serial.print("Topik: ");
  Serial.print(topikStr);

  Serial.print(" | Sudut: ");
  Serial.println(sudut);

  // Kendali servo berdasarkan topik MQTT
  if (topikStr.endsWith("/base")) {

    servoBase.write(sudut);
    Serial.println("Servo Base bergerak");

  }
  else if (topikStr.endsWith("/shoulder")) {

    servoShoulder.write(sudut);
    Serial.println("Servo Shoulder bergerak");

  }
  else if (topikStr.endsWith("/elbow")) {

    servoElbow.write(sudut);
    Serial.println("Servo Elbow bergerak");

  }
  else if (topikStr.endsWith("/gripper")) {

    servoGripper.write(sudut);
    Serial.println("Servo Gripper bergerak");

  }
}

// =====================================
// KONEKSI ULANG MQTT
// =====================================
void reconnect() {

  while (!client.connected()) {

    digitalWrite(pinLedStatus, LOW);

    Serial.print("Menghubungkan ke MQTT Broker...");

    String clientId = "ESP32Arm-" + String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {

      Serial.println("Terhubung!");

      digitalWrite(pinLedStatus, HIGH);

      // Subscribe ke seluruh sub-topik perintah
      String subTopic = "praktikum/" + DEVICE_ID + "/cmd/#";

      client.subscribe(subTopic.c_str());

      Serial.print("Subscribe ke: ");
      Serial.println(subTopic);

    } else {

      Serial.print("Gagal, rc=");
      Serial.print(client.state());

      Serial.println(" mencoba lagi dalam 2 detik...");

      delay(2000);
    }
  }
}

// =====================================
// SETUP
// =====================================
void setup() {

  Serial.begin(115200);

  pinMode(pinLedStatus, OUTPUT);
  digitalWrite(pinLedStatus, LOW);

  // Inisialisasi servo
  servoBase.attach(pinBase, 500, 2400);
  servoShoulder.attach(pinShoulder, 500, 2400);
  servoElbow.attach(pinElbow, 500, 2400);
  servoGripper.attach(pinGripper, 500, 2400);

  // Posisi awal (Home Position)
  servoBase.write(90);
  servoShoulder.write(90);
  servoElbow.write(90);
  servoGripper.write(45);

  Serial.println("Robot Arm IoT");
  Serial.println("Inisialisasi selesai.");

  // Koneksi Wi-Fi
  setup_wifi();

  // Konfigurasi MQTT
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

// =====================================
// LOOP UTAMA
// =====================================
void loop() {

  if (WiFi.status() != WL_CONNECTED) {
    setup_wifi();
  }

  if (!client.connected()) {
    reconnect();
  }

  client.loop();
}