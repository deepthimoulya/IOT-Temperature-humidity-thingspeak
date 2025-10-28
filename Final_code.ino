#include <ESP8266WiFi.h>
#include <DHT.h>

// ---------- USER CONFIGURATION ----------
String apiKey = "SLQFZWRXSDK5PYVJ";      // 🔹 ThingSpeak Write API Key
const char *ssid = "Redmi 10";            // 🔹 Your Wi-Fi SSID
const char *pass = "deepthimoulya";       // 🔹 Your Wi-Fi Password
const char *server = "api.thingspeak.com";

// ---------- DHT CONFIGURATION ----------
#define DHTPIN D1      // GPIO5 = D1 pin on NodeMCU
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

WiFiClient client;

void setup() {
  Serial.begin(9600);
  delay(100);
  dht.begin();

  Serial.println();
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass);

  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 30) {
    delay(500);
    Serial.print(".");
    retry++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n❌ Failed to connect to WiFi. Check SSID or password.");
  }
}

void loop() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("⚠️ Failed to read from DHT11 sensor! Check wiring or pin.");
    delay(3000);
    return;
  }

  Serial.print("🌡️ Temperature: ");
  Serial.print(t);
  Serial.print(" °C | 💧 Humidity: ");
  Serial.print(h);
  Serial.println(" %");

  // ---------- 🔹 UPDATED THINGSPEAK UPLOAD SECTION ----------
  if (client.connect(server, 80)) {
    String postStr = "api_key=";
    postStr += apiKey;
    postStr += "&field1=";
    postStr += String(t);
    postStr += "&field2=";
    postStr += String(h);
    postStr += "\r\n\r\n";

    client.print("POST /update HTTP/1.1\n");
    client.print("Host: api.thingspeak.com\n");
    client.print("Connection: close\n");
    client.print("Content-Type: application/x-www-form-urlencoded\n");
    client.print("Content-Length: ");
    client.print(postStr.length());
    client.print("\n\n");
    client.print(postStr);

    Serial.println("✅ Data sent. Waiting for ThingSpeak response...");

    // 🔍 Read response from ThingSpeak
    while (client.connected() || client.available()) {
      if (client.available()) {
        String line = client.readStringUntil('\n');
        Serial.println(line);  // This shows "HTTP/1.1 200 OK" or "0"
      }
    }

    client.stop();
    Serial.println("📤 Upload finished.");
  } else {
    Serial.println("❌ Connection to ThingSpeak failed.");
  }

  Serial.println("⏳ Waiting 20 seconds before next update...");
  delay(20000);  // ThingSpeak requires minimum 15-second gap
}
