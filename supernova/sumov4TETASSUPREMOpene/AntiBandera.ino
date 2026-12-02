//====================== ANTI-BANDERAS ======================
// Filtro que va entre leerSensores() y atacar() (ver loop()).
// NO mueve motores ni cambia velocidades: solo decide que lecturas de los
// 5 sensores son confiables y reescribe rivali, rivaldi, rivalc, rivaldd y
// rivald. atacar(), buscar(), buscarArco() y evitarLinea() siguen igual.
//
// Como distinguimos una bandera de un robot con sensores digitales:
//  1. PARPADEO: la bandera es ligera y ondea -> el sensor prende/apaga.
//     El cuerpo del robot es solido -> lectura estable.
//  2. ANCHO: la bandera es delgada -> activa UN sensor. El cuerpo (10 cm)
//     de cerca tapa DOS sensores vecinos a la vez.
//  3. GIRO SIN CONFIRMAR: si giramos hacia algo y al terminar el giro el
//     frente (DI, C, DD) no ve nada, era una bandera -> ese lado queda
//     "sospechoso" y le pedimos mas confirmacion un rato.
//  4. PASO DE LARGO: si cargamos al centro sin objetivo solido, lo perdemos
//     y enseguida aparece algo a un lado, pasamos junto a una bandera y el
//     robot nos esta flanqueando -> ese lado se atiende sin esperar.
//  5. LINEA: si cargamos al centro y terminamos en la linea sin haber
//     tenido un objetivo solido, perseguiamos una bandera.
//  6. BLOQUEO: si ya empujamos algo solido con el centro y el centro se
//     corta un instante, seguimos recto. Asi las banderas del rival que nos
//     rozan los costados no nos hacen girar y regalarle el flanco.
//     Es solido al instante solo con FRENTE LLENO (DI + C + DD encendidos);
//     si no, cuando C lleva AB_T_SOLIDO ms estable.
//
// Para desactivar todo y volver al comportamiento original:
//   ANTI_BANDERA = false

const bool ANTI_BANDERA = true;

//---------------------- AJUSTES ----------------------
// Confirmacion: ms que un sensor debe ver SIN cortes para contar
const unsigned long AB_CONF_DIAG = 10;    // diagonales
const unsigned long AB_CONF_LAT  = 20;    // laterales
const unsigned long AB_CONF_SOSP = 20;    // extra por cada nivel de sospecha del lado
const unsigned long AB_CONF_INI  = 30;    // extra a laterales en la ventana de inicio
const unsigned long AB_T_INICIO  = 700;   // ms tras arrancar (banderas recien desplegadas)

// Parpadeo
const unsigned long AB_T_PARPADEO = 120;  // ventana donde se cuentan cambios
const byte          AB_PARPADEOS  = 3;    // cambios en la ventana = ondea (bandera)

// Objetivo solido / bloqueo
const unsigned long AB_T_SOLIDO  = 60;    // ms de centro estable para declararlo solido
const unsigned long AB_T_BLOQUEO = 160;   // ms que se sigue recto tras perder un centro solido

// Flanqueo y linea
const unsigned long AB_T_FLANCO = 150;    // ms tras perder un centro NO solido en que un lado se atiende sin esperar
const unsigned long AB_T_LINEA  = 700;    // ms antes del fin del escape para considerar que veniamos cargando

// Sospecha
const byte          AB_SOSP_MAX = 2;      // niveles maximos por zona (lateral max = 20+2*20 = 60 ms)
const unsigned long AB_T_OLVIDO = 1500;   // ms para bajar un nivel

//---------------------- INDICES ----------------------
#define AB_I  0
#define AB_DI 1
#define AB_C  2
#define AB_DD 3
#define AB_D  4

#define AB_ZONA_IZQ    0
#define AB_ZONA_CENTRO 1
#define AB_ZONA_DER    2

//---------------------- ESTADO -----------------------
byte abCrudo[5];                  // ultima lectura sin filtrar (para imprimir)
byte abPrev[5];                   // lectura del ciclo anterior
byte abCambios[5];                // cambios en la ventana actual
byte abCambiosAnt[5];             // cambios en la ventana anterior
unsigned long abDesde[5];         // desde cuando esta encendido cada sensor (0 = apagado)
unsigned long abTVentana = 0;

byte abSosp[3];                   // sospecha: izq, centro, der
unsigned long abTOlvido = 0;

unsigned long abTInicio = 0;
unsigned long abTFinEscapeAnt = 0;

bool abSolido = false;            // hay objetivo solido al frente (bloqueo)
bool abFrenteLleno = false;       // DI + C + DD encendidos y C sin parpadeo
unsigned long abTSolido = 0;      // ultima vez que el centro fue solido
bool abCargando = false;          // el ciclo anterior veia centro
unsigned long abTUltCentro = 0;   // ultima vez que se vio centro
unsigned long abTCentroPerdido = 0;
bool abPerdidoSolido = false;     // al perder el centro, era solido (o ancho)?
bool abCentroAncho = false;       // en esta vista, C estable se vio junto a una diagonal
bool abFlancoMarcado = false;

//---------------------- AUXILIARES -------------------
unsigned long abActivo(byte i, unsigned long ahora)
{
  return abDesde[i] ? ahora - abDesde[i] : 0;
}

bool abParpadea(byte i, byte umbral)
{
  byte c = (abCambios[i] > abCambiosAnt[i]) ? abCambios[i] : abCambiosAnt[i];
  return c >= umbral;
}

void abSubirSosp(byte zona, unsigned long ahora)
{
  if (abSosp[zona] < AB_SOSP_MAX) abSosp[zona]++;
  abTOlvido = ahora;
}

//---------------------- FILTRO -----------------------
void filtrarBanderas()
{
  if (!ANTI_BANDERA) return;

  unsigned long ahora = millis();

  // Primera llamada: arranca la ventana de inicio
  if (abTInicio == 0)
  {
    abTInicio = ahora;
    abTVentana = ahora;
    abTOlvido = ahora;
    abTFinEscapeAnt = tFinEscape;
  }

  byte crudo[5] = { (byte)rivali, (byte)rivaldi, (byte)rivalc, (byte)rivaldd, (byte)rivald };

  // ---- 1. HISTORIAL: tiempo encendido y parpadeos ----
  for (byte i = 0; i < 5; i++)
  {
    abCrudo[i] = crudo[i];
    if (crudo[i] != abPrev[i])
    {
      if (abCambios[i] < 255) abCambios[i]++;
      abPrev[i] = crudo[i];
    }
    if (crudo[i]) { if (!abDesde[i]) abDesde[i] = ahora; }
    else          abDesde[i] = 0;
  }

  if (ahora - abTVentana >= AB_T_PARPADEO)
  {
    for (byte i = 0; i < 5; i++) { abCambiosAnt[i] = abCambios[i]; abCambios[i] = 0; }
    abTVentana = ahora;
  }

  // La sospecha se olvida poco a poco
  if (ahora - abTOlvido >= AB_T_OLVIDO)
  {
    for (byte z = 0; z < 3; z++) if (abSosp[z]) abSosp[z]--;
    abTOlvido = ahora;
  }

  // Con sospecha en el centro, basta con menos parpadeo para desconfiar
  byte umbralC = AB_PARPADEOS - (abSosp[AB_ZONA_CENTRO] ? 1 : 0);

  // ---- 2. EVENTOS QUE DELATAN UNA BANDERA ----

  // 2a. Hubo escape de linea: veniamos cargando al centro sin objetivo solido?
  if (tFinEscape != abTFinEscapeAnt)
  {
    abTFinEscapeAnt = tFinEscape;
    bool huboCarga  = abTUltCentro && (tFinEscape - abTUltCentro < AB_T_LINEA);
    bool huboSolido = abTSolido    && (tFinEscape - abTSolido    < AB_T_LINEA);
    if (huboCarga && !huboSolido) abSubirSosp(AB_ZONA_CENTRO, ahora);

    abSolido = false;
    abCargando = false;
    abTCentroPerdido = 0;
  }

  // 2b. Un giro de ataque acaba de terminar: el frente confirma?
  //     (atacar() lo cierra en este mismo ciclo)
  if (giroAtaqueActivo && ahora - tGiroAtaque >= tGiroDuracion)
  {
    if (!crudo[AB_DI] && !crudo[AB_C] && !crudo[AB_DD])
      abSubirSosp(giroAtaqueDir > 0 ? AB_ZONA_DER : AB_ZONA_IZQ, ahora);
  }

  // ---- 3. OBJETIVO SOLIDO (BLOQUEO) ----
  // Bloqueo inmediato solo con FRENTE LLENO (DI + C + DD): con las diagonales
  // a 45° hacia afuera eso pasa casi en contacto y con algo ancho = cuerpo.
  // C + una sola diagonal NO basta (bandera quieta en C, cuerpo en diagonal).
  // Si no, C estable AB_T_SOLIDO ms.
  bool cEstable = crudo[AB_C] && !abParpadea(AB_C, umbralC);
  abFrenteLleno = cEstable && crudo[AB_DI] && crudo[AB_DD];
  bool solidoAhora = abFrenteLleno ||
                     (cEstable && abActivo(AB_C, ahora) >= AB_T_SOLIDO);

  if (solidoAhora)                                         { abSolido = true; abTSolido = ahora; }
  else if (abSolido && ahora - abTSolido > AB_T_BLOQUEO)   abSolido = false;

  // 2c. Paso de largo: perdimos un centro NO solido -> alerta de flanco
  //     Un centro visto junto a una diagonal (ancho) cuenta como cuerpo para
  //     esto aunque todavia no haya bloqueo: un robot sin banderas tocado en
  //     angulo no debe tomarse como bandera.
  if (crudo[AB_C])
  {
    if (!abCargando) abCentroAncho = false;          // nueva vista del centro
    if (cEstable && (crudo[AB_DI] || crudo[AB_DD])) abCentroAncho = true;
    abTUltCentro = ahora;
    abCargando = true;
  }
  else if (abCargando)
  {
    abCargando = false;
    abTCentroPerdido = ahora;
    abPerdidoSolido = abSolido || abCentroAncho;
    abFlancoMarcado = false;
  }

  bool alertaFlanco = !crudo[AB_C] && abTCentroPerdido && !abPerdidoSolido &&
                      (ahora - abTCentroPerdido < AB_T_FLANCO);

  if (alertaFlanco && !abFlancoMarcado &&
      (crudo[AB_I] || crudo[AB_DI] || crudo[AB_DD] || crudo[AB_D]))
  {
    abSubirSosp(AB_ZONA_CENTRO, ahora);    // lo que perseguiamos era bandera
    abFlancoMarcado = true;
  }

  // ---- 4. LECTURAS FILTRADAS ----
  byte f[5];
  for (byte i = 0; i < 5; i++) f[i] = crudo[i];

  // 4a. Bloqueo: empujabamos algo solido y el centro se corto un instante.
  //     Seguimos recto; las banderas que nos rozan los costados se ignoran.
  //     Solo una diagonal firme (rival escurriendose) nos saca del bloqueo.
  if (abSolido && !crudo[AB_C])
  {
    bool dI = crudo[AB_DI] && !abParpadea(AB_DI, AB_PARPADEOS) && abActivo(AB_DI, ahora) >= 2 * AB_CONF_DIAG;
    bool dD = crudo[AB_DD] && !abParpadea(AB_DD, AB_PARPADEOS) && abActivo(AB_DD, ahora) >= 2 * AB_CONF_DIAG;

    for (byte i = 0; i < 5; i++) f[i] = 0;
    if (dI != dD) { f[AB_DI] = dI; f[AB_DD] = dD; abSolido = false; }  // gira hacia el cuerpo
    else          { f[AB_C] = 1; }                                     // sigue empujando recto
  }
  else
  {
    // 4b. Diagonales y laterales: confirmacion por tiempo y sin parpadeo.
    //     Mas exigente en la ventana de inicio y en lados sospechosos.
    bool enInicio = (ahora - abTInicio) < AB_T_INICIO;

    for (byte lado = 0; lado < 2; lado++)
    {
      byte iLat  = lado ? AB_D  : AB_I;
      byte iDiag = lado ? AB_DD : AB_DI;
      byte zona  = lado ? AB_ZONA_DER : AB_ZONA_IZQ;

      unsigned long confDiag = AB_CONF_DIAG + abSosp[zona] * AB_CONF_SOSP;
      unsigned long confLat  = AB_CONF_LAT  + abSosp[zona] * AB_CONF_SOSP + (enInicio ? AB_CONF_INI : 0);

      // Algo que tapa lateral y diagonal a la vez es ancho = cuerpo.
      // En alerta de flanco no hay tiempo que perder.
      bool sinEspera = (crudo[iLat] && crudo[iDiag]) || alertaFlanco;
      if (sinEspera) { confDiag = 0; confLat = 0; }

      f[iDiag] = crudo[iDiag] && abActivo(iDiag, ahora) >= confDiag &&
                 (sinEspera || !abParpadea(iDiag, AB_PARPADEOS));
      f[iLat]  = crudo[iLat]  && abActivo(iLat,  ahora) >= confLat  &&
                 (sinEspera || !abParpadea(iLat,  AB_PARPADEOS));
    }

    // 4c. Centro que ondea + UNA diagonal firme: la bandera esta al frente y
    //     el cuerpo en la diagonal -> se apaga el centro y atacar() gira ~45°.
    if (crudo[AB_C] && !abSolido && abParpadea(AB_C, umbralC))
    {
      bool dI = f[AB_DI] && !abParpadea(AB_DI, AB_PARPADEOS);
      bool dD = f[AB_DD] && !abParpadea(AB_DD, AB_PARPADEOS);
      if (dI != dD) f[AB_C] = 0;
    }
  }

  rivali  = f[AB_I];
  rivaldi = f[AB_DI];
  rivalc  = f[AB_C];
  rivaldd = f[AB_DD];
  rivald  = f[AB_D];
}

//---------------------- DEPURACION -------------------
// Crudo -> filtrado, sospecha (izq/centro/der) y bloqueo. Llamar despues de
// filtrarBanderas() con el robot en el banco para calibrar.
void imprimirAntiBandera()
{
  Serial.print("crudo ");
  for (byte i = 0; i < 5; i++) Serial.print(abCrudo[i]);
  Serial.print(" -> filt ");
  Serial.print(rivali); Serial.print(rivaldi); Serial.print(rivalc);
  Serial.print(rivaldd); Serial.print(rivald);
  Serial.print("  sosp I/C/D: ");
  Serial.print(abSosp[0]); Serial.print('/');
  Serial.print(abSosp[1]); Serial.print('/');
  Serial.print(abSosp[2]);
  Serial.print("  lleno: ");   Serial.print(abFrenteLleno ? 1 : 0);
  Serial.print("  bloqueo: "); Serial.println(abSolido ? 1 : 0);
}
