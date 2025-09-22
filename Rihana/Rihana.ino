#define BLYNK_TEMPLATE_ID "TMPL6xcoFMvz2"
#define BLYNK_TEMPLATE_NAME "IOT Water Level Monitoring 1"
#define BLYNK_AUTH_TOKEN "4LpAPnNxm6WpiqpxorLzGVmOA42fZQ6N"

#define BLYNK_USE_ARDUINO_WEAKHANDLERS 1
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>

// Pin definitions (GPIO numbers)
const int trigPin = 12;     // D6 -> GPIO12 (Ultrasonic trigger)
const int echoPin = 13;     // D7 -> GPIO13 (Ultrasonic echo)
const int rainPin = 16;     // D0 -> GPIO16 (FC-37 rain sensor)
const int relayPin = 14;    // D5 -> GPIO14 (Relay for water pump)
const int buzzerPin = 15;   // D8 -> GPIO15 (Buzzer)

// WiFi credentials
char ssid[] = "Fathima's A06";
char pass[] = "12345678";

// Global variables
bool manualMode = false;
int waterLevelThreshold = 8; // Default threshold in cm
bool pumpState = false;      // Track pump state
bool relayActiveHigh = false; // Set to false for most common relay modules (active LOW)
bool manualOverride = false; // Track if user manually controlled pump

// Alert tracking to prevent spam notifications
bool waterLeakEventSent = false;
bool lowWaterEventSent = false;
bool criticalWaterEventSent = false;

// Blynk timer for non-blocking updates
BlynkTimer timer;

// Blynk connection event handler
BLYNK_CONNECTED() {
  Serial.println("✅ Connected to Blynk successfully!");
  
  // Send connection notification
  Blynk.logEvent("device_connected", "Water Monitor is now online and connected to Blynk!");
  
  // Sync all virtual pin states when connected
  Blynk.virtualWrite(V2, pumpState ? 1 : 0);
  Blynk.virtualWrite(V3, waterLevelThreshold);
  Blynk.virtualWrite(V4, manualMode ? 1 : 0);
  Blynk.virtualWrite(V5, 0); // Clear alert initially
  Blynk.virtualWrite(V6, 0); // Clear critical alert initially
}

// Function to control pump with proper relay logic
void controlPump(bool state) {
  pumpState = state;
  
  // Most relay modules are active LOW (LOW = ON, HIGH = OFF)
  if (relayActiveHigh) {
    digitalWrite(relayPin, state ? HIGH : LOW);   // Normal logic
  } else {
    digitalWrite(relayPin, state ? LOW : HIGH);   // Inverted logic for active LOW relays
  }
  
  // Update Blynk button to match actual pump state
  Blynk.virtualWrite(V2, pumpState ? 1 : 0);
  
  Serial.print("Pump State: ");
  Serial.print(pumpState ? "ON" : "OFF");
  Serial.print(" (Relay pin: ");
  Serial.print(digitalRead(relayPin) ? "HIGH" : "LOW");
  Serial.println(")");
}

// Blynk virtual pin handlers
BLYNK_WRITE(V2) { // Pump control (manual override)
  bool buttonState = param.asInt();
  manualOverride = true; // User took manual control
  controlPump(buttonState);
  Serial.println("Manual pump override activated");
}

BLYNK_WRITE(V3) { // Threshold adjustment (slider)
  waterLevelThreshold = param.asInt();
  Serial.print("New Threshold: ");
  Serial.println(waterLevelThreshold);
}

BLYNK_WRITE(V4) { // Mode selection (auto/manual)
  manualMode = param.asInt(); // 1 = manual, 0 = auto
  Serial.print("Mode: ");
  Serial.println(manualMode ? "Manual" : "Auto");
  
  // When switching modes, reset manual override
  manualOverride = false;
}

void setup() {
  // Initialize pins
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(rainPin, INPUT);
  pinMode(relayPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);
  
  // Ensure pump is off initially
  controlPump(false);
  digitalWrite(buzzerPin, LOW);

  Serial.begin(115200);
  Serial.println("Starting Water Monitor...");

  // Connect to WiFi
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  delay(1000);

  // Connect to Blynk
  Serial.println("Connecting to Blynk...");
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass, "blynk.cloud", 80);

  int timeout = 30;
  while (!Blynk.connected() && timeout > 0) {
    delay(1000);
    timeout--;
    Serial.print(".");
  }
  if (Blynk.connected()) {
    Serial.println("\nBlynk connected!");
    
    // Sync initial states to Blynk
    Blynk.virtualWrite(V2, pumpState ? 1 : 0);
    Blynk.virtualWrite(V3, waterLevelThreshold);
    Blynk.virtualWrite(V4, manualMode ? 1 : 0);
    manualOverride = false; // Start in auto mode
  } else {
    Serial.println("\nBlynk connection failed!");
  }
  delay(2000);

  // Setup timer for sensor updates
  timer.setInterval(2000L, updateSensors); // Update every 2 seconds
}

void updateSensors() {
  // Measure water level
  long duration;
  int distance;
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  duration = pulseIn(echoPin, HIGH, 30000); // Timeout after 30ms
  distance = duration ? (duration * 0.034 / 2) : -1; // -1 for invalid reading

  // Validate distance
  if (distance < 0 || distance > 400) { // Adjust max distance based on your tank
    distance = -1; // Invalid reading
    Serial.println("Invalid distance reading!");
  }

  // Read rain sensor
  int rainValue = digitalRead(rainPin);

  // Automatic pump control (only when no manual override)
  if (!manualOverride && distance >= 0) {
    bool shouldPumpRun = (distance > waterLevelThreshold);
    
    // Only change pump state if it's different from current state
    if (shouldPumpRun != pumpState) {
      controlPump(shouldPumpRun);
      Serial.print("Auto mode - Pump turned ");
      Serial.println(shouldPumpRun ? "ON" : "OFF");
    }
  }

  // Check alert conditions
  bool waterLeakDetected = (rainValue == LOW);
  bool lowWaterLevel = (distance > 0 && distance > waterLevelThreshold);
  bool criticalWaterLevel = (distance > waterLevelThreshold + 2);

  // Buzzer control for alerts
  bool alertActive = false;
  
  // Alert for water leak detection (rain sensor detects water)
  if (waterLeakDetected) {
    alertActive = true;
    Serial.println("ALERT: Water leak detected!");
    
    // Send Blynk event notification for water leak
    if (!waterLeakEventSent) {
      Blynk.logEvent("water_leak", "ALERT: Water leak detected by rain sensor!");
      waterLeakEventSent = true;
    }
  } else {
    waterLeakEventSent = false; // Reset when condition clears
  }
  
  // Alert for low water level (distance > threshold means water level is low)
  if (lowWaterLevel) {
    alertActive = true;
    Serial.println("ALERT: Water level too low!");
    
    // Send Blynk event notification for low water level
    if (!lowWaterEventSent) {
      Blynk.logEvent("low_water", "ALERT: Water level is below threshold!");
      lowWaterEventSent = true;
    }
  } else {
    lowWaterEventSent = false; // Reset when condition clears
  }
  
  // Control buzzer and send alert to Blynk
  if (alertActive) {
    digitalWrite(buzzerPin, HIGH);
    Blynk.virtualWrite(V5, 1); // Alert active
  } else {
    digitalWrite(buzzerPin, LOW);
    Blynk.virtualWrite(V5, 0); // No alert
  }

  // Critical level alert (for 10cm tank)
  if (criticalWaterLevel) {
    Blynk.virtualWrite(V6, 1); // Critical level
    
    // Send Blynk event notification for critical water level
    if (!criticalWaterEventSent) {
      Blynk.logEvent("critical_level", "CRITICAL: Water level extremely low!");
      criticalWaterEventSent = true;
    }
  } else {
    Blynk.virtualWrite(V6, 0); // Normal level
    criticalWaterEventSent = false; // Reset when condition clears
  }

  // Send data to Blynk
  Blynk.virtualWrite(V0, distance >= 0 ? distance : 0);
  Blynk.virtualWrite(V1, rainValue);

  // Debug output
  Serial.print("Distance: ");
  Serial.print(distance >= 0 ? String(distance) : "ERR");
  Serial.print("cm, Rain: ");
  Serial.print(rainValue == LOW ? "Leak" : "OK");   
  Serial.print(", Mode: ");
  Serial.print(manualMode ? "Manual" : "Auto");
  Serial.print(", Pump: ");
  Serial.println(pumpState ? "ON" : "OFF");
}

void loop() {
  Blynk.run();
  timer.run(); // Run Blynk timer
}