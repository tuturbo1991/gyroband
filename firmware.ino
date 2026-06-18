// ESP8266_MPU6050.ino
// tuturbo1991 (https://www.youtube.com/@tuturbo1991)
// Firmware básico do sensor de movimento montado no medidor de pressão de farmácia.

#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_MPU6050.h>

#include <ESP8266WiFi.h>
#include <MQTTClient.h>
#include <ArduinoJson.h>

#include "secrets.h"

const char MQTT_BROKER_ADRRESS[] = "homelabq.local";
const int MQTT_PORT = 1883;

const char MQTT_CLIENT_ID[] = "ESP6050";
const char MQTT_USERNAME[] = "";
const char MQTT_PASSWORD[] = "";
const char PUBLISH_TOPIC[] = "sensors/esp6050";

const int PUBLISH_INTERVAL = 100;
unsigned long lastPublishTime = 0;

Adafruit_MPU6050 mpu;
WiFiClient network;
MQTTClient mqtt = MQTTClient(256);

void aux_endless_loop() {
    while (1) {
        delay(100);
    }
}

void setup_serial_debug() {
    Serial.begin(115200);

    while (!Serial) {
        delay(10);
    }

    delay(1000);
}

void connect_wifi() {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.println("[WiFi] Conectado ao WiFi");
    
    while (WiFi.status() != WL_CONNECTED) {
        Serial.print(".");
        delay(500);
    }

    Serial.println("");
    Serial.print("[WiFi] conectado com IP: ");
    Serial.println(WiFi.localIP());

    delay(1000);
}

void setup_mqtt() {
    mqtt.begin(MQTT_BROKER_ADRRESS, MQTT_PORT, network);
    
    Serial.print("[MQTT] Connectando ao broker");

    while (!mqtt.connect(MQTT_CLIENT_ID, MQTT_USERNAME, MQTT_PASSWORD)) {
        Serial.print(".");
        delay(100);
    }
    
    Serial.println();

    if (!mqtt.connected()) {
        Serial.println("[MQTT] Timeout na conexao com broker!");
        Serial.println("[MQTT] Confira sua conexão, resete o microcontrolador e tente novamente.");
        
        aux_endless_loop();
    }

    Serial.println("[MQTT] Conexao com o broker MQTT estabelecida com sucesso!");

    delay(1000);
}

void setup_mpu() {
    if (!mpu.begin()) {
        Serial.println("[MPU6050] Modulo nao encontrado!");
        Serial.println("[MPU6050] Revise as conexoes e tente novamente.");
        
        aux_endless_loop();
    }
    
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_5_HZ);

    delay(1000);
}

void setup(void) {
    setup_serial_debug();
    connect_wifi();
    setup_mqtt();
    setup_mpu();
    
    delay(100);
}

/**
  * =====================
  * Aceleração (em m/s^2)
  * =====================
  * a.acceleration.x
  * a.acceleration.y
  * a.acceleration.z
  *
  * ================================
  * Rotação do giroscópio (em rad/s)
  * ================================
  * g.gyro.x
  * g.gyro.y
  * g.gyro.z
  *
  * ===================
  * Temperatura (em ºC)
  * ===================
  * temp.temperature
*/

void send_data(sensors_event_t a, sensors_event_t g, sensors_event_t t) {
    StaticJsonDocument<200> message;
    message["timestamp"] = millis();
    message["acc_x"] = a.acceleration.x;
    message["acc_y"] = a.acceleration.y;
    message["acc_z"] = a.acceleration.z;
    message["gyro_x"] = g.gyro.x;
    message["gyro_y"] = g.gyro.y;
    message["gyro_z"] = g.gyro.z;
    message["temperature"] = t.temperature;

    char messageBuffer[512];
    serializeJson(message, messageBuffer);
    mqtt.publish(PUBLISH_TOPIC, messageBuffer);

    Serial.println("[MQTT] Nova mensagem manda para o topico!");
}

void loop() {
    // leitura do sensor
    sensors_event_t a, g, t;
    mpu.getEvent(&a, &g, &t);

    // logica do MQTT
    mqtt.loop();
    if (millis() - lastPublishTime > PUBLISH_INTERVAL) {
        send_data(a, g, t);
        lastPublishTime = millis();
    }
}
