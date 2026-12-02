//====================== MOVIMIENTO ======================
const int T_FRENO   = 15;   // ms de microfreno al invertir direccion (10-25)
const int T_MIN_DIR = 50;   // ms minimos entre cambios de direccion (40-100)

// Devuelve true si la direccion quedo como se pidio (o ya estaba asi);
// false si se rechazo por cambiar demasiado pronto.
bool cambiarDir(int di, int dd)
{
  // Misma direccion: nada que hacer
  if (di == dirIzqActual && dd == dirDerActual) return true;

  // Cambio demasiado pronto: se ignora
  if (millis() - tCambioDir < T_MIN_DIR) return false;

  if (enMovimiento)
  {
    setPWM(0, 0);               // IFX9201: PWM 0 = freno
    delay(T_FRENO);
  }
  digitalWrite(dirizq, di);
  digitalWrite(dirder, dd);
  dirIzqActual = di;
  dirDerActual = dd;
  tCambioDir = millis();
  return true;
}

// Permite que el proximo cambio de direccion sea inmediato
void liberarDir()
{
  tCambioDir = 0;
}

void adelante(int v)
{
  if (!cambiarDir(1, 0)) return;
  setPWM(v, v);
  enMovimiento = true;
}

//---------------------- RAMPA DE PWM ----------------------
// Sube el PWM poco a poco para que la nariz no se levante al arrancar
// y el rival no se meta por debajo. No bloquea: se llama en cada loop.
const int V_RAMPA_INI  = 80;  // PWM inicial (minimo del IFX)
const int PASO_RAMPA   = 20;   // cuanto sube en cada paso
const int T_PASO_RAMPA = 80;   // ms entre pasos  (120->180 = 40 ms)
// Ultimo escalon: al llegar a vObj (vAtaque = 200) espera un poco mas y
// sube a V_RAMPA_FINAL. 80->200 en 480 ms, 250 a los 600 ms.
const int V_RAMPA_FINAL = 250; // PWM tope del ultimo escalon
const int T_PASO_FINAL  = 120; // ms que espera en vObj antes del ultimo escalon

void adelanteRampa(int vObj)
{
  if (!cambiarDir(1, 0)) return;   // si invirtio, cambiarDir dejo el PWM en 0

  int vAct = min(pwmIzqAct, pwmDerAct);
  int v;

  if (vAct < V_RAMPA_INI)          // venia parado, girando o en arco: empieza abajo
  {
    v = V_RAMPA_INI;
    tRampa = millis();
  }
  else if (vAct < vObj && millis() - tRampa >= T_PASO_RAMPA)
  {
    v = vAct + PASO_RAMPA;         // siguiente escalon
    if (v > vObj) v = vObj;
    tRampa = millis();
  }
  else if (vAct >= vObj && vAct < V_RAMPA_FINAL && millis() - tRampa >= T_PASO_FINAL)
  {
    v = V_RAMPA_FINAL;             // ultimo escalon, mas lento
    tRampa = millis();
  }
  else
  {
    v = vAct;                      // esperando el siguiente paso
  }

  if (v > V_RAMPA_FINAL) v = V_RAMPA_FINAL;
  setPWM(v, v);
  enMovimiento = true;
}

void reversa(int v)
{
  if (!cambiarDir(0, 1)) return;
  setPWM(v, v);
  enMovimiento = true;
}

void izq(int v)
{
  if (!cambiarDir(0, 0)) return;
  setPWM(v, v);
  enMovimiento = true;
}

void der(int v)
{
  if (!cambiarDir(1, 1)) return;
  setPWM(v, v);
  enMovimiento = true;
}

void stop()
{
  setPWM(0, 0);
  enMovimiento = false;
}