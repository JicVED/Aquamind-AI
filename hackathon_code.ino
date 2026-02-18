#define BLYNK_TEMPLATE_ID "TMPL3YVAFEABG"
#define BLYNK_TEMPLATE_NAME "aquamind ai"
#define BLYNK_AUTH_TOKEN "dyQFs3bVVzOPng3O4IRtLJcS8VqN2b6g"

#define BLYNK_PRINT Serial
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

/******** WIFI DETAILS ********/
char ssid[] = "YOUR_WIFI_NAME";
char pass[] = "YOUR_WIFI_PASSWORD";

/******** PIN DEFINITIONS ********/
#define PH_PIN 34
#define TURBIDITY_PIN 35
#define TDS_PIN 32
#define DO_PIN 33

// Automated Valves (Relay Pins)
#define VALVE_DYE 23       // Chamber 1: Dye Cleaning
#define VALVE_CHEMICAL 22  // Chamber 2: Chemical Cleaning
#define VALVE_METALS 21    // Chamber 3: Heavy Metals
#define VALVE_SAFE 19      // Exit: For Treated/Safe Water

/******** THRESHOLDS ********/
float PH_MIN = 6.5;
float PH_MAX = 8.5;
float TURBIDITY_LIMIT = 5.0;
float TDS_LIMIT = 600;
float DO_LIMIT = 4.0; 

BlynkTimer timer;

/******** SETUP ********/
void setup() {
  Serial.begin(115200);

  // Initialize all valves as outputs
  pinMode(VALVE_DYE, OUTPUT);
  pinMode(VALVE_CHEMICAL, OUTPUT);
  pinMode(VALVE_METALS, OUTPUT);
  pinMode(VALVE_SAFE, OUTPUT);

  // Start with all valves closed (assuming LOW = OFF)
  digitalWrite(VALVE_DYE, LOW);
  digitalWrite(VALVE_CHEMICAL, LOW);
  digitalWrite(VALVE_METALS, LOW);
  digitalWrite(VALVE_SAFE, LOW);

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  timer.setInterval(3000L, sendSensorData);

  Serial.println("SYSTEM ONLINE: SMART DEWATS ROUTING ACTIVATED");
}

/******** LOOP ********/
void loop() {
  Blynk.run();
  timer.run();
}

/******** SENSOR DATA & ROUTING LOGIC ********/
void sendSensorData() {
  float ph = readPH();
  float turbidity = readTurbidity();
  float tds = readTDS();
  float dissolvedOxygen = readDO();

  // Update Blynk Dashboard
  Blynk.virtualWrite(V0, ph);
  Blynk.virtualWrite(V1, turbidity);
  Blynk.virtualWrite(V2, tds);
  Blynk.virtualWrite(V3, dissolvedOxygen);

  // Reset all valves before determining new path to prevent mixing
  digitalWrite(VALVE_DYE, LOW);
  digitalWrite(VALVE_CHEMICAL, LOW);
  digitalWrite(VALVE_METALS, LOW);
  digitalWrite(VALVE_SAFE, LOW);

  Serial.println("--- SENSOR SCAN ---");

  // ROUTING LOGIC (Prioritized)
  
  if (ph < PH_MIN || ph > PH_MAX) {
    // 1. Chemical issue (pH) takes priority
    digitalWrite(VALVE_CHEMICAL, HIGH);
    Blynk.virtualWrite(V4, "CHEMICAL CHAMBER"); // V4 as a Label Widget
    Serial.println("ROUTING: Chemical Cleaning Chamber (pH Out of Range)");
  } 
  else if (turbidity > TURBIDITY_LIMIT) {
    // 2. High Turbidity/Color goes to Dye chamber
    digitalWrite(VALVE_DYE, HIGH);
    Blynk.virtualWrite(V4, "DYE CHAMBER");
    Serial.println("ROUTING: Dye Cleaning Chamber (High Turbidity)");
  } 
  else if (tds > TDS_LIMIT) {
    // 3. High Solids/Metals go to Heavy Metal chamber
    digitalWrite(VALVE_METALS, HIGH);
    Blynk.virtualWrite(V4, "METALS CHAMBER");
    Serial.println("ROUTING: Heavy Metals Chamber (High TDS)");
  } 
  else if (dissolvedOxygen < DO_LIMIT) {
    // 4. Low Oxygen (still needs treatment/aeration)
    digitalWrite(VALVE_CHEMICAL, HIGH); // Assuming chemical/aeration chamber handles DO
    Blynk.virtualWrite(V4, "AERATION REQ");
    Serial.println("ROUTING: Low DO detected");
  }
  else {
    // 5. Water is safe for reuse
    digitalWrite(VALVE_SAFE, HIGH);
    Blynk.virtualWrite(V4, "SAFE / REUSE");
    Serial.println("ROUTING: Water Safe for Reuse");
  }

  // Print live data for debugging
  Serial.print("pH: "); Serial.print(ph);
  Serial.print(" | Turb: "); Serial.print(turbidity);  
  Serial.print(" | TDS: "); Serial.print(tds);
  Serial.print(" | DO: "); Serial.println(dissolvedOxygen);
  Serial.println("-------------------\n");
}

/******** SENSOR FUNCTIONS ********/

float readPH() {
  int adc = analogRead(PH_PIN);
  float voltage = adc * (3.3 / 4095.0);
  return 3.5 * voltage;   
}

float readTurbidity() {
  int adc = analogRead(TURBIDITY_PIN);
  float voltage = adc * (3.3 / 4095.0);
  return (3.3 - voltage) * 3.0; 
}

float readTDS() {
  int adc = analogRead(TDS_PIN);
  float voltage = adc * (3.3 / 4095.0);
  return voltage * 1000; 
}

float readDO() {
  int adc = analogRead(DO_PIN);
  float voltage = adc * (3.3 / 4095.0);
  return voltage * 6.0;  
}