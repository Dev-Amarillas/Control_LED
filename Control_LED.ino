#include <WiFi.h>

// ======= CONFIGURACIÓN WiFi =======
const char *ssid = "IZZI-5A33";
const char *password = "MMZfEacL";

// ======= CONFIGURACIÓN DE PINES =======
const int ledPin = 4;       // LED conectado al GPIO4
const int sensorPin = 33;   // LM35 conectado al GPIO33 (ADC válido)

// ======= SERVIDOR WEB =======
WiFiServer server(80);

// ======= VARIABLES =======
float temperatura = 0.0;
const float umbral = 30.0;
bool ledEncendido = false;

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, HIGH); // LED apagado al inicio (invertido)

  Serial.print("Conectando a WiFi ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n✅ Conectado al WiFi");
  Serial.print("🌐 IP del servidor: ");
  Serial.println(WiFi.localIP());

  server.begin();
}

void loop() {
  // === Lectura del sensor LM35 ===
  int lectura = analogRead(sensorPin);
  temperatura = (lectura * 3.3 / 4095.0) * 100.0;
  Serial.printf("🌡️ Temperatura actual: %.2f °C\n", temperatura);

  WiFiClient client = server.available();
  if (!client) return;

  String header = "";
  String currentLine = "";

  while (client.connected()) {
    if (client.available()) {
      char c = client.read();
      header += c;

      if (c == '\n') {
        // Fin del encabezado HTTP
        if (currentLine.length() == 0) {

          // 🔹 Endpoint /temp → devuelve solo la temperatura
          if (header.indexOf("GET /temp") >= 0) {
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/plain");
            client.println("Connection: close");
            client.println();
            client.printf("%.2f", temperatura);
            break;
          }

          // 🔹 Control LED
          if (header.indexOf("GET /ON") >= 0) {
            ledEncendido = true;
            digitalWrite(ledPin, LOW); // encendido
          } else if (header.indexOf("GET /OFF") >= 0) {
            ledEncendido = false;
            digitalWrite(ledPin, HIGH); // apagado
          }

          // 🔹 Página principal
          client.println("HTTP/1.1 200 OK");
          client.println("Content-type:text/html");
          client.println("Connection: close");
          client.println();

          client.println(R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="UTF-8">
<title>Monitoreo de temperatura - Amarillas</title>
<style>
  body { margin: 0; font-family: Arial; background: #0b1220; color: #fff; text-align: center; padding: 20px; }
  h1 { color: #5ec8f5; margin-bottom: 30px; }
  .temp-display { font-size: 80px; font-weight: bold; color: #ff4040; }
  .alert { margin: 10px 0; padding: 5px 15px; border-radius: 10px; display: inline-block; background: #ff4040; color: #fff; font-weight: bold; }
  .ok { background: #12b981; }
  .update-text { font-size: 14px; color: #aaa; margin-top: 10px; }
  .system-status { margin-top: 40px; text-align: left; display: inline-block; background: #111a2f; padding: 20px; border-radius: 10px; width: 360px; }
  .status-row { display: flex; justify-content: space-between; margin: 8px 0; font-size: 18px; }
  .status-label { color: #5ec8f5; font-weight: bold; }
  .status-value { color: #ff4040; font-weight: bold; }
  .status-ok { color: #12b981; }
  .buttons { margin-top: 20px; display: flex; gap: 10px; justify-content: center; }
  button { padding: 10px 20px; border: none; border-radius: 8px; cursor: pointer; font-size: 16px; font-weight: bold; }
  .btn-on { background: #12b981; color: #fff; }
  .btn-off { background: #1e90ff; color: #fff; }
  footer { margin-top: 40px; color: #777; font-size: 0.8em; }
</style>
<script>
  // 🔁 Actualiza la temperatura cada 5 segundos sin recargar
  setInterval(() => {
    fetch('/temp')
      .then(r => r.text())
      .then(temp => {
        document.getElementById('temp').innerHTML = temp + ' °C';
      });
  }, 5000);
</script>
</head>
<body>
  <h1>Monitoreo y control de temperatura</h1>
)rawliteral");

          client.printf("<div id='temp' class='temp-display'>%.1f °C</div>", temperatura);

          if (temperatura >= umbral)
            client.println("<div class='alert'>¡Temperatura ALTA!</div>");
          else
            client.println("<div class='alert ok'>Temperatura Normal</div>");

          client.println("<div class='update-text'>Actualización cada 5 seg</div>");
          client.println("<div class='system-status'>");

          client.println("<div class='status-row'><div class='status-label'>Estado LED</div>");
          if (ledEncendido)
            client.println("<div class='status-ok'>Encendido</div>");
          else
            client.println("<div class='status-value'>Apagado</div>");
          client.println("</div>");

          client.printf("<div class='status-row'><div class='status-label'>Umbral Alerta</div><div class='status-ok'>%.1f °C</div></div>", umbral);
          client.println("<div class='buttons'>");
          client.println("<a href='/ON'><button class='btn-on'>Encender LED</button></a>");
          client.println("<a href='/OFF'><button class='btn-off'>Apagar LED</button></a>");
          client.println("</div>");
          client.println("</div>");
          client.println("<footer>🌡️ Proyecto IoT Amarillas</footer>");
          client.println("</body></html>");
          client.println();
          break;
        } else currentLine = "";
      } else if (c != '\r') {
        currentLine += c;
      }
    }
  }
  client.stop();
  delay(500);
}
