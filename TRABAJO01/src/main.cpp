#include <Arduino.h>      // Librería base de Arduino
#include <ESP8266WiFi.h>  // Librería para conexión WiFi
#include <PubSubClient.h> // Librería para comunicación MQTT
#include <Servo.h>        // Librería para servo motor

Servo miServo;

// ---------------- CONFIGURACIÓN WiFi ----------------
const char *ssid = "Inter2025";      // Nombre de la red WiFi
const char *password = "coki1245"; // Contraseña de la red WiFi

// ---------------- CONFIGURACIÓN MQTT ----------------
const char *mqtt_server = "broker.mqtt-dashboard.com"; // Dirección del broker MQTT
WiFiClient espclient;
PubSubClient client(espclient);
void callback(char *topic, byte *payload, unsigned int length);

// ---------------- PINES ----------------
const int sensorLluvia = A0; // Pin analógico del sensor de lluvia
const int PIN_SERVO = D1;    // Pin para control del servo motor

// ---------------- CONTROL DE TIEMPO ----------------
unsigned long ultimaEvaluacion = 0;          // Última evaluación del sensor
const unsigned long intervaloEvaluacion = 5000; // 5 segundos entre evaluaciones
unsigned long ultimoEnvioMQTT = 0;          // Último envío por MQTT
const unsigned long intervaloMQTT = 2000;    // 2 segundos entre envíos MQTT

// ---------------- VARIABLES GLOBALES ----------------
int valorMin = 600;          // valor minimo para activar el servo
int estado = 0;              // Estado actual del servo (0=izq, 1=der)
bool estadoSensor = false;   // false=seco (≥600), true=mojado (<600)

// ===========================================================
// FUNCIONES
// ===========================================================
void girarDerecha()
{
  miServo.write(180);
  Serial.println("SERVO: DERECHA (180°)");
  estado = 1;
}

void girarIzquierda()
{
  miServo.write(0);
  Serial.println("SERVO: IZQUIERDA (0°)");
  estado = 0;
}

// ===========================================================
// FUNCIÓN: callback()
// Se ejecuta cuando llega un mensaje MQTT
// ===========================================================
void callback(char *topic, byte *payload, unsigned int length)
{
  Serial.print("Mensaje MQTT en [");
  Serial.print(topic);
  Serial.print("]: ");

  String mensaje;
  for (unsigned int i = 0; i < length; i++)
    mensaje += (char)payload[i];

  mensaje.trim();
  Serial.println(mensaje);

  if (mensaje == "1")
  {
    Serial.println("-> MQTT: girando DERECHA");
    girarDerecha();
  }
  else if (mensaje == "0")
  {
    Serial.println("-> MQTT: girando IZQUIERDA");
    girarIzquierda();
  }
  else
  {
    Serial.println("-> MQTT: valor inválido");
  }
}

void conectarWiFi()
{
  Serial.print("Conectando a WiFi");
  WiFi.begin(ssid, password);

  int intentos = 0;
  while (WiFi.status() != WL_CONNECTED && intentos < 30)
  {
    delay(500);
    Serial.print(".");
    intentos++;
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println("WiFi conectado");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());

    // Configurar MQTT
    client.setServer(mqtt_server, 1883);
    client.setCallback(callback);
  }
  else
  {
    Serial.println("No se pudo conectar a WiFi");
  }
}

void reconnectMQTT()
{
  while (!client.connected())
  {
    Serial.print("Intentando conexión MQTT...");
    if (client.connect("ESP8266Kevin"))
    {
      Serial.println("Conectado!");
      client.subscribe("kevin/prueba");
      // Limpiar mensaje retenido: publicar 0 para quitar comandos antiguos
      client.publish("kevin/prueba", "0", true);
      Serial.println("MQTT: limpiando retained message");
    }
    else
    {
      Serial.print("Error MQTT, rc=");
      Serial.print(client.state());
      Serial.println(" - reintentando en 5s...");
      delay(5000);
    }
  }
}

// ===========================================================
// FUNCIÓN: setup()
// ===========================================================
void setup()
{
  Serial.begin(115200);
  miServo.attach(PIN_SERVO);
  miServo.write(0);
  ultimaEvaluacion = 0;
  estadoSensor = false;
  conectarWiFi();
}

// ===========================================================
// FUNCIÓN: loop()
// ===========================================================
void loop()
{
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("WiFi desconectado. Reintentando...");
    conectarWiFi();
    return;
  }

  // Mantener conexión MQTT (si está activo)
  if (!client.connected())
    reconnectMQTT();
  client.loop();

  // Leer sensor
  int valorLluvia = analogRead(sensorLluvia);
  Serial.print("Valor sensor lluvia: ");
  Serial.println(valorLluvia);

  unsigned long ahora = millis();

  // ===========================================================
  // 4. Envío de datos por MQTT (cada 2 segundos)
  // ===========================================================
  if (ahora - ultimoEnvioMQTT >= intervaloMQTT)
  {
    ultimoEnvioMQTT = ahora;

    // Publicar valor del sensor
    client.publish("kevin/valorLluvia", String(valorLluvia).c_str());

    // Publicar estado del servo
    client.publish("kevin/estadoServo", String(estado).c_str());

    Serial.println("MQTT: datos enviados (sensor=" + String(valorLluvia) + ", servo=" + String(estado) + ")");
  }

  // ===========================================================
  // 5. Control automático por sensor (evalúa cada 5 segundos)
  // ===========================================================
  if (ahora - ultimaEvaluacion >= intervaloEvaluacion)
  {
    ultimaEvaluacion = ahora;

    bool mojado = (valorLluvia < valorMin); // true si hay agua

    // Solo mover si cambió el estado del sensor
    if (mojado != estadoSensor)
    {
      if (mojado)
      {
        girarDerecha();
      }
      else
      {
        girarIzquierda();
      }
      estadoSensor = mojado;
    }
  }

  delay(50);
}
