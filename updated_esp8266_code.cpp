#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ArduinoJson.h>

// --- IMPORTANT: CONFIGURE THESE SETTINGS ---
const char* ssid = "UN1GUY";         // Your WiFi network name
const char* password = "9739281371"; // Your WiFi password
const char* authToken = "FanOn123";  // Must match ESP8266_AUTH_TOKEN on Vercel

// Define the GPIO pin connected to the fan's relay or transistor
const int fanPin = D1; // Using GPIO5 (D1) on NodeMCU as an example. Change if needed.
// --- END OF CONFIGURATION ---

// Create a web server object on port 80
ESP8266WebServer server(80);

// Variable to hold the current state of the fan
String fanState = "OFF";

// --- Function to add CORS headers ---
void addCorsHeaders() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type, X-Auth-Token");
}

// --- Function to handle OPTIONS requests for CORS preflight ---
void handleOptions() {
  addCorsHeaders();
  server.send(204);
}

// --- Function to handle GET requests for /status ---
// This endpoint reports the current state of the fan.
void handleStatus() {
  addCorsHeaders();
  // Check if the authentication token in the header is correct
  if (!server.hasHeader("X-Auth-Token") || server.header("X-Auth-Token") != authToken) {
    server.send(401, "text/plain", "401: Unauthorized");
    return;
  }

  // Create a JSON response
  StaticJsonDocument<100> jsonResponse;
  jsonResponse["fanState"] = fanState;

  String response;
  serializeJson(jsonResponse, response);

  // Send the JSON response back to the client
  server.send(200, "application/json", response);
}

// --- Function to handle POST requests for /fan ---
// This endpoint receives commands to turn the fan ON or OFF.
void handleFanControl() {
  addCorsHeaders();
  // Check if the authentication token in the header is correct
  if (!server.hasHeader("X-Auth-Token") || server.header("X-Auth-Token") != authToken) {
    server.send(401, "text/plain", "401: Unauthorized");
    return;
  }

  // Check if the request body is valid JSON
  if (server.hasArg("plain") == false) {
    server.send(400, "text/plain", "400: Bad Request - No JSON body");
    return;
  }

  // Parse the incoming JSON request
  StaticJsonDocument<200> jsonRequest;
  DeserializationError error = deserializeJson(jsonRequest, server.arg("plain"));

  if (error) {
    server.send(400, "text/plain", "400: Bad Request - Invalid JSON");
    return;
  }

  // Extract the "state" command from the JSON
  const char* command = jsonRequest["state"];

  if (strcmp(command, "on") == 0) {
    // Turn the fan ON
    digitalWrite(fanPin, HIGH);
    fanState = "ON";
    server.send(200, "application/json", "{\"status\":\"success\", \"fanState\":\"ON\"}");
  } else if (strcmp(command, "off") == 0) {
    // Turn the fan OFF
    digitalWrite(fanPin, LOW);
    fanState = "OFF";
    server.send(200, "application/json", "{\"status\":\"success\", \"fanState\":\"OFF\"}");
  } else {
    // Handle invalid commands
    server.send(400, "text/plain", "400: Bad Request - Invalid command");
  }
}

// --- Setup function, runs once on boot ---
void setup() {
  // Start serial communication for debugging
  Serial.begin(115200);
  delay(10);

  // Set the fan pin as an output and turn it off initially
  pinMode(fanPin, OUTPUT);
  digitalWrite(fanPin, LOW);

  // Connect to the WiFi network
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  // Wait for the WiFi connection to be established
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP()); // Print the local IP address

  // Define the server routes
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/fan", HTTP_POST, handleFanControl);

  // Add a handler for OPTIONS requests to support CORS preflight
  server.on("/fan", HTTP_OPTIONS, handleOptions);
  server.on("/status", HTTP_OPTIONS, handleOptions);


  // Start the web server
  server.begin();
  Serial.println("HTTP server started");
}

// --- Loop function, runs continuously ---
void loop() {
  // Handle incoming client requests
  server.handleClient();
}
