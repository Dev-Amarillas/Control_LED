#include <WiFi.h>

// ======= CONFIGURACIÓN WiFi =======
const char *ssid = "IZZI-5A33";
const char *password = "MMZfEacL";

// ======= CONFIGURACIÓN DEL LED =======
const int led = 4;
WiFiServer server(80);

void setup() {
  Serial.begin(115200);
  pinMode(led, OUTPUT);
  digitalWrite(led, LOW);

  Serial.println();
  Serial.print("Conectando a ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n✅ WiFi conectado");
  Serial.print("🌐 IP del servidor: ");
  Serial.println(WiFi.localIP());

  server.begin();
}

void loop() {
  WiFiClient client = server.available();
  if (client) {
    Serial.println("💻 Nuevo cliente conectado");
    String currentLine = "";
    String header = "";

    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        header += c;

        if (c == '\n') {
          if (currentLine.length() == 0) {
            // ----- CONTROL LED -----
            if (header.indexOf("GET /ON") >= 0) {
              digitalWrite(led, HIGH);
            } else if (header.indexOf("GET /OFF") >= 0) {
              digitalWrite(led, LOW);
            }

            
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println("Connection: close");
            client.println();

            // ====== INTERFAZ HTML Y CSS ======
            client.println(R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Control LED Amarillas</title>
<style>
  body {
    margin: 0;
    font-family: 'Segoe UI', sans-serif;
    background: linear-gradient(145deg, #0d0d0d, #1a1a1a);
    color: white;
    text-align: center;
  }
  .container {
    padding: 30px;
  }
  h1 {
    font-size: 2em;
    color: #f0f0f0;
    margin-bottom: 10px;
  }
  .led-status {
    margin: 20px 0;
    font-size: 1.2em;
    color: #c0c0c0;
  }
  .btn {
    display: inline-block;
    padding: 15px 40px;
    margin: 15px;
    font-size: 1em;
    border: none;
    border-radius: 50px;
    cursor: pointer;
    transition: all 0.3s;
  }
  .btn-on {
    background: #333;
    color: #fefefe;
    box-shadow: 0 0 10px #444;
  }
  .btn-on:hover {
    
    background: #555;
  }
  .btn-off {
    background: #fefefe;
    color: #0d0d0d;
    box-shadow: 0 0 10px #fefefe;
    
  }
  .btn-off:hover {
    background: #c0c0c0;
  }
  footer {
    margin-top: 40px;
    color: #777;
    font-size: 0.8em;
  }
</style>
</head>
<body>
  <div class="container">
    <h1>💡Control LED</h1>
    <div class="led-status">
      Estado actual: <strong>)rawliteral");

            // Muestra el estado del LED
            if (digitalRead(led)) {
              client.println("Apagado</strong>");
            } else {
              client.println("Encendido</strong>");
            }

            // Botones
            client.println(R"rawliteral(
    </div>
    <a href="/ON"><button class="btn btn-on">Apagar</button></a>
    <a href="/OFF"><button class="btn btn-off">Encender</button></a>
    <footer>Dev Amarillas 💻</footer>
  </div>
</body>
</html>
)rawliteral");

            client.println();
            break;
          } else {
            currentLine = "";
          }
        } else if (c != '\r') {
          currentLine += c;
        }
      }
    }
    client.stop();
    Serial.println("🔌 Cliente desconectado\n");
  }
}
