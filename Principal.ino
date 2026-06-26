// ============================================================
//  Tte. Pas. I.C.E. Jonatan Jazael Ramirez Alarcon
//  Escuela Militar de Ingenieria
//  S.A.E.Ta. 2.0
//  Simulador Tactico FX-05 + Telemetria GNSS e IMU
//
//  Descripcion:
//    Firmware para el Simulador Avanzado de Entrenamiento Tactico
//    basado en ESP32. Controla un fusil FX-05 Xiuhcoatl,
//    adquiere telemetria GNSS (GPS) e inercial (IMU), y sirve una
//    interfaz web via WiFi para adiestramiento tactico.
//
//  Modulos principales:
//    - Almacenamiento LittleFS (recursos web, logs CSV)
//    - Autoprovisionamiento WiFi (WiFiManager portal cautivo)
//    - Servidor web HTTP (AsyncWebServer)
//    - Telemetria en tiempo real (WebSockets)
//    - Control de disparo (solenoide, laser, cargador SPI)
// ============================================================

// ============================================================
//  INCLUSION DE BIBLIOTECAS (Librerias necesarias)
// ============================================================

#include <SPI.h>              // Biblioteca para comunicacion SPI (Serial Peripheral Interface)
                              // Usada para comunicarse con la EEPROM del cargador

#include <WiFi.h>             // Biblioteca para gestion de conectividad WiFi en ESP32
                              // Permite configurar el ESP32 como estacion (STA) o punto de acceso

#include <WebServer.h>        // Biblioteca para crear servidor web HTTP en el ESP32
                              // Maneja peticiones GET, POST y sirve paginas web

#include <WebSocketsServer.h> // Biblioteca para comunicacion WebSocket (protocolo full-duplex)
                              // Permite transmision de datos en tiempo real sin recarga de pagina

#include <TinyGPS++.h>        // Biblioteca para parsear (interpretar) datos NMEA del GPS/GNSS
                              // Extrae latitud, longitud, velocidad, satelites, etc.

#include <LittleFS.h>         // Biblioteca para sistema de archivos LittleFS (Little File System)
                              // Sustituto mas eficiente que SPIFFS para almacenar archivos en flash

#include <esp_task_wdt.h>     // Biblioteca para el Watchdog Timer (perro guardian) del ESP32
                              // Reinicia el microcontrolador si se bloquea o cuelga

#include <WiFiManager.h>      // Biblioteca para autoconfiguracion WiFi via portal cautivo
                              // Crea un AP temporal para que el usuario configure credenciales

// --- Paginas web embebidas (PROGMEM) ---
// Estos archivos .h contienen las paginas HTML comprimidas o en crudo
// almacenadas en la memoria flash (PROGMEM) para ahorrar RAM
#include "Interfaz.h"         // Pagina principal del simulador (dashboard)
#include "Simulacion.h"       // Pagina de simulacion tactica en tiempo real
#include "Admin.h"            // Panel de administracion y configuracion

// ============================================================
//  CONSTANTES Y CONFIGURACION (Parametros del sistema)
// ============================================================

// --- UART2 (GNSS/GPS) ---
// Configuracion del puerto serial 2 para comunicarse con el modulo GPS/GNSS
static constexpr uint8_t  GPS_RX_PIN    = 16;      // Pin GPIO16: Recepcion de datos del GPS (RX)
static constexpr uint8_t  GPS_TX_PIN    = 17;      // Pin GPIO17: Transmision de datos al GPS (TX)
static constexpr uint32_t GPS_BAUD_RATE = 460800;  // Velocidad de comunicacion: 460800 baudios (alta velocidad para GPS de alta frecuencia)

// --- Watchdog ---
// Configuracion del temporizador de vigilancia para detectar bloqueos
static constexpr uint8_t  WDT_TIMEOUT_S = 15;      // Si el loop principal no responde en 15 segundos, se reinicia el ESP32

// --- Archivo CSV en LittleFS ---
// Ruta del archivo donde se guardan los logs de telemetria
static constexpr const char* CSV_FILE_PATH = "/datos.csv";  // Archivo CSV en la raiz del sistema de archivos

// --- Pines del blaster/simulador FX-05 ---
// Mapeo de pines GPIO para los componentes fisicos del simulador de fusil
static constexpr uint8_t PIN_CERROJO   = 4;   // GPIO4: Sensor del cerrojo (bolt) - INPUT_PULLUP
static constexpr uint8_t PIN_GATILLO   = 25;  // GPIO25: Sensor del gatillo (trigger) - INPUT_PULLUP
static constexpr uint8_t PIN_SEGURO    = 26;  // GPIO26: Selector de modo SEGURO (safe) - INPUT_PULLUP
static constexpr uint8_t PIN_RAFAGA    = 27;  // GPIO27: Selector de modo RAFAGA (burst/auto) - INPUT_PULLUP
static constexpr uint8_t PIN_LASER     = 13;  // GPIO13: Salida para activar el laser (simulacion de disparo)
static constexpr uint8_t PIN_SOLENOIDE = 14;  // GPIO14: Salida para activar el solenoide (retroceso simulado)
static constexpr uint8_t PIN_CS_EEPROM = 5;   // GPIO5: Chip Select para la EEPROM SPI del cargador

// --- Constantes logicas ---
static constexpr int   ESTADO_ACTIVO          = LOW;    // Logica negativa: los pines usan resistencias pull-up internas
                                                         // LOW = activo, HIGH = inactivo (mas seguro contra ruido electrico)
static constexpr uint8_t EEPROM_CMD_READ      = 0x03;   // Comando SPI estandar para leer datos de la EEPROM (0x03 = READ)
static constexpr uint8_t ID_CARGADOR_VALIDO   = 0xAA;   // ID magico (magic number) que identifica un cargador autentico

// --- Tiempos de disparo (ms) ---
static constexpr uint32_t DURACION_PULSO_DISPARO  = 50;   // Duracion del pulso del solenoide/laser en milisegundos (50ms = 0.05 segundos)
static constexpr uint32_t CADENCIA_AUTOMATICO_MS  = 100;  // Cadencia de fuego automatico: 1 disparo cada 100ms (600 RPM aprox)

// --- Debounce (filtrado de entrada) ---
// Tiempo de estabilizacion para eliminar rebotes mecanicos de los interruptores
static constexpr uint32_t DEBOUNCE_SELECTOR_MS    = 50;   // 50ms de estabilizacion para el selector de modo
static constexpr uint32_t DEBOUNCE_GATILLO_MS     = 25;   // 25ms de estabilizacion para el gatillo

// --- Periodo de telemetria (ms) ---
static constexpr uint32_t PERIODO_TELEMETRIA_MS   = 200;  // Enviar datos de telemetria cada 200ms (5 Hz)

// --- Modos de tiro ---
// Enumeracion que define los posibles estados del selector de disparo
enum ModoTiro : int8_t {
  MODO_SEGURO     = 0,   // El arma no puede disparar (seguro activado)
  MODO_AUTOMATICO = 1,   // Disparo continuo mientras se mantenga el gatillo (rafaga)
  MODO_REPETICION = 2,   // Disparo semiautomatico (un disparo por accion del gatillo)
  MODO_INICIAL    = -1   // Estado inicial antes de la primera lectura del selector
};

// ============================================================
//  OBJETOS GLOBALES (Instancias de clases principales)
// ============================================================

TinyGPSPlus       gpsParser;        // Objeto para parsear datos NMEA del modulo GPS/GNSS
WebServer         servidorHTTP(80); // Servidor web HTTP en el puerto estandar 80
WebSocketsServer  servidorWS(81);   // Servidor WebSocket en puerto 81 (comunicacion bidireccional en tiempo real)

// ============================================================
//  VARIABLES DE ESTADO - Sistema (Informacion general del sistema)
// ============================================================

static bool        sistemaListo       = false;   // Flag que indica si el sistema de archivos y red estan listos
static uint32_t    lineasOffline      = 0;       // Contador de lineas de telemetria guardadas sin conexion (buffer offline)
static unsigned long tiempoInicioMS   = 0;       // Timestamp de inicio del sistema (en milisegundos desde el encendido)
static unsigned long tiempoTTFF_MS    = 0;       // Time To First Fix: tiempo transcurrido hasta obtener la primera posicion GPS valida
static bool        fixObtenido        = false;   // Flag: true cuando se ha obtenido al menos un fix GPS valido
static char        tipoInicioGPS[12]  = "Cold";  // Tipo de inicio del GPS: Cold (frio), Warm (tibio), Hot (caliente)
static char        tipoAssistGPS[12]  = "NONE";  // Tipo de asistencia GPS: NONE, A-GPS, etc.

// ============================================================
//  VARIABLES DE ESTADO - Blaster / Disparo (Estado del simulador de fusil)
// ============================================================

static ModoTiro    modoTiroActual       = MODO_INICIAL;    // Modo leido directamente del hardware (sin filtrar)
static ModoTiro    modoTiroFiltrado     = MODO_INICIAL;    // Modo confirmado despues del debounce (estable)
static int         lecturaSelectorRaw   = -1;              // Ultima lectura cruda del selector (para debug)
static uint32_t    ultimoCambioSelector = 0;               // Timestamp del ultimo cambio detectado en el selector

static bool        estadoGatilloRaw       = false;   // Estado crudo del gatillo (sin filtrar)
static bool        estadoGatilloFiltrado  = false;   // Estado confirmado del gatillo despues del debounce
static bool        gatilloPrevioFiltrado  = false;   // Estado anterior del gatillo (para detectar flancos)
static uint32_t    ultimoCambioGatillo    = 0;       // Timestamp del ultimo cambio detectado en el gatillo

static uint32_t    tiempoUltimoDisparo  = 0;       // Timestamp del ultimo disparo realizado (para control de cadencia)
static uint32_t    tiempoInicioPulso    = 0;         // Timestamp cuando se inicio el pulso actual del solenoide
static bool        pulsoDisparoActivo   = false;     // Flag: true mientras el solenoide/laser estan activos
static uint32_t    contadorDisparos     = 0;         // Contador total de disparos realizados en la sesion
static bool        cargadorPresente     = false;     // Flag: true si hay un cargador autentico insertado

// ============================================================
//  VARIABLES DE ESTADO - Telemetria (Control de transmision de datos)
// ============================================================

static unsigned long ultimoEnvioTelem = 0;   // Timestamp del ultimo envio de telemetria via WebSocket

// ============================================================
//  FUNCIONES AUXILIARES - Formato y conversiones
// ============================================================

/**
 * @brief Convierte un modo de tiro a su representacion en texto.
 *        Funcion util para logging y envio de datos JSON al dashboard web.
 * @param modo Valor del enum ModoTiro.
 * @return Cadena descriptiva del modo (SEGURO, AUTOMATICO, REPETICION o INIT).
 */
static const char* modoATexto(ModoTiro modo) {
  switch (modo) {
    case MODO_SEGURO:     return "SEGURO";      // Modo seguro: el arma no dispara
    case MODO_AUTOMATICO: return "AUTOMATICO";  // Modo rafaga: disparo continuo
    case MODO_REPETICION: return "REPETICION";  // Modo semiautomatico: un disparo por gatillazo
    default:              return "INIT";        // Estado inicial antes de la primera lectura
  }
}

// ============================================================
//  FUNCIONES - Almacenamiento (LittleFS)
// ============================================================

/**
 * @brief Inicializa el sistema de archivos LittleFS.
 *        Crea el archivo CSV con encabezados si no existe.
 *        LittleFS es mas robusto y eficiente que SPIFFS para la memoria flash del ESP32.
 * @return true si la inicializacion fue exitosa, false si hubo error.
 */
static bool inicializarFS() {
  // Intentar montar el sistema de archivos. El parametro 'true' formatea si falla el montaje.
  if (!LittleFS.begin(true)) {
    Serial.println("[FS] ERROR: No se pudo montar LittleFS");
    return false;
  }

  // Verificar si el archivo CSV de logs ya existe
  if (!LittleFS.exists(CSV_FILE_PATH)) {
    // Crear el archivo CSV con los encabezados de las columnas
    File archivo = LittleFS.open(CSV_FILE_PATH, "w");  // "w" = write (sobrescribe/crea)
    if (!archivo) {
      Serial.println("[FS] ERROR: No se pudo crear el CSV");
      return false;
    }
    // Escribir la linea de encabezados del CSV
    // Formato: Fecha, Hora, Fix GPS, Latitud, Longitud, Altitud, Velocidad, Satelites, HDOP, TTFF, Tipo inicio, Asistencia
    archivo.println("Fecha,Hora,Fix,Lat,Lon,Alt,Vel,Sats,HDOP,TTFF,Start,Assist");
    archivo.close();
    Serial.println("[FS] Archivo CSV creado con encabezados");
  }

  Serial.println("[FS] LittleFS montado correctamente");
  return true;
}

/**
 * @brief Agrega una linea al archivo CSV de logs.
 *        Se usa para guardar telemetria GNSS de forma persistente.
 * @param linea Datos en formato CSV a escribir (sin el salto de linea, se anade automaticamente).
 */
static void escribirLineaCSV(const String& linea) {
  if (!sistemaListo) return;  // No escribir si el sistema no esta listo

  // Abrir el archivo en modo append ("a") para agregar al final sin borrar
  File archivo = LittleFS.open(CSV_FILE_PATH, "a");
  if (!archivo) {
    Serial.println("[FS] ADVERTENCIA: No se pudo abrir CSV para escritura");
    return;
  }
  archivo.println(linea);  // Escribir la linea con salto de linea automatico
  archivo.close();         // Cerrar el archivo para guardar cambios en flash
}

// ============================================================
//  FUNCIONES - Comunicacion WebSocket
// ============================================================

/**
 * @brief Transmite un mensaje JSON a todos los clientes WebSocket conectados.
 *        El protocolo WebSocket permite comunicacion bidireccional en tiempo real
 *        sin necesidad de que el cliente haga polling (sondeo constante).
 * @param mensaje Cadena JSON a transmitir a todos los clientes conectados.
 */
static void broadcastWS(const char* mensaje) {
  // Solo transmitir si hay al menos un cliente conectado (ahorro de recursos)
  if (servidorWS.connectedClients() > 0) {
    servidorWS.broadcastTXT(mensaje);  // Enviar mensaje de texto a todos los clientes
  }
}

/**
 * @brief Envio periodico de telemetria GNSS al dashboard web.
 *        Se transmite como cadena formateada: GNSS:sats|fix|valid|lat|lon|hdop|vel
 *        Este formato es compacto y facil de parsear en JavaScript del lado del cliente.
 */
static void enviarTelemetriaGNSS() {
  // Si no hay datos GPS validos y tampoco hay satelites visibles, no enviar nada
  if (!gpsParser.location.isValid() && gpsParser.satellites.value() == 0) {
    return;  // Sin datos utiles aun, evitar enviar basura
  }

  char buffer[160];  // Buffer para construir el mensaje (suficiente para los datos GPS)
  // Formato: GNSS:satelites|fix_valido|flag_valid|latitud|longitud|hdop|velocidad_kmh
  snprintf(buffer, sizeof(buffer),
           "GNSS:%d|%d|%d|%.6f|%.6f|%.2f|%.1f",
           gpsParser.satellites.value(),          // 0 - Numero de satelites visibles
           gpsParser.location.isValid() ? 1 : 0,   // 1 - Fix valido (1=si, 0=no)
           gpsParser.location.isValid() ? 1 : 0,   // 2 - Flag valid (compatibilidad con dashboard)
           gpsParser.location.lat(),               // 3 - Latitud en grados decimales (6 decimales = ~11cm precision)
           gpsParser.location.lng(),               // 4 - Longitud en grados decimales
           gpsParser.hdop.hdop(),                  // 5 - HDOP (Horizontal Dilution of Precision): precision horizontal
           gpsParser.speed.kmph());                // 6 - Velocidad en km/h

  broadcastWS(buffer);  // Enviar a todos los clientes WebSocket conectados
}

/**
 * @brief Envio periodico de telemetria IMU (Pitch|Roll|Yaw).
 *        IMU = Inertial Measurement Unit (Unidad de Medicion Inercial).
 *        Mide orientacion y movimiento del fusil.
 * @note  Placeholder: reemplazar con lectura real del sensor inercial cuando se integre.
 *        Actualmente envia valores 0.0 como placeholder para mantener compatibilidad del dashboard.
 */
static void enviarTelemetriaIMU() {
  // TODO: Integrar lectura real del sensor IMU (MPU6050/9250, BNO055, etc.)
  // Por ahora se envia placeholder para que el dashboard mantenga compatibilidad
  // Ejemplo real de implementacion futura:
  //   float pitch = imu.getPitch();  // Inclinacion hacia arriba/abajo (cabeceo)
  //   float roll  = imu.getRoll();   // Inclinacion lateral (alabeo)
  //   float yaw   = imu.getYaw();    // Orientacion en el plano horizontal (guiinada)
  //   snprintf(buffer, sizeof(buffer), "IMU:%.1f|%.1f|%.1f", pitch, roll, yaw);

  char buffer[64];
  snprintf(buffer, sizeof(buffer), "IMU:0.0|0.0|0.0");  // Placeholder: pitch=0, roll=0, yaw=0
  broadcastWS(buffer);  // Enviar datos IMU a los clientes
}

/**
 * @brief Notifica a todos los clientes el estado actual del blaster (simulador).
 *        Envia un objeto JSON con el modo de tiro, contador de disparos y estado del cargador.
 */
static void enviarEstadoBlaster() {
  char buffer[200];  // Buffer para el JSON
  // Construir objeto JSON con el estado completo del simulador
  snprintf(buffer, sizeof(buffer),
           "{\"evt\":\"blaster\",\"modo\":\"%s\",\"disparos\":%u,\"cargador\":%s}",
           modoATexto(modoTiroFiltrado),           // Modo actual en texto (SEGURO, AUTOMATICO, REPETICION)
           contadorDisparos,                       // Total de disparos realizados
           cargadorPresente ? "true" : "false");   // Estado del cargador (true=presente, false=ausente)
  broadcastWS(buffer);  // Difundir a todos los clientes conectados
}

/**
 * @brief Notifica un disparo individual a los clientes conectados.
 *        Se llama cada vez que se realiza un disparo exitoso.
 * @param hayCargador true si el cargador estaba presente al disparar (afecta si se activa el laser).
 */
static void notificarDisparo(bool hayCargador) {
  char buffer[120];
  // JSON con evento de disparo: numero de disparo y estado del cargador
  snprintf(buffer, sizeof(buffer),
           "{\"evt\":\"disparo\",\"n\":%u,\"cargador\":%s}",
           contadorDisparos,                       // Numero de disparo actual
           hayCargador ? "true" : "false");       // Estado del cargador durante el disparo
  broadcastWS(buffer);  // Notificar a todos los clientes WebSocket
}

// ============================================================
//  FUNCIONES - Hardware del Blaster (Control fisico del simulador)
// ============================================================

/**
 * @brief Verifica la presencia del cargador via comunicacion SPI con EEPROM.
 *        El cargador tiene una EEPROM que almacena un ID unico.
 *        Se lee el primer byte para verificar si es un cargador valido.
 * @return true si el cargador tiene el ID magico valido (0xAA), false si no hay cargador o es invalido.
 */
static bool verificarCargador() {
  // Activar el chip select (CS) bajando el pin a LOW para seleccionar el dispositivo SPI
  digitalWrite(PIN_CS_EEPROM, LOW);

  // Enviar comando de lectura (0x03) seguido de la direccion de memoria (0x0000)
  SPI.transfer(EEPROM_CMD_READ);   // Comando READ
  SPI.transfer(0x00);              // Direccion alta (byte alto)
  SPI.transfer(0x00);              // Direccion baja (byte bajo)

  // Leer el byte de datos de la direccion 0x0000 de la EEPROM
  // Se envia un byte dummy (0x00) para generar los pulsos de reloj y recibir datos
  uint8_t idLeido = SPI.transfer(0x00);

  // Desactivar el chip select (CS) subiendo el pin a HIGH para liberar el bus SPI
  digitalWrite(PIN_CS_EEPROM, HIGH);

  // Comparar el ID leido con el ID magico esperado (0xAA = 170 en decimal)
  return (idLeido == ID_CARGADOR_VALIDO);
}

/**
 * @brief Activa el solenoide de disparo y el laser (si hay cargador valido).
 *        El solenoide simula el retroceso/recoil del fusil.
 *        El laser simula el rayo de disparo (solo si hay cargador autentico).
 * @param hayCargador Indica si el cargador esta presente para activar el laser.
 * @param tiempoActual Valor actual de millis() para marcar el inicio del pulso.
 */
static void iniciarDisparo(bool hayCargador, uint32_t tiempoActual) {
  // Activar el solenoide (HIGH = encendido) para simular el retroceso
  digitalWrite(PIN_SOLENOIDE, HIGH);

  // Activar el laser solo si hay un cargador valido insertado
  if (hayCargador) {
    digitalWrite(PIN_LASER, HIGH);
  }

  // Marcar que hay un pulso de disparo activo y registrar el tiempo de inicio
  pulsoDisparoActivo = true;
  tiempoInicioPulso  = tiempoActual;
  contadorDisparos++;  // Incrementar el contador total de disparos

  // Notificar a los clientes WebSocket que ocurrio un disparo
  notificarDisparo(hayCargador);

  // Imprimir informacion del disparo en el monitor serial para debug
  Serial.printf("[DISPARO] #%u | Cargador: %s | Modo: %s\n",
                contadorDisparos,
                hayCargador ? "OK" : "RETIRADO",  // OK si hay cargador, RETIRADO si no
                modoATexto(modoTiroFiltrado));     // Modo de tiro actual
}

/**
 * @brief Finaliza el pulso de disparo apagando solenoide y laser.
 *        Se llama automaticamente despues de DURACION_PULSO_DISPARO milisegundos.
 */
static void finalizarPulsoDisparo() {
  digitalWrite(PIN_SOLENOIDE, LOW);  // Apagar solenoide (retroceso)
  digitalWrite(PIN_LASER, LOW);      // Apagar laser (rayo de disparo)
  pulsoDisparoActivo = false;        // Marcar que ya no hay pulso activo
}

/**
 * @brief Lee el modo del selector de tiro de los pines fisicos.
 *        El selector tiene 3 posiciones: SEGURO, AUTOMATICO (rafaga), REPETICION (semiautomatico).
 *        Usa logica negativa (LOW = activo) con resistencias pull-up internas.
 * @return ModoTiro actual leido del hardware (sin filtrar por debounce).
 */
static ModoTiro leerModoSelector() {
  // Leer el estado de los pines del selector
  bool seguroActivo = (digitalRead(PIN_SEGURO) == ESTADO_ACTIVO);  // LOW = modo seguro activo
  bool rafagaActiva = (digitalRead(PIN_RAFAGA) == ESTADO_ACTIVO);  // LOW = modo rafaga activo

  // Determinar el modo segun cual pin esta activo (LOW)
  if (seguroActivo) return MODO_SEGURO;      // Prioridad: si el seguro esta activo, siempre es SEGURO
  if (rafagaActiva) return MODO_AUTOMATICO;  // Si rafaga esta activo, es modo AUTOMATICO
  return MODO_REPETICION;                     // Si ninguno esta activo, es modo REPETICION (semiautomatico)
}

// ============================================================
//  FUNCIONES - Manejadores del Servidor HTTP (Rutas web y APIs)
// ============================================================

/**
 * @brief Manejador para la pagina principal (raiz del sitio).
 *        Sirve el archivo HTML embebido en PROGMEM (index_html).
 */
static void handlePaginaPrincipal() {
  // send_P envia datos desde PROGMEM (flash) en lugar de RAM, ahorrando memoria
  servidorHTTP.send_P(200, "text/html", index_html);  // 200 = OK, tipo text/html
}

/**
 * @brief Manejador para la pagina de simulacion tactica.
 *        Dashboard en tiempo real con mapa, telemetria y estado del blaster.
 */
static void handlePaginaSimulacion() {
  servidorHTTP.send_P(200, "text/html", simulacion_html);  // Sirve simulacion.html desde PROGMEM
}

/**
 * @brief Manejador para el panel de administracion.
 *        Permite configurar WiFi, ver logs y gestionar el sistema.
 */
static void handlePaginaAdmin() {
  servidorHTTP.send_P(200, "text/html", admin_html);  // Sirve admin.html desde PROGMEM
}

/**
 * @brief API REST: Devuelve informacion del sistema en formato JSON.
 *        Endpoint: GET /api/sysinfo
 *        Datos: MAC address, IP local, RAM libre, tiempo de actividad (uptime).
 */
static void handleAPISysInfo() {
  char buffer[256];  // Buffer para construir el JSON
  // Formato JSON con informacion del sistema
  snprintf(buffer, sizeof(buffer),
           "{\"mac\":\"%s\",\"ip\":\"%s\",\"ram\":%u,\"uptime\":\"%lu min\"}",
           WiFi.macAddress().c_str(),           // Direccion MAC del ESP32
           WiFi.localIP().toString().c_str(),   // Direccion IP asignada por el router
           ESP.getFreeHeap(),                    // Memoria RAM libre en bytes
           millis() / 60000UL);                  // Tiempo de actividad en minutos (60000ms = 1 min)
  servidorHTTP.send(200, "application/json", buffer);  // Enviar respuesta JSON con codigo 200 OK
}

/**
 * @brief API REST: Guarda nuevas credenciales WiFi usando WiFiManager.
 *        Endpoint: POST /api/setwifi?ssid=NOMBRE&pass=CONTRASENA
 *        Reinicia el ESP32 para aplicar los cambios.
 * @note  Usa WiFiManager en lugar de WiFi.begin() para persistencia en EEPROM/flash.
 *        WiFiManager guarda las credenciales de forma permanente en la memoria del ESP32.
 */
static void handleAPISetWifi() {
  // Validar que se recibieron los parametros necesarios
  if (!servidorHTTP.hasArg("ssid") || !servidorHTTP.hasArg("pass")) {
    servidorHTTP.send(400, "text/plain", "Faltan parametros: ssid y pass requeridos");
    return;  // 400 = Bad Request (peticion mal formada)
  }

  // Extraer los parametros de la URL (query string)
  String nuevoSSID = servidorHTTP.arg("ssid");  // Nombre de la red WiFi
  String nuevoPASS = servidorHTTP.arg("pass");  // Contrasena de la red WiFi

  // Confirmar recepcion antes de reiniciar
  servidorHTTP.send(200, "text/plain", "OK - Reiniciando...");
  delay(500);  // Pequena pausa para que el cliente reciba la respuesta

  // Crear instancia de WiFiManager para persistir las credenciales
  WiFiManager wm;
  // Crear parametros personalizados para WiFiManager
  WiFiManagerParameter customSSID("ssid", "SSID", nuevoSSID.c_str(), 32);   // Max 32 caracteres
  WiFiManagerParameter customPASS("pass", "Password", nuevoPASS.c_str(), 64); // Max 64 caracteres

  wm.addParameter(&customSSID);  // Agregar parametro SSID
  wm.addParameter(&customPASS);  // Agregar parametro Password

  // Configurar y guardar las nuevas credenciales
  wm.setConfigPortalTimeout(10);  // Timeout de 10 segundos para el portal de configuracion
  wm.startConfigPortal("FX-05_Configuracion");  // Iniciar portal con nombre del AP

  // Intentar conectar con las nuevas credenciales
  WiFi.begin(nuevoSSID.c_str(), nuevoPASS.c_str());
  delay(2000);  // Esperar 2 segundos para iniciar la conexion
  ESP.restart();  // Reiniciar el ESP32 para aplicar cambios completamente
}

/**
 * @brief Configura todas las rutas (endpoints) del servidor HTTP y arranca el servicio.
 *        Define que funcion maneja cada URL y que tipo de peticion acepta.
 */
static void configurarServidorWeb() {
  // --- Paginas principales (rutas GET) ---
  servidorHTTP.on("/",           HTTP_GET, handlePaginaPrincipal);    // Pagina principal (dashboard)
  servidorHTTP.on("/simulacion", HTTP_GET, handlePaginaSimulacion);  // Pagina de simulacion tactica
  servidorHTTP.on("/admin",      HTTP_GET, handlePaginaAdmin);       // Panel de administracion

  // --- APIs REST (endpoints de programacion) ---
  servidorHTTP.on("/api/sysinfo", HTTP_GET, handleAPISysInfo);  // Info del sistema (JSON)
  servidorHTTP.on("/api/setwifi", HTTP_POST, handleAPISetWifi); // Cambiar credenciales WiFi

  // --- Recursos estaticos desde LittleFS (archivos que se sirven tal cual) ---
  servidorHTTP.serveStatic("/escudo.png",   LittleFS, "/escudo.png");   // Imagen del escudo/insignia
  servidorHTTP.serveStatic("/leaflet.css",  LittleFS, "/leaflet.css");  // CSS de la libreria de mapas Leaflet
  servidorHTTP.serveStatic("/leaflet.js",   LittleFS, "/leaflet.js");   // JavaScript de Leaflet (mapas)
  servidorHTTP.serveStatic("/mqtt.min.js",  LittleFS, "/mqtt.min.js");  // Cliente MQTT para conectividad adicional
  servidorHTTP.serveStatic("/tiles",        LittleFS, "/tiles");        // Tiles/capas del mapa offline

  servidorHTTP.begin();  // Iniciar el servidor HTTP
  Serial.println("[HTTP] Servidor web iniciado en puerto 80");
}

// ============================================================
//  FUNCIONES - Eventos WebSocket (Comunicacion bidireccional)
// ============================================================

/**
 * @brief Manejador de eventos WebSocket (conexion, desconexion, mensajes).
 *        WebSocket permite comunicacion en tiempo real entre el ESP32 y el navegador web.
 * @param num Numero identificador del cliente (conexion).
 * @param tipo Tipo de evento (conectado, desconectado, mensaje de texto, etc.).
 * @param payload Datos recibidos (en caso de mensaje).
 * @param longitud Longitud de los datos recibidos.
 */
static void manejadorEventosWS(uint8_t num, WStype_t tipo, uint8_t* payload, size_t longitud) {
  switch (tipo) {
    case WStype_CONNECTED: {
      // Evento: Un nuevo cliente se ha conectado al WebSocket
      IPAddress ip = servidorWS.remoteIP(num);  // Obtener IP del cliente
      Serial.printf("[WS] Cliente #%u conectado desde %s\n", num, ip.toString().c_str());
      // Enviar el estado actual del blaster al nuevo cliente para sincronizar
      enviarEstadoBlaster();
      break;
    }

    case WStype_DISCONNECTED:
      // Evento: Un cliente se ha desconectado del WebSocket
      Serial.printf("[WS] Cliente #%u desconectado\n", num);
      break;

    case WStype_TEXT: {
      // Evento: Se recibio un mensaje de texto del cliente
      String mensaje = String((char*)payload);  // Convertir payload a String
      Serial.printf("[WS] Mensaje de #%u: %s\n", num, mensaje.c_str());

      // Procesar comandos especificos enviados desde el cliente web
      if (mensaje.startsWith("MATRICULA:")) {
        // Comando: Autenticacion de tirador existente
        String matricula = mensaje.substring(10);  // Extraer la matricula (despues de "MATRICULA:")
        Serial.printf("[AUTH] Tirador autenticado: %s\n", matricula.c_str());
      }
      else if (mensaje.startsWith("NUEVO_TIRADOR:")) {
        // Comando: Registro de nuevo tirador
        String datos = mensaje.substring(14);  // Extraer datos del nuevo tirador
        Serial.printf("[AUTH] Nuevo tirador registrado: %s\n", datos.c_str());
      }
      break;
    }

    default:
      // Otros tipos de eventos (binarios, ping, pong, etc.) - no se procesan
      break;
  }
}

// ============================================================
//  FUNCIONES - Tareas periodicas del loop (Logica del sistema)
// ============================================================

/**
 * @brief Tarea 1: Procesa datos entrantes del modulo GNSS via Serial2.
 *        Lee byte por byte del puerto serial del GPS y los alimenta al parser NMEA.
 *        El parser TinyGPS++ decodifica las sentencias NMEA y extrae coordenadas, velocidad, etc.
 */
static void tareaProcesarGNSS() {
  // Mientras haya datos disponibles en el buffer del puerto serial 2 (GPS)
  while (Serial2.available()) {
    gpsParser.encode(Serial2.read());  // Leer un byte y pasarlo al parser NMEA
  }

  // Registrar TTFF (Time To First Fix): tiempo hasta obtener la primera posicion valida
  if (!fixObtenido && gpsParser.location.isValid()) {
    fixObtenido   = true;                           // Marcar que ya se obtuvo el primer fix
    tiempoTTFF_MS = millis() - tiempoInicioMS;      // Calcular tiempo transcurrido desde el inicio
    Serial.printf("[GNSS] Fix obtenido! TTFF: %lu ms\n", tiempoTTFF_MS);
  }
}

/**
 * @brief Tarea 2: Controla la duracion del pulso de disparo (solenoide/laser).
 *        Apaga los actuadores (solenoide y laser) despues de DURACION_PULSO_DISPARO ms.
 *        Esto evita que el solenoide se quede encendido permanentemente.
 * @param tiempoActual Valor actual de millis() para comparar con el tiempo de inicio del pulso.
 */
static void tareaGestionarPulsoDisparo(uint32_t tiempoActual) {
  // Si hay un pulso activo y ya paso el tiempo de duracion definido
  if (pulsoDisparoActivo && (tiempoActual - tiempoInicioPulso >= DURACION_PULSO_DISPARO)) {
    finalizarPulsoDisparo();  // Apagar solenoide y laser
  }
}

/**
 * @brief Tarea 3: Lee y filtra (debounce) el selector de modo de tiro.
 *        El debounce evita que los rebotes mecanicos del interruptor causen lecturas falsas.
 *        Solo notifica cambios cuando la lectura es estable por DEBOUNCE_SELECTOR_MS.
 * @param tiempoActual Valor actual de millis() para el calculo del tiempo de estabilizacion.
 * @return true si el modo cambio y se debe procesar, false si no hubo cambio estable.
 */
static bool tareaFiltrarSelector(uint32_t tiempoActual) {
  ModoTiro modoLeido = leerModoSelector();  // Leer el estado actual del hardware

  // Si el modo leido es diferente al anterior, registrar el cambio pero no confirmarlo aun
  if (modoLeido != modoTiroActual) {
    modoTiroActual       = modoLeido;           // Actualizar el modo actual (lectura cruda)
    ultimoCambioSelector = tiempoActual;        // Registrar el tiempo del cambio
    return false;  // Aun no es estable, esperar el tiempo de debounce
  }

  // Si el modo ha sido estable durante el tiempo de debounce y es diferente al filtrado
  if ((tiempoActual - ultimoCambioSelector >= DEBOUNCE_SELECTOR_MS) &&
      (modoLeido != modoTiroFiltrado)) {
    modoTiroFiltrado = modoLeido;  // Confirmar el nuevo modo (filtrado)
    Serial.printf("[BLASTER] Modo cambiado a: %s\n", modoATexto(modoTiroFiltrado));
    enviarEstadoBlaster();  // Notificar a los clientes WebSocket del cambio de modo
    return true;  // Indicar que hubo un cambio confirmado
  }

  return false;  // No hubo cambio estable
}

/**
 * @brief Tarea 4: Lee y filtra (debounce) el gatillo.
 *        Similar al debounce del selector, pero con tiempo diferente (mas rapido).
 * @param tiempoActual Valor actual de millis().
 * @return true si el estado del gatillo es estable y activo (presionado), false en caso contrario.
 */
static bool tareaFiltrarGatillo(uint32_t tiempoActual) {
  // Leer el estado actual del gatillo (LOW = presionado, HIGH = liberado)
  bool gatilloLeido = (digitalRead(PIN_GATILLO) == ESTADO_ACTIVO);

  // Si el estado cambio, registrar el tiempo pero no confirmar aun
  if (gatilloLeido != estadoGatilloRaw) {
    estadoGatilloRaw    = gatilloLeido;      // Actualizar estado crudo
    ultimoCambioGatillo = tiempoActual;      // Registrar tiempo del cambio
    return false;  // Aun no estable, esperar debounce
  }

  // Si ha sido estable durante el tiempo de debounce, confirmar el estado
  if (tiempoActual - ultimoCambioGatillo >= DEBOUNCE_GATILLO_MS) {
    estadoGatilloFiltrado = gatilloLeido;  // Confirmar estado filtrado
  }

  return estadoGatilloFiltrado;  // Devolver el estado confirmado (true = presionado)
}

/**
 * @brief Tarea 5: Logica principal de disparo.
 *        Verifica todas las condiciones de seguridad y ejecuta el disparo si aplica.
 *        Condiciones necesarias:
 *        - Modo NO es SEGURO
 *        - Cerrojo cerrado
 *        - Gatillo presionado
 *        - No hay pulso de disparo activo (evitar disparos simultaneos)
 *        - Gatillo acaba de ser presionado (flanco ascendente, para semiautomatico)
 * @param cerrojoCerrado Estado del cerrojo (true = cerrado, false = abierto).
 * @param gatilloPresionado Estado filtrado del gatillo (true = presionado).
 * @param tiempoActual Valor actual de millis().
 */
static void tareaLogicaDisparo(bool cerrojoCerrado, bool gatilloPresionado, uint32_t tiempoActual) {
  // Detectar flanco ascendente del gatillo (cambio de no presionado a presionado)
  // Esto es crucial para el modo semiautomatico (un disparo por accion del gatillo)
  bool flancoGatillo = gatilloPresionado && !gatilloPrevioFiltrado;

  // Verificar todas las condiciones de seguridad para permitir el disparo
  if (modoTiroFiltrado != MODO_SEGURO &&  // El seguro no esta activado
      cerrojoCerrado &&                      // El cerrojo esta cerrado (arma lista)
      gatilloPresionado &&                   // El gatillo esta presionado
      !pulsoDisparoActivo &&                 // No hay un disparo en curso
      flancoGatillo) {                       // Es un nuevo gatillazo (flanco ascendente)

    // Verificar si hay un cargador autentico presente
    bool hayCargador = verificarCargador();
    // Iniciar el disparo (activar solenoide y laser si aplica)
    iniciarDisparo(hayCargador, tiempoActual);
  }

  // Guardar el estado actual del gatillo para detectar el flanco en la siguiente iteracion
  gatilloPrevioFiltrado = gatilloPresionado;
}

/**
 * @brief Tarea 6: Transmision periodica de telemetria via WebSocket.
 *        Envia datos GNSS e IMU a los clientes conectados cada PERIODO_TELEMETRIA_MS.
 * @param tiempoActual Valor actual de millis() para controlar el periodo de envio.
 */
static void tareaEnviarTelemetria(uint32_t tiempoActual) {
  // Verificar si ya paso el tiempo de periodo desde el ultimo envio
  if (tiempoActual - ultimoEnvioTelem >= PERIODO_TELEMETRIA_MS) {
    ultimoEnvioTelem = tiempoActual;  // Actualizar el tiempo del ultimo envio
    enviarTelemetriaGNSS();           // Enviar datos de posicion GPS/GNSS
    enviarTelemetriaIMU();            // Enviar datos de orientacion IMU (placeholder)
  }
}

// ============================================================
//  SETUP - Inicializacion del sistema (se ejecuta una vez al encender)
// ============================================================

void setup() {
  // --- Inicializar comunicacion serial para debug (monitor serial) ---
  Serial.begin(115200);  // Velocidad estandar para el monitor serial
  delay(300);            // Pequena pausa para estabilizar el puerto serial

  // --- Banner de inicio del sistema ---
  Serial.println("\n");
  Serial.println("============================================================");
  Serial.println("  S.A.E.Ta. 2.0 - Simulador Avanzado de Entrenamiento Tactico");
  Serial.println("  FX-05 Xiuhcoatl - ESP32");
  Serial.println("============================================================");

  // --- Configuracion de pines (GPIO) ---
  // Configurar pines de entrada con resistencias pull-up internas
  pinMode(PIN_CERROJO,    INPUT_PULLUP);  // Sensor del cerrojo (entrada con pull-up)
  pinMode(PIN_GATILLO,    INPUT_PULLUP);  // Sensor del gatillo (entrada con pull-up)
  pinMode(PIN_SEGURO,     INPUT_PULLUP);  // Selector modo seguro (entrada con pull-up)
  pinMode(PIN_RAFAGA,     INPUT_PULLUP);  // Selector modo rafaga (entrada con pull-up)
  // Configurar pines de salida (actuadores)
  pinMode(PIN_LASER,      OUTPUT);        // Laser (salida digital)
  pinMode(PIN_SOLENOIDE,  OUTPUT);        // Solenoide de retroceso (salida digital)
  pinMode(PIN_CS_EEPROM,  OUTPUT);        // Chip Select SPI (salida digital)

  // --- Estado inicial de las salidas (todo apagado) ---
  digitalWrite(PIN_LASER,     LOW);   // Laser apagado
  digitalWrite(PIN_SOLENOIDE, LOW);   // Solenoide apagado
  digitalWrite(PIN_CS_EEPROM, HIGH);  // CS desactivado (HIGH = no seleccionado)

  // --- Inicializar buses de comunicacion ---
  SPI.begin();  // Iniciar bus SPI (usado para la EEPROM del cargador)
  // Iniciar puerto serial 2 para el modulo GPS/GNSS
  Serial2.begin(GPS_BAUD_RATE, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  // SERIAL_8N1 = 8 bits de datos, sin paridad, 1 bit de stop (configuracion estandar)

  Serial.println("[HW] Pines y perifericos inicializados");

  // --- Inicializar sistema de archivos (LittleFS) ---
  sistemaListo = inicializarFS();  // Montar LittleFS y crear CSV si no existe
  tiempoInicioMS = millis();         // Registrar el tiempo de inicio del sistema

  // --- Configuracion WiFi (WiFiManager - portal cautivo) ---
  Serial.println("\n[NET] Iniciando gestor de conectividad WiFi...");
  WiFiManager wifiManager;  // Crear instancia de WiFiManager

  // Descomentar la siguiente linea para forzar el borrado de credenciales guardadas:
  // wifiManager.resetSettings();  // Util para pruebas o cambio de red

  WiFi.mode(WIFI_STA);                    // Modo estacion (cliente WiFi, no AP)
  WiFi.setTxPower(WIFI_POWER_11dBm);      // Limitar potencia de transmision a 11dBm (ahorro de energia)
  // Intentar conectar a WiFi con credenciales guardadas, o crear AP de configuracion
  bool conectado = wifiManager.autoConnect("FX-05_Configuracion");

  // Si no se pudo conectar ni configurar, reiniciar el ESP32
  if (!conectado) {
    Serial.println("[NET] ERROR: No se pudo conectar. Reiniciando en 3s...");
    delay(3000);
    ESP.restart();  // Reinicio por software
  }

  // --- Conexion WiFi exitosa ---
  Serial.println("\n[NET] --- CONEXION EXITOSA ---");
  Serial.printf("[NET] SSID: %s\n", WiFi.SSID().c_str());           // Nombre de la red conectada
  Serial.printf("[NET] IP:   %s\n", WiFi.localIP().toString().c_str());  // IP asignada
  Serial.printf("[NET] MAC:  %s\n", WiFi.macAddress().c_str());     // Direccion MAC del dispositivo
  Serial.println("[NET] Interfaz web disponible en:");
  Serial.printf("       http://%s/           (Acceso principal)\n", WiFi.localIP().toString().c_str());
  Serial.printf("       http://%s/simulacion (Dashboard de simulacion)\n", WiFi.localIP().toString().c_str());
  Serial.printf("       http://%s/admin      (Panel de administracion)\n", WiFi.localIP().toString().c_str());

  // --- Watchdog Timer (perro guardian) ---
  // Configuracion de la estructura del watchdog para ESP32
  esp_task_wdt_config_t wdtConfig = {
    .timeout_ms     = WDT_TIMEOUT_S * 1000,  // Convertir segundos a milisegundos
    .idle_core_mask = 0,                      // Monitorear todos los cores
    .trigger_panic  = true                    // Generar panic/reinicio si se agota el timeout
  };
  esp_task_wdt_init(&wdtConfig);  // Inicializar el watchdog con la configuracion
  esp_task_wdt_add(NULL);          // Agregar la tarea actual (loop principal) al watchdog
  Serial.printf("[WDT] Watchdog configurado: %ds\n", WDT_TIMEOUT_S);

  // --- Iniciar servidores HTTP y WebSocket ---
  configurarServidorWeb();  // Configurar rutas y arrancar servidor HTTP
  servidorWS.onEvent(manejadorEventosWS);  // Asignar manejador de eventos WebSocket
  servidorWS.begin();  // Iniciar servidor WebSocket en puerto 81
  Serial.println("[WS] Servidor WebSocket iniciado en puerto 81");

  // --- Estado inicial del blaster ---
  cargadorPresente = verificarCargador();  // Verificar si hay cargador al inicio
  enviarEstadoBlaster();                   // Notificar estado inicial a los clientes

  Serial.println("\n[SYS] === S.A.E.Ta. LISTO PARA OPERAR ===\n");
}

// ============================================================
//  LOOP - Bucle principal (se ejecuta continuamente)
// ============================================================

void loop() {
  // --- Alimentar watchdog ---
  // Es CRITICO llamar a esta funcion regularmente para evitar reinicio por watchdog
  esp_task_wdt_reset();

  // --- Timestamp actual para todas las tareas ---
  // Usar una sola lectura de millis() para todas las tareas garantiza consistencia temporal
  uint32_t ahora = millis();

  // --- Tarea 1: Procesar datos GNSS ---
  // Leer y parsear datos del modulo GPS/GNSS via Serial2
  tareaProcesarGNSS();

  // --- Tarea 2: Gestionar pulso de disparo activo ---
  // Verificar si hay que apagar el solenoide/laser despues del tiempo de pulso
  tareaGestionarPulsoDisparo(ahora);

  // --- Tarea 3: Leer y filtrar selector de modo ---
  // Aplicar debounce al selector de tiro (SEGURO/AUTOMATICO/REPETICION)
  tareaFiltrarSelector(ahora);

  // --- Tarea 4: Leer entradas digitales ---
  // Leer el estado del cerrojo (bolt) directamente
  bool cerrojoCerrado      = (digitalRead(PIN_CERROJO) == ESTADO_ACTIVO);
  // Leer y filtrar el estado del gatillo con debounce
  bool gatilloPresionado   = tareaFiltrarGatillo(ahora);

  // --- Tarea 5: Logica de disparo ---
  // Verificar condiciones de seguridad y ejecutar disparo si aplica
  tareaLogicaDisparo(cerrojoCerrado, gatilloPresionado, ahora);

  // --- Tarea 6: Telemetria periodica ---
  // Enviar datos GNSS e IMU a los clientes WebSocket cada 200ms
  tareaEnviarTelemetria(ahora);

  // --- Tarea 7: Servidores de red ---
  // Atender peticiones HTTP entrantes (paginas web, APIs REST)
  servidorHTTP.handleClient();
  // Procesar eventos WebSocket (mensajes, conexiones, desconexiones)
  servidorWS.loop();

  // --- Pequena pausa para ceder CPU ---
  // delay(1) cede el control al scheduler del ESP32, evitando bloquear el core
  // Esto es importante para que el WiFi y otras tareas del sistema operativo funcionen
  delay(1);
}
