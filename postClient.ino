#include "M5CoreS3.h" 
#include <WiFi.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <DHT.h> 

const char* ssid = "ESP32-Access-Point";
const char* password = "123456789";

const char* authUrl  = "http://192.168.4.1/auth";  // URL pour l'appairage
const char* serverUrl = "http://192.168.4.1/pressed"; 
const char* tempUrl = "http://192.168.4.1/temp";  // URL pour envoyer la météo

String Token = "";

bool Connection = true; 

unsigned long message_timestamp = 0; 
const unsigned long DISPLAY_DURATION = 5000;
bool is_message_displayed = false;

#define DHTPIN 16 
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE); 


void setup ()
{
    auto cfg = M5.config();
    M5.begin(cfg);
    Serial.begin(115200);

    dht.begin(); 
    
    // Initialisation écran
    M5.Display.setTextSize(2);
    M5.Display.setTextColor(WHITE);
    M5.Display.fillScreen(BLACK);
    M5.Display.setCursor(10, 10);
    M5.Display.println("Connexion WiFi...");

    WiFi.begin(ssid, password); 

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
        M5.Display.print(".");
    }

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
    doc["id"] = "SenderClient"; 
    doc["token"] = Token; 
    doc["pressed"] = true;
    
    String jsonString;
    serializeJson(doc, jsonString);
    
    int httpCode = http.POST(jsonString);
    
    M5.Display.fillScreen(BLACK);
    M5.Display.setCursor(10, 10);
    if(httpCode == 200) {
       M5.Display.println("Envoye OK");
    } else {
       M5.Display.printf("Erreur: %d", httpCode);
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
    doc["id"] = "SenderClient";
    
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

        M5.Display.setTextColor(GREEN);
        M5.Display.println("Succes !");
        Serial.println("Token recu: " + Token);
    } else {
        M5.Display.setTextColor(RED);
        M5.Display.printf("Echec: %d\n", httpResponseCode);
    }
    
    M5.Display.setTextColor(WHITE); 
    http.end();
    
    delay(2000); 
    M5.Display.fillScreen(BLACK); 
}


void postMeteo() 
{
    if(WiFi.status() != WL_CONNECTED) return;

    if (Token == "") {
        M5.Display.fillScreen(BLACK);
        M5.Display.setCursor(10, 10);
        M5.Display.setTextColor(RED);
        M5.Display.println("Besoin Auth d'abord!");
        delay(2000);
        M5.Display.fillScreen(BLACK);
        return;
    }
    
    M5.Display.fillScreen(BLACK);
    M5.Display.setCursor(10, 10);
    M5.Display.println("Recup Meteo...");

    
    float h = dht.readHumidity();
    float t = dht.readTemperature(); 

    
    
    if (isnan(h) || isnan(t)) {
        M5.Display.setCursor(10, 50);
        M5.Display.setTextColor(RED);
        M5.Display.println("Echec lecture DHT!");
        Serial.println("Failed to read from DHT sensor!"); 
        delay(2000);
        M5.Display.fillScreen(BLACK);
        M5.Display.setTextColor(WHITE);
        return;
    }

    
    Serial.printf("Temp: %.2f C, Hum: %.2f %%\n", t, h);
    
    M5.Display.printf("T: %.1f C, H: %.1f %%\n", t, h);
    
    
    JsonDocument doc;
    doc["temp"] = String(t);

    String jsonString;
    serializeJson(doc, jsonString);

    
    HTTPClient http;

    http.begin(tempUrl);
    String fullToken = "SenderClient:" + Token; 
    http.addHeader("Authorization", fullToken); 

    http.addHeader("Content-Type", "application/json");


    int httpResponseCode = http.POST(jsonString);

    M5.Display.setCursor(10, 100);
    if(httpResponseCode == 200) {
       M5.Display.setTextColor(GREEN);
       M5.Display.println("Envoye OK");
    } else {
       M5.Display.setTextColor(RED);
       M5.Display.printf("Erreur HTTP: %d", httpResponseCode);
       Serial.printf("Erreur HTTP: %d\n", httpResponseCode); // Affiche l'erreur HTTP dans le Moniteur Série
    }
    
    http.end();
    M5.Display.setTextColor(WHITE);
    delay(2000);
    M5.Display.fillScreen(BLACK);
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
      postMeteo();
    }
    delay(100);
  }
}