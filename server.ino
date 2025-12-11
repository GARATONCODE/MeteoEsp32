#include "M5CoreS3.h"
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>

const char* ssid = "ESP32-Access-Point";
const char* password = "123456789";

String TEMP = "None";

AsyncWebServer server(80);

IPAddress serverIP;
String lastMessage = "";
unsigned long messageTime = 0;
const unsigned long MESSAGE_DURATION = 3000;

struct Device {
    String id;
    String token;
};

const int MAX_DEVICES = 10;
Device authorizedDevices[MAX_DEVICES];
int deviceCount = 0;

void updateDisplay() {
    M5.Display.clear();
    M5.Display.setTextSize(2);
    
    M5.Display.setCursor(10, 10);
    M5.Display.setTextColor(GREEN);
    M5.Display.print("IP: ");
    M5.Display.println(serverIP.toString());
    
    if (millis() - messageTime < MESSAGE_DURATION && lastMessage != "") {
        M5.Display.setCursor(10, 50);
        M5.Display.setTextColor(YELLOW);
        M5.Display.println(lastMessage);
    }
}

void showMessage(String msg) {
    lastMessage = msg;
    messageTime = millis();
    updateDisplay();
}

void setup(){
    auto cfg = M5.config();
    M5.begin(cfg);
    
    Serial.begin(115200);
    Serial.println();
    
    M5.Display.setTextSize(2);
    M5.Display.setTextColor(WHITE);
    
    showMessage("Demarrage serveur...");
    Serial.println("Demarrage du serveur...");

    WiFi.softAP(ssid, password);
    serverIP = WiFi.softAPIP();

    Serial.println("Point d'acces cree!");
    Serial.println("SSID: " + String(ssid));
    Serial.println("Password: " + String(password));
    Serial.println("IP du serveur: " + serverIP.toString());

    server.on("/pressed", HTTP_POST, [](AsyncWebServerRequest *request){}, NULL,
      [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
        
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, data, len);
        
        if (error) {
            Serial.println("Erreur parsing JSON");
            request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid JSON\"}");
            return;
        }
        
        String espId = doc["id"] | "Inconnu";
        bool pressed = doc["pressed"] | false;
        
        String response = pressed ? "OUI" : "NON";
        String displayMsg = "ESP ID: " + espId + " - " + "\nButton Pressed: " + response;
        
        Serial.println("Recu de " + espId + ": Bouton " + response);
        showMessage(displayMsg);
        
        String jsonResponse = "{\"status\":\"success\",\"received\":\"" + response + "\"}";
        request->send(200, "application/json", jsonResponse);
    });

    server.on("/auth", HTTP_POST, [](AsyncWebServerRequest *request){}, NULL,
      [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
        
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, data, len);
        
        if (error) {
            Serial.println("JSON Parsing Error");
            request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid JSON\"}");
            return;
        }

        if (!doc.containsKey("id")) {
            request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Missing ID\"}");
            return;
        }
        
        String espId = doc["id"];

        Serial.println("Verification Request: " + espId);
        showMessage("Verification Request: " + espId + "\nBtnA=Accept BtnB=Reject");

        bool acceptConnection = false;
        bool buttonPressed = false;
        unsigned long startTime = millis();
        const unsigned long TIMEOUT = 1000;

        while (millis() - startTime < TIMEOUT) {
            M5.update();
            
            if (M5.BtnA.wasPressed()) {
                acceptConnection = true;
                buttonPressed = true;
                break;
            } else if (M5.BtnB.wasPressed()) {
                acceptConnection = false;
                buttonPressed = true;
                break;
            }
        }
        
        if (!buttonPressed) {
            Serial.println("Timeout - Connexion refusee pour " + espId);
            showMessage("Timeout - Refus: " + espId);
            request->send(403, "application/json", "{\"status\":\"error\",\"message\":\"Timeout\"}");
            return;
        }
        
        if (acceptConnection) {
            String token = "";
            bool deviceExists = false;
            
            for (int i = 0; i < deviceCount; i++) {
                if (authorizedDevices[i].id == espId) {
                    token = authorizedDevices[i].token;
                    deviceExists = true;
                    Serial.println("Appareil existant " + espId + " - Token existant: " + token);
                    showMessage("Deja enregistre: " + espId);
                    break;
                }
            }
            
            if (!deviceExists) {
                if (deviceCount >= MAX_DEVICES) {
                    Serial.println("Limite atteinte - Connexion refusee pour " + espId);
                    showMessage("Limite atteinte!");
                    request->send(503, "application/json", "{\"status\":\"error\",\"message\":\"Maximum devices reached\"}");
                    return;
                }
                
                for (int i = 0; i < 32; i++) {
                    token += String(random(0, 16), HEX);
                    if (i == 7 || i == 11 || i == 15 || i == 19) {
                        token += "-";
                    }
                }
                
                authorizedDevices[deviceCount].id = espId;
                authorizedDevices[deviceCount].token = token;
                deviceCount++;
                
                Serial.println("Nouvel appareil " + espId + " - Token: " + token);
                showMessage("Nouvel appareil: " + espId);
            }
            
            String jsonResponse = "{\"status\":\"success\",\"token\":\"" + token + "\"}";
            request->send(200, "application/json", jsonResponse);
        } else {
            Serial.println("Connexion refusee pour " + espId);
            showMessage("Refuse: " + espId);
            request->send(403, "application/json", "{\"status\":\"error\",\"message\":\"Connection rejected\"}");
        }
    });

    server.on("/temp", HTTP_POST, [](AsyncWebServerRequest *request){}, NULL,
      [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
        
        if (!request->hasHeader("Authorization")) {
            Serial.println("Missing Authorization header");
            request->send(401, "application/json", "{\"status\":\"error\",\"message\":\"Missing Authorization\"}");
            return;
        }
        
        String authHeader = request->getHeader("Authorization")->value();
        
        int separatorIndex = authHeader.indexOf(':');
        if (separatorIndex == -1) {
            Serial.println("Invalid Authorization format");
            request->send(401, "application/json", "{\"status\":\"error\",\"message\":\"Invalid Authorization format\"}");
            return;
        }
        
        String espId = authHeader.substring(0, separatorIndex);
        String token = authHeader.substring(separatorIndex + 1);
        
        bool authorized = false;
        int deviceIndex = -1;
        
        for (int i = 0; i < deviceCount; i++) {
            if (authorizedDevices[i].id == espId && authorizedDevices[i].token == token) {
                authorized = true;
                deviceIndex = i;
                break;
            }
        }

        if (!authorized) {
            Serial.println("Appareil non autorise: " + espId);
            showMessage("Non autorise: " + espId);
            request->send(403, "application/json", "{\"status\":\"error\",\"message\":\"Unauthorized\"}");
            return;
        }
        
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, data, len);
        
        if (error) {
            Serial.println("Erreur parsing JSON");
            request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid JSON\"}");
            return;
        }

        if (!doc.containsKey("temp")) {
            request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Missing Temp Field\"}");
            return;
        }
        
        String temp = doc["temp"];
        TEMP = temp.c_str();

        Serial.println("Temp de " + espId + ": " + temp);
        showMessage("Temp de " + espId + ": " + temp);
        
        String jsonResponse = "{\"status\":\"success\",\"temp\":\"" + temp + "\"}";
        request->send(200, "application/json", jsonResponse);
    });

    server.on("/temp", HTTP_GET, [](AsyncWebServerRequest *request){
        
        if (!request->hasHeader("Authorization")) {
            Serial.println("Missing Authorization header");
            request->send(401, "application/json", "{\"status\":\"error\",\"message\":\"Missing Authorization\"}");
            return;
        }
        
        String authHeader = request->getHeader("Authorization")->value();
        
        int separatorIndex = authHeader.indexOf(':');
        if (separatorIndex == -1) {
            Serial.println("Invalid Authorization format");
            request->send(401, "application/json", "{\"status\":\"error\",\"message\":\"Invalid Authorization format\"}");
            return;
        }
        
        String espId = authHeader.substring(0, separatorIndex);
        String token = authHeader.substring(separatorIndex + 1);
        
        bool authorized = false;
        int deviceIndex = -1;
        
        for (int i = 0; i < deviceCount; i++) {
            if (authorizedDevices[i].id == espId && authorizedDevices[i].token == token) {
                authorized = true;
                deviceIndex = i;
                break;
            }
        }

        if (!authorized) {
            Serial.println("Appareil non autorise: " + espId + ", Token: " + token);
            showMessage("Non autorise: " + espId);
            request->send(403, "application/json", "{\"status\":\"error\",\"message\":\"Unauthorized\"}");
            return;
        }

        Serial.println("Request Temp: " + espId);
        showMessage("Request Temp: " + espId);
        
        String jsonResponse = "{\"status\":\"success\",\"temp\":\"" + TEMP + "\"}";
        request->send(200, "application/json", jsonResponse);
    });

    server.on("/status", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(200, "application/json", "{\"status\":\"running\"}");
    });

    server.begin();
    
    showMessage("Serveur lance");
    Serial.println("Serveur lance et pret!");
}

void loop(){
    M5.update();
    
    static unsigned long lastUpdate = 0;
    if (millis() - lastUpdate > 100) {
        updateDisplay();
        lastUpdate = millis();
    }
}