#include "M5CoreS3.h"
#include <WiFi.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>

const char* ssid = "ESP32-Access-Point";
const char* password = "123456789";

const char* authUrl  = "http://192.168.4.1/auth";  // URL pour l'appairage
const char* serverUrl = "http://192.168.4.1/pressed"; 
const char* meteoUrl = "http://192.168.4.1/temp";  // URL pour lire la météo

String Token = "";
String fullToken = ""; // Pour l'Authorization header

bool Connection = true; 

unsigned long message_timestamp = 0; 
const unsigned long DISPLAY_DURATION = 5000;
bool is_message_displayed = false;

void setup ()
{
    auto cfg = M5.config();
    M5.begin(cfg);
    Serial.begin(115200);

    // Initialisation écran
    M5.Display.setTextSize(2);
    M5.Display.setTextColor(WHITE);
    M5.Display.fillScreen(BLACK);
    M5.Display.setCursor(10, 10);
    M5.Display.println("Connexion WiFi...");

    WiFi.begin(ssid, password); 

    // CORRECTION WIFI : On attend ici avec des points
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
        M5.Display.print(".");
    }

    // Une fois sorti de la boucle, on est connecté
    Serial.println("\nWiFi Connecte !");
    M5.Display.fillScreen(BLACK);
    M5.Display.setCursor(10, 10);
    M5.Display.setTextColor(GREEN);
    M5.Display.println("WiFi OK !");
    M5.Display.setTextColor(WHITE);
    M5.Display.println("A: Auth | B: Meteo | C: Send");
    delay(2000); 
    M5.Display.fillScreen(BLACK);
}

void sendButtonPress() {
    if(WiFi.status() != WL_CONNECTED) return;

    // Optionnel : Vérifier si on est authentifié avant d'envoyer
    if (Token == "") {
        M5.Display.fillScreen(BLACK);
        M5.Display.setCursor(10, 10);
        M5.Display.setTextColor(RED);
        M5.Display.println("Besoin Auth d'abord!");
        delay(2000);
        M5.Display.fillScreen(BLACK);
        return;
    }

    HTTPClient http;
    http.begin(serverUrl);
    http.addHeader("Content-Type", "application/json");
    
    JsonDocument doc;
    doc["id"] = "ReceiverClient"; 
    doc["token"] = Token; // On envoie le token pour prouver qui on est
    doc["pressed"] = true;
    
    String jsonString;
    serializeJson(doc, jsonString);
    
    int httpCode = http.POST(jsonString);
    
    M5.Display.fillScreen(BLACK);
    M5.Display.setCursor(10, 10);
    if(httpCode == 200) {
       M5.Display.println("Envoye OK");
    } else {
        String response = http.getString();
        JsonDocument responseDoc; 
        deserializeJson(responseDoc, response);
        
        String message = responseDoc["message"];
        M5.Display.setTextColor(RED);
        M5.Display.printf("Echec: %s\n", message.c_str());
    }
    
    http.end();
    delay(1000);
    M5.Display.fillScreen(BLACK);
}

void authenticate() {
    if(WiFi.status() != WL_CONNECTED) {
          M5.Display.println("Err: Pas de WiFi");
          return;
    }

    M5.Display.fillScreen(BLACK);
    M5.Display.setCursor(10, 10);
    M5.Display.println("Appairage...");

    HTTPClient http;
    http.begin(authUrl);
    http.addHeader("Content-Type", "application/json");
    
    JsonDocument doc;
    doc["id"] = "ReceiverClient";
    
    String jsonString;
    serializeJson(doc, jsonString);
    
    int httpResponseCode = http.POST(jsonString);

    M5.Display.setCursor(10, 50);
    delay(1000);
    if (httpResponseCode == 200) {
        String response = http.getString();
        JsonDocument responseDoc; 
        deserializeJson(responseDoc, response);
        
        String t = responseDoc["token"];
        Token = t; 
        fullToken = "ReceiverClient:" + Token; // Mise à jour du fullToken avec le nouveau token

        String success = responseDoc["status"];

        M5.Display.setTextColor(GREEN);
        M5.Display.println(success);
        Serial.println("Token recu: " + Token);
    } else {
        String response = http.getString();
        JsonDocument responseDoc; 
        deserializeJson(responseDoc, response);
        
        String message = responseDoc["message"];
        M5.Display.setTextColor(RED);
        M5.Display.printf("Echec: %s\n", message.c_str());
    }
    
    M5.Display.setTextColor(WHITE); 
    http.end();
    
    delay(2000); // Pause pour laisser le temps de lire
    M5.Display.fillScreen(BLACK); 
}

void getMeteo() 
{
    if(WiFi.status() != WL_CONNECTED) return;

    M5.Display.fillScreen(BLACK);
    M5.Display.setCursor(10, 10);
    M5.Display.println("Recup Meteo...");

    HTTPClient http;
    http.begin(meteoUrl);
    http.addHeader("Authorization", fullToken); // Si le serveur nécessite une auth
    int httpResponseCode = http.GET();
    
    if (httpResponseCode == 200) {
        String payload = http.getString();
        
        JsonDocument doc; // DynamicJsonDocument n'est plus nécessaire avec ArduinoJson v7 (si tu l'utilises), sinon remet Dynamic
        deserializeJson(doc, payload);
        
        // On suppose que le serveur envoie des float ou int, on force le cast
        String temp = doc["temp"]; 
        
        M5.Display.fillScreen(BLACK);
        M5.Display.setCursor(10, 10);
        M5.Display.setTextColor(CYAN);
        M5.Display.println("--- METEO ---");
        M5.Display.setTextColor(WHITE);
        M5.Display.printf("Temp: %s", temp.c_str()); // %.1f pour un chiffre après la virgule

    } else {
        String response = http.getString();
        JsonDocument responseDoc; 
        deserializeJson(responseDoc, response);
        
        String message = responseDoc["message"];
        M5.Display.setTextColor(RED);
        M5.Display.printf("Echec: %s\n", message.c_str());
    }
    
    http.end();
}

void loop() 
{
  if (Connection){
    M5.update();
    if (M5.BtnC.wasPressed()) {
      sendButtonPress();
    } 
    else if (M5.BtnA.wasPressed()) {
      authenticate();
    } 
    else if (M5.BtnB.wasPressed()) {
      getMeteo();
    }
    delay(100);
  }
}