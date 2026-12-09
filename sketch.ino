#include <WiFi.h>
#include <PubSubClient.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// WiFi અને MQTT સેટિંગ્સ
const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqtt_server = "broker.hivemq.com";

// MQTT Topics
const char* topic_cmd = "khetar/seed/command";
const char* topic_alert = "khetar/seed/alert";

// પિન કનેક્શન્સ
const int SERVO_PIN = 18;
const int POT_PIN = 34;
const int GREEN_LED = 2;
const int RED_LED = 4;
const int BUZZER_PIN = 5;

WiFiClient espClient;
PubSubClient client(espClient);
Servo seedValve;
LiquidCrystal_I2C lcd(0x27, 16, 2);

// સિસ્ટમ વેરિએબલ્સ
int targetSeedRate = 500;   // ડિફોલ્ટ: 500 gm/vigha
int tractorSpeed = 0;       // 0 થી 10 km/h
bool attackDetected = false;
unsigned long alertStartTime = 0;

void triggerAttackAlert(String reason) {
  attackDetected = true;
  alertStartTime = millis();
  seedValve.write(0); // વાલ્વ તરત બંધ (Fail-Safe)
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, HIGH);
  tone(BUZZER_PIN, 1000, 1500); // બઝર વાગશે

  Serial.println("!!! OT SECURITY ALERT: " + reason);
  client.publish(topic_alert, reason.c_str());

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("ATTACK BLOCKED!");
  lcd.setCursor(0, 1);
  lcd.print(reason.substring(0, 16));
}

void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  msg.trim();
  Serial.println("Command Received: " + msg);

  // Attack 1 Check: Command Injection (ટ્રેક્ટર ઊભું હોય ત્યારે વાલ્વ ખોલવાનો પ્રયાસ)
  if (msg.startsWith("VALVE:")) {
    int reqAngle = msg.substring(6).toInt();
    if (tractorSpeed == 0 && reqAngle > 0) {
      triggerAttackAlert("Speed=0 ValveCmd");
      return;
    }
    if (reqAngle > 90) {
      triggerAttackAlert("Valve Limit >90");
      return;
    }
  }

  // Attack 2 Check: Parameter Tampering (200 થી 1000 gm ની બહારનો ટાર્ગેટ)
  int newRate = msg.toInt();
  if (newRate > 0) {
    if (newRate < 200 || newRate > 1000) {
      triggerAttackAlert("Invalid Rate!");
    } else {
      targetSeedRate = newRate;
      attackDetected = false;
      Serial.println("Target Updated: " + String(targetSeedRate) + " gm/vigha");
      client.publish(topic_alert, ("SAFE: Target set to " + String(targetSeedRate) + " gm").c_str());
    }
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Connecting to MQTT...");
    String clientId = "AgroBot-" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("Connected!");
      client.subscribe(topic_cmd);
    } else {
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  seedValve.attach(SERVO_PIN);
  seedValve.write(0);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Secure Agro-Bot");
  lcd.setCursor(0, 1);
  lcd.print("Connecting WiFi");

  WiFi.begin(ssid, password,6);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");

  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
  digitalWrite(GREEN_LED, HIGH);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Potentiometer થી ટ્રેક્ટરની સ્પીડ માપો (0 થી 10 km/h)
  int potValue = analogRead(POT_PIN);
  tractorSpeed = map(potValue, 0, 4095, 0, 10);

  // એલર્ટ 4 સેકન્ડ પછી ઓટોમેટિક નોર્મલ થાય
  if (attackDetected && (millis() - alertStartTime > 4000)) {
    attackDetected = false;
    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, HIGH);
  }

  if (!attackDetected) {
    // સ્પીડ અને ટાર્ગેટ પ્રમાણે વાલ્વ કંટ્રોલ (Max 90 degree fail-safe)
    int valveAngle = 0;
    if (tractorSpeed > 0) {
      valveAngle = map(tractorSpeed * targetSeedRate, 0, 10000, 0, 90);
      valveAngle = constrain(valveAngle, 0, 90);
    }
    seedValve.write(valveAngle);

    // LCD અપડેટ
    lcd.setCursor(0, 0);
    lcd.print("Spd:" + String(tractorSpeed) + "km/h V:" + String(valveAngle) + "d   ");
    lcd.setCursor(0, 1);
    lcd.print("Tgt:" + String(targetSeedRate) + "g SAFE  ");
  }

  delay(200);
}