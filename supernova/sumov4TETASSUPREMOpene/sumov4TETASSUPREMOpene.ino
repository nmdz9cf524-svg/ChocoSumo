//---------------------- STARTER / DIP ---------------
#define start 13
#define dip1  12      // canal 1
#define dip2  11      // canal 2

//---------------------- MOTORES (IFX9201) -----------
#define dirizq 8
const uint8_t pwmizq = 9;    // OC1A
#define dirder 7
const uint8_t pwmder = 10;   // OC1B

//---------------------- SENSORES --------------------
#define lizq   A0     // linea izq (LM393)
#define lder   A1     // linea der (LM393)
#define sizq   A2
#define digizq A3
#define sc     A4
#define digder A5
#define sder   A6     // solo analogico (Nano)

//---------------------- LOGICA DE LINEA -------------
#define lw 0          // LM393 da 0 en blanco (borde) invierte 10 es al reves 01 es compe
#define lb 1          // LM393 da 1 en negro (dohyo)

//---------------------- VELOCIDADES -----------------
const int g180    = 120;
const int g90     = 120;
const int vAtaque = 200; // compe 200
const int vBusca  = 120;

//---------------------- TIEMPOS -----------------
const int T_AVANCE_ESCAPE = 220;  // ms avance en rutina de escape
const int T_GIRO_180      = 300;  // ms para girar ~180 a 255
const int T_BUSCA_GIRO    = 350;  // ms girando en busqueda
const int T_BUSCA_AVANCE  = 250;  // ms avanzando en busqueda
const int T_GRACIA_LINEA = 180;  // ms ignorando linea tras un escape (ajustar 100-250)

const int T_ESC_REVERSA  = 120;  // ms reversa al tocar linea
const int T_ESC_LATERAL  = 120;  // ms giro cuando toca un solo sensor (~70°)

//---------------------- ESTADO ----------------------
int  ultimoLado   = 1;       // -1 izq, 1 der
bool primerGiro   = false;   // giro rapido inicial (dip izq/der)
byte faseBusqueda = 0;
unsigned long tFase = 0;
unsigned long tFinEscape = 0;    // instante en que termino el ultimo escape
unsigned long tCambioDir = 0;    // instante del ultimo cambio de direccion

// Control de direccion / microfreno
int  dirIzqActual = -1;        // ultimo valor escrito en dirizq (-1 = desconocido)
int  dirDerActual = -1;        // ultimo valor escrito en dirder
bool enMovimiento = false;     // true si los motores estaban en marcha

// Sensores de presencia (se llenan en leerSensores())
int rivali, rivaldi, rivalc, rivaldd, rivald;

// Giro de ataque
bool giroAtaqueActivo = false;
int  giroAtaqueDir = 0;                 // -1 izq, 1 der
unsigned long tGiroAtaque = 0;
unsigned long tGiroDuracion = 0;

// Rampa de PWM (ultimo PWM aplicado a cada motor)
int pwmIzqAct = 0;
int pwmDerAct = 0;
unsigned long tRampa = 0;

//---------------------- PWM 20 KHZ ------------------
void setPWM(int izq, int der)
{
  pwmIzqAct = izq;
  pwmDerAct = der;
  OCR1A = map(izq, 0, 255, 0, ICR1);
  OCR1B = map(der, 0, 255, 0, ICR1);
}

void setup()
{
  Serial.begin(9600);

  TCCR1A = 0;
  TCCR1B = 0;
  TCCR1A = (1 << COM1A1) | (1 << COM1B1) | (1 << WGM11);
  TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS10);
  ICR1  = 799;
  OCR1A = 0;
  OCR1B = 0;

  pinMode(start, INPUT);
  pinMode(dip1, INPUT);     // si tu dip va a GND, usa INPUT_PULLUP e invierte la logica
  pinMode(dip2, INPUT);

  pinMode(lizq, INPUT);
  pinMode(lder, INPUT);
  pinMode(sizq, INPUT);
  pinMode(digizq, INPUT);
  pinMode(sc, INPUT);
  pinMode(digder, INPUT);

  pinMode(dirizq, OUTPUT);
  pinMode(pwmizq, OUTPUT);
  pinMode(dirder, OUTPUT);
  pinMode(pwmder, OUTPUT);

  stop();

  while (digitalRead(start) == LOW) { }
  delay(4990);

  rutinaInicio();           // segun el dip switch
}

void loop()
{
  // 1. LINEA (maxima prioridad)
  if (evitarLinea()) return;

  // 2. LECTURA DE RIVAL
  leerSensores();
  filtrarBanderas();        // AntiBandera.ino: descarta lecturas de banderas

  // 3. ATAQUE
  if (atacar()) return;

  // 4. BUSQUEDA
  if (primerGiro) { buscar(); return; }   // giro rapido inicial
  buscarArco();
}

//====================== RUTINA DE INICIO ======================
void rutinaInicio()
{
  int d1 = digitalRead(dip1);
  int d2 = digitalRead(dip2);

  if (d1 == HIGH && d2 == LOW)          // rival a la izquierda
  {
    ultimoLado = -1;
  //  primerGiro = true;                  // gira rapido hasta ver algo
  }
  else if (d1 == LOW && d2 == HIGH)     // rival a la derecha
  {
    ultimoLado = 1;
  //  primerGiro = true;
  }
  else if (d1 == HIGH && d2 == HIGH)    // rival a la espalda
  {
    // avanzar un poco, girar 180 y atacar
    adelante(150);
    if (!esperar(T_AVANCE_ESCAPE)) return;

    der(g180);
    if (!esperar(T_GIRO_180)) return;

    //adelante(vAtaque);
    stop();
    esperar(200);
  }
  else                                  // ambos LOW: rival enfrente
  {
    return;
  //  adelante(vAtaque);
    //esperar(200);
  }
}


//====================== LINEA ======================
bool evitarLinea()
{
  // Periodo de gracia: ignora la linea justo despues de un escape
  if (millis() - tFinEscape < T_GRACIA_LINEA) return false;

  bool li = (digitalRead(lizq) == lw);
  bool ld = (digitalRead(lder) == lw);

  if (!li && !ld) return false;

  primerGiro = false;
  giroAtaqueActivo = false;

  liberarDir();
  reversa(230);
  delay(T_ESC_REVERSA);

  if (li)
  {
    der(g180);                 // linea izq -> gira a la der
    delay(T_ESC_LATERAL);
    ultimoLado = 1;
  }

  if (ld)
  {
    izq(g180);                 // linea der -> gira a la izq
    delay(T_ESC_LATERAL);
    ultimoLado = -1;
  }

  // Verificar que ya salio de la linea (maximo 3 intentos)
  byte intentos = 0;
  while (intentos < 3 &&
        (digitalRead(lizq) == lw || digitalRead(lder) == lw))
  {
    reversa(200);
    delay(50);
    intentos++;
  }

  tFinEscape = millis();       // arranca el periodo de gracia
  return true;
}

// Espera ms revisando linea; devuelve false si la linea interrumpio
bool esperar(unsigned long ms)
{
  unsigned long t0 = millis();
  while (millis() - t0 < ms)
  {
    if (evitarLinea()) return false;
  }
  return true;
}

//====================== LECTURAS ======================
int rd()
{
  return (analogRead(sder) >= 500) ? 1 : 0;
}

