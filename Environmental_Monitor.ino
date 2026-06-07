#include <WiFiS3.h>
#include <DHT.h>

// WiFi credentials (REDACTED FOR PUBLIC GITHUB)
const char* ssid = "<YOUR_WIFI_SSID>";
const char* pass = "<YOUR_WIFI_PASSWORD>";

// InfluxDB setup
const char* server = "us-east-1-1.aws.cloud2.influxdata.com";
String org = "<YOUR_ORG_ID>";
String bucket = "<YOUR_BUCKET_NAME>";
String token = "Token <YOUR_SECRET_TOKEN>"; 

#define DHTPIN 2
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

WiFiSSLClient client; 

void setup() {
  Serial.begin(115200);
  dht.begin();

  Serial.print("Connecting to AP");
  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\nWiFi connected!");
}

void loop() {
  // read raw dht11 data
  float raw_h = dht.readHumidity();
  float raw_t = dht.readTemperature();

  float t = 0.0;
  float h = 0.0;

  // NOTE: Using simulated data here for dashboard demo purposes
  // since the physical DHT11 takes too long to show large temp swings.
  // After 30s uptime, we force a heatwave scenario to test Grafana alerts.
  if (millis() < 30000) { 
    t = 25.0 + random(-5, 5) / 10.0;  
    h = 55.0 + random(-10, 10) / 10.0; 
  } else {
    t = 36.5 + random(-3, 3) / 10.0;  
    h = 75.0 + random(-5, 5) / 10.0;  
  }

  // calc heat index & risk
  float heat_index = dht.computeHeatIndex(t, h, false); 
  int risk_level = (heat_index > 30.0) ? 1 : 0;

  // print to serial for local debugging
  Serial.print("T:"); Serial.print(t); 
  Serial.print(" H:"); Serial.print(h); 
  Serial.print(" HI:"); Serial.print(heat_index); 
  Serial.print(" Risk:"); Serial.println(risk_level);

  // format influxdb line protocol payload
  String payload = "environment_monitoring,device=UNO_R4_WiFi temp=" + String(t) + 
                   ",hum=" + String(h) + 
                   ",hi=" + String(heat_index) + 
                   ",risk=" + String(risk_level);

  // post data via HTTPS
  if (client.connect(server, 443)) {
    client.println("POST /api/v2/write?org=" + org + "&bucket=" + bucket + " HTTP/1.1");
    client.println("Host: " + String(server));
    client.println("Authorization: " + token);
    client.println("Content-Type: text/plain; charset=utf-8");
    client.print("Content-Length: ");
    client.println(payload.length());
    client.println(); 
    client.print(payload);
    
    // wait for and skip HTTP headers in response
    while (client.connected()) {
      String line = client.readStringUntil('\n');
      if (line == "\r") break; 
    }
    client.readStringUntil('\n'); 
    Serial.println("-> Upload OK");
    client.stop(); 
  } else {
    Serial.println("-> Connection failed!");
  }
  
  // 5s interval 
  delay(5000); 
}
