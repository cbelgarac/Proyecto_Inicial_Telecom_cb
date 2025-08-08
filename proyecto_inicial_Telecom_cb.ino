#include <WiFi.h>
#include <WebServer.h> 
#include "DHT.h"

#define DHTPIN 4  
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

const char* ssid = "S24 Ultra CABC";
const char* password = "hiwh70021";

WebServer server(80);

//almacenar los datos de medición
struct Measurement {
  String date;
  float temperature;
  float humidity;
};

Measurement measurements[10];
int measurementIndex = 0;

void setup() {
  Serial.begin(115200);
  dht.begin();

  WiFi.begin(ssid, password);
  
  Serial.println("Conectando a WiFi...");

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Intentando conectar...");
  }

  Serial.println("Conectado a la red WiFi");

  server.on("/dht", []() {
    float temp = dht.readTemperature();
    float hum = dht.readHumidity();
    String alertMessage = "";
    if (isnan(temp) || isnan(hum)) {
      server.send(500, "text/plain", "Error leyendo el sensor DHT11");
      return;
    }

    if (temp > 30) {
      alertMessage = "<p style='color:red;'>¡Alerta! Temperatura alta.</p>";
    } else if (temp < 15) {
      alertMessage = "<p style='color:blue;'>Temperatura baja.</p>";
    }
    
    if (hum > 70) {
      alertMessage += "<p style='color:red;'>¡Alerta! Humedad alta.</p>";
    } else if (hum < 30) {
      alertMessage += "<p style='color:blue;'>Humedad baja.</p>";
    }

    if (measurementIndex < 10) { // Limitar el número de mediciones almacenadas
      measurements[measurementIndex].date = getCurrentDate();
      measurements[measurementIndex].temperature = temp;
      measurements[measurementIndex].humidity = hum;
      measurementIndex++;
    } else {
      for (int i = 1; i < 10; i++) {
        measurements[i - 1] = measurements[i];
      }
      measurements[9].date = getCurrentDate();
      measurements[9].temperature = temp;
      measurements[9].humidity = hum;
    }

    String html = "<!DOCTYPE HTML><html lang='es'>";
    html += "<head>";
    html += "<meta charset='UTF-8'>";
    html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
    html += "<meta http-equiv='refresh' content='5'>";
    html += "<title>Estado del Tiempo</title>";
    html += "<style>";
    html += "body { font-family: Arial, sans-serif; margin: 0; padding: 0; display: flex; flex-direction: column; align-items: center; background-color: #f4f4f9; color: #333; }";
    html += ".container { text-align: center; padding: 20px; background-color: #; border-radius: 8px; box-shadow: 0 4px 8px rgba(0, 0, 0, 0.1); max-width: 400px; width: 100%; margin-top: 20px; }";
    html += "h1 { color: #2196F3; margin-bottom: 10px; }";
    html += "button { padding: 10px 20px; margin: 5px; font-size: 1em; border: none; border-radius: 5px; background-color: #2196F3; color: white; cursor: pointer; }";
    html += "button:hover { background-color: #0b7dda; }";
    html += "</style>";
    html += "</head>";
    html += "<body>";
    html += "<div class='container'>";
    html += "<h1>App que mide el estado del tiempo actual</h1>";
    html += "<h3>¡Bienvenido!</h3>";
    html += alertMessage;  // Mostrar alertas si los umbrales son excedidos
    html += "<p>Temperatura (°C): <strong>" + String(temp) + "</strong></p>";
    html += "<p>Humedad (%): <strong>" + String(hum) + "</strong></p>";
    html += "<button onclick='location.href=\"/download\"'>Descargar Reporte Histórico</button>";
    html += "<button onclick='location.href=\"/reset\"'>Reiniciar Sensor</button>";
    html += "</div>";
    html += "</body>";
    html += "</html>";
    server.send(200, "text/html", html);
  });

  server.on("/", []() {
    String message = "<h1>Servidor Web ESP32</h1>";
    message += "<p><a href=\"/dht\">Leer Temperatura y Humedad</a></p>";
    server.send(200, "text/html", message);
  });

  server.on("/download", HTTP_GET, []() {
    String report = "Fecha,Temperatura,Humedad\n";
    for (int i = 0; i < measurementIndex; i++) {
      report += measurements[i].date + "," + String(measurements[i].temperature) + "," + String(measurements[i].humidity) + "\n";
    }

    server.sendHeader("Content-Disposition", "attachment; filename=\"reporte_historico.csv\"");
    server.send(200, "text/csv", report);
  });

  server.on("/reset", HTTP_GET, []() {
    server.send(200, "text/html", "<p>Sensor reiniciado exitosamente.</p><a href='/'>Volver</a>");
    delay(1000);
    ESP.restart(); 
  });

  server.begin();
  Serial.println("Servidor iniciado y listo para recibir solicitudes.");
}

void loop() {
  server.handleClient();
}

String getCurrentDate() {
  time_t now;
  struct tm timeinfo;
  time(&now);
  localtime_r(&now, &timeinfo);
  char buffer[11];
  strftime(buffer, sizeof(buffer), "%Y-%m-%d", &timeinfo);
  return String(buffer);
}




