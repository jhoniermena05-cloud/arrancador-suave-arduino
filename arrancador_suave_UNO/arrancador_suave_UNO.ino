
// ── PINES ─────────────────────────────────────────────────────────────
const int PIN_HALL = 2;

// ── SENSOR HALL ───────────────────────────────────────────────────────
volatile unsigned long pulsos = 0;
unsigned long tiempoAnterior  = 0;
unsigned int  rpm             = 0;

// ── CONTROL DIMMER ────────────────────────────────────────────────────
int anguloActual = 180;  // 180 = apagado (seguro), 0 = máximo
int valorDimmer  = 0;    // 0–255

// ── ARRANCADOR SUAVE ──────────────────────────────────────────────────
bool          rampaActiva  = false;
long          tiempoRampa  = 10000; // ms (default 10 s)
int           anguloInicio = 150;   // grados inicio de rampa
const int     anguloFin    = 0;     // destino (100% potencia)
unsigned long inicioRampa  = 0;

// ── PROTOTIPOS ────────────────────────────────────────────────────────
void contarPulsos();
void enviarDimmers(int angulo);
void procesarComando(String cmd);
void actualizarRampa();

// =====================================================================
void setup() {
  Serial.begin(9600);   // PC
  Serial2.begin(9600);  // Las 3 tarjetas SCR (bus compartido, mismo TX2)

  pinMode(PIN_HALL, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_HALL), contarPulsos, FALLING);

  // Arranque seguro
  enviarDimmers(180);

  Serial.println(F("========================================="));
  Serial.println(F(" UPTC ARRANCADOR SUAVE TRIFASICO v3.0   "));
  Serial.println(F(" TX2 → 3 tarjetas SCR (bus compartido)  "));
  Serial.println(F(" Sensor Hall en pin 2                   "));
  Serial.println(F(" Angulo inicial: 180 grados (apagado)   "));
  Serial.println(F("========================================="));
}

// =====================================================================
void loop() {

  // ── 1. RECIBIR COMANDO DESDE PC ───────────────────────────────────
  if (Serial.available()) {
    String linea = Serial.readStringUntil('\n');
    linea.trim();
    if (linea.length() > 0) {
      procesarComando(linea);
    }
  }

  // ── 2. ACTUALIZAR RAMPA (si está activa) ──────────────────────────
  if (rampaActiva) {
    actualizarRampa();
  }

  // ── 3. ENVIAR RPM + ÁNGULO AL PC CADA 500 ms ─────────────────────
  unsigned long ahora = millis();
  if (ahora - tiempoAnterior >= 500) {

    noInterrupts();
    unsigned long p = pulsos;
    pulsos = 0;
    interrupts();

    // 1 pulso por vuelta → * 120 para obtener RPM
    // Si el imán tiene 2 polos → * 60
    // Si tiene 4 polos         → * 30
    rpm = p * 120;

    Serial.print(rpm);
    Serial.print(',');
    Serial.println(anguloActual);

    tiempoAnterior = ahora;
  }
}

// =====================================================================
// PROCESAR COMANDO DESDE PC
// =====================================================================
void procesarComando(String cmd) {

  if (cmd.startsWith("START")) {
    // Formato: "START,<tiempo_ms>,<angulo_inicio>"
    int c1 = cmd.indexOf(',');
    int c2 = cmd.lastIndexOf(',');
    if (c1 != -1 && c2 != c1) {
      tiempoRampa  = cmd.substring(c1 + 1, c2).toInt();
      anguloInicio = constrain(cmd.substring(c2 + 1).toInt(), 0, 175);
    }
    rampaActiva  = true;
    inicioRampa  = millis();
    anguloActual = anguloInicio;
    enviarDimmers(anguloActual);
    Serial.print(F("RAMP_START,"));
    Serial.print(tiempoRampa);
    Serial.print(',');
    Serial.println(anguloInicio);

  } else if (cmd == "STOP") {
    rampaActiva  = false;
    anguloActual = 180;
    enviarDimmers(180);
    Serial.println(F("STOPPED,180"));

  } else if (cmd == "STATUS") {
    Serial.print(F("STATUS,"));
    Serial.print(rampaActiva ? "RAMPING" : "READY");
    Serial.print(',');
    Serial.print(anguloActual);
    Serial.print(',');
    Serial.println(rpm);

  } else {
    // Ángulo directo desde la interfaz HTML
    int nuevoAngulo = cmd.toInt();
    if (nuevoAngulo >= 0 && nuevoAngulo <= 180) {
      rampaActiva  = false;
      anguloActual = nuevoAngulo;
      enviarDimmers(anguloActual);
    }
  }
}

// =====================================================================
// ACTUALIZAR RAMPA (interpolación lineal en el Arduino)
// =====================================================================
void actualizarRampa() {
  unsigned long transcurrido = millis() - inicioRampa;

  if (transcurrido >= (unsigned long)tiempoRampa) {
    anguloActual = anguloFin;
    enviarDimmers(anguloActual);
    rampaActiva = false;
    Serial.println(F("RAMP_DONE,0"));
    return;
  }

  float frac   = (float)transcurrido / (float)tiempoRampa;
  int angulo   = (int)(anguloInicio + (anguloFin - anguloInicio) * frac);
  angulo       = constrain(angulo, 0, 180);

  if (angulo != anguloActual) {
    anguloActual = angulo;
    enviarDimmers(anguloActual);
  }
}

// =====================================================================
// ENVIAR BYTE A LAS 3 TARJETAS (mismo pin TX2 — bus compartido)
// Mapeo: 180° → byte 0 (apagado)
//          0° → byte 255 (máxima potencia)
// =====================================================================
void enviarDimmers(int angulo) {
  angulo      = constrain(angulo, 0, 180);
  valorDimmer = map(angulo, 180, 0, 0, 255);
  Serial2.write((uint8_t)valorDimmer);  // Una sola línea → 3 tarjetas en paralelo
}

// =====================================================================
// ISR — SENSOR HALL
// =====================================================================
void contarPulsos() {
  pulsos++;
}