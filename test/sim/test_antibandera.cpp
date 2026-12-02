// Pruebas del filtro anti-banderas sobre el sketch completo (loop()).
#include "arduino_stub.h"
#include <cstring>

unsigned long g_ms = 5000; int g_pin[32]; int g_a6 = 0;
unsigned int OCR1A, OCR1B, ICR1 = 799, TCCR1A, TCCR1B; SerialS Serial;

void loop();
extern int pwmIzqAct, pwmDerAct, dirIzqActual, dirDerActual;
extern bool abSolido;
extern byte abSosp[3];

static int fallos = 0; static const char* actual = "";
#define CHECK(c) do { if (!(c)) { fallos++; printf("  FALLA %s:%d [%s] %s\n", __FILE__, __LINE__, actual, #c); return; } } while (0)
#define TEST(n) static void n(); static struct R_##n { R_##n() { registrar(#n, n); } } r_##n; static void n()

typedef void (*Fn)(); static const char* nombres[32]; static Fn fns[32]; static int nPruebas = 0;
static void registrar(const char* n, Fn f) { nombres[nPruebas] = n; fns[nPruebas++] = f; }

// I DI C DD D  (A2..A5 digitales, A6 analogico)
static void set(int I, int DI, int C, int DD, int D) { g_pin[A2]=I; g_pin[A3]=DI; g_pin[A4]=C; g_pin[A5]=DD; g_a6 = D ? 900 : 100; }
static void paso() { loop(); g_ms++; }
static const char* mov() {
  if (pwmIzqAct == 0 && pwmDerAct == 0) return "PARADO";
  if (dirIzqActual == 1 && dirDerActual == 0) return pwmIzqAct == pwmDerAct ? "ADELANTE" : "ARCO";
  if (dirIzqActual == 0 && dirDerActual == 0) return "GIRA_IZQ";
  if (dirIzqActual == 1 && dirDerActual == 1) return "GIRA_DER";
  return "REVERSA";
}
// Estado limpio: sin sensores el tiempo suficiente para salir de la ventana
// de inicio, soltar el bloqueo y olvidar toda la sospecha (2 niveles x 1500 ms).
static void limpio() { set(0,0,0,0,0); for (int i = 0; i < 4000; i++) paso(); }

TEST(frente_lleno_bloquea_al_instante) {
  set(0,1,1,1,0); paso();
  CHECK(abSolido);
  set(1,0,0,0,0);                         // C se corta, bandera roza lateral izq
  for (int i = 0; i < 100; i++) { paso(); CHECK(strcmp(mov(), "GIRA_IZQ") != 0); }
}
TEST(c_mas_diagonal_no_bloquea_al_instante) {
  set(0,1,1,0,0); for (int i = 0; i < 20; i++) paso();
  CHECK(!abSolido);
}
TEST(contacto_en_angulo_sin_banderas_no_sube_sospecha) {
  // Robot sin banderas tocado en angulo: C + DI juntos (objeto ancho), C se
  // corta antes de 60 ms y DI sigue. No es una bandera: no sube la sospecha.
  set(0,1,1,0,0); for (int i = 0; i < 30; i++) paso();
  set(0,1,0,0,0); for (int i = 0; i < 20; i++) paso();
  CHECK(abSosp[1] == 0);
}
TEST(empuje_en_angulo_con_corte_de_c_sigue_recto) {
  // Primer contacto en angulo con corte rapido de C (lo que antes subia la
  // sospecha), luego empujando en angulo (C + DI) C se corta 3 ms una vez:
  // al volver C debe seguir empujando recto, no girar alejandose del rival.
  set(0,1,1,0,0); for (int i = 0; i < 30; i++) paso();
  set(0,1,0,0,0); for (int i = 0; i < 20; i++) paso();
  for (int t = 0; t < 300; t++) {
    set(0,1,(t >= 100 && t < 103) ? 0 : 1,0,0); paso();
    if (t >= 104) CHECK(strcmp(mov(), "ADELANTE") == 0);
  }
}
TEST(c_estable_60ms_bloquea) {
  set(0,0,1,0,0); for (int i = 0; i < 59; i++) paso();
  CHECK(!abSolido);
  for (int i = 0; i < 3; i++) paso();
  CHECK(abSolido);
}
TEST(cortina_ondeando_suelta_el_bloqueo) {
  // La primera vez que aparece no se sabe que ondea; una vez que parpadea,
  // el bloqueo no se renueva y cae antes de AB_T_BLOQUEO.
  for (int t = 0; t < 400; t++) { set(0,1,(t/10)%2,1,0); paso(); if (t >= 200) CHECK(!abSolido); }
}
TEST(rampa_escalera_hasta_250) {          // desde reposo, C fijo
  // 80 -> 200 en pasos de 20 cada 80 ms (igual que antes); luego un ultimo
  // escalon mas lento: 120 ms despues de llegar a 200 sube a 250 y se queda.
  set(0,0,1,0,0);
  int esperado[] = {80,100,120,140,160,180,200};
  for (int k = 0; k < 7; k++) { paso(); CHECK(pwmIzqAct == esperado[k]); for (int i = 0; i < 79; i++) paso(); }
  // t = 560 desde el 200 (que llego en t = 480): faltan 40 ms para 120 ms
  for (int i = 0; i < 40; i++) { paso(); CHECK(pwmIzqAct == 200); }
  paso(); CHECK(pwmIzqAct == 250 && pwmDerAct == 250);
  for (int i = 0; i < 200; i++) { paso(); CHECK(pwmIzqAct == 250); }
}
TEST(reg_lateral_ondeando_no_gira) {
  for (int t = 0; t < 300; t++) { set(0,0,0,0,(t/10)%2); paso(); CHECK(strcmp(mov(), "GIRA_DER") != 0); }
}
TEST(reg_empuje_con_bandera_rozando) {
  int maxPwm = 0;
  for (int t = 0; t < 600; t++) {
    if (t < 300) set(0,0,1,0,0); else if (t < 420) set(1,0,0,0,0); else set(0,0,1,0,0);
    paso(); CHECK(strcmp(mov(), "GIRA_IZQ") != 0);
    if (pwmIzqAct > maxPwm) maxPwm = pwmIzqAct;
  }
  CHECK(maxPwm == 200);
}
TEST(reg_centro_ondea_y_diagonal_firme) {
  bool giro = false;
  for (int t = 0; t < 100; t++) { set(0,1,(t/15)%2,0,0); paso(); if (!strcmp(mov(), "GIRA_IZQ")) giro = true; }
  CHECK(giro);
}
TEST(reg_paso_de_largo) {
  int tGiro = -1;
  for (int t = 0; t < 300; t++) {
    if (t < 40) set(0,0,1,0,0); else if (t < 45) set(0,0,0,0,0); else set(0,0,0,0,1);
    paso(); if (tGiro < 0 && !strcmp(mov(), "GIRA_DER")) tGiro = t;
  }
  CHECK(tGiro >= 45 && tGiro <= 46);
}

int main() {
  g_pin[A0] = 1; g_pin[A1] = 1;           // sin linea (negro)
  for (int i = 0; i < nPruebas; i++) {
    actual = nombres[i]; int antes = fallos;
    limpio(); fns[i]();
    printf("%s %s\n", fallos == antes ? "PASA " : "FALLA", nombres[i]);
  }
  printf("%d/%d pruebas pasan\n", nPruebas - fallos, nPruebas);
  return fallos ? 1 : 0;
}
