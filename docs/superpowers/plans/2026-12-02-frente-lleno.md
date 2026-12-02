# Frente lleno — Plan de implementación

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Que el bloqueo inmediato de `AntiBandera.ino` solo se active con los 3 sensores frontales (DI + C + DD) encendidos, y no con C + una sola diagonal.

**Architecture:** Cambio local en la sección "3. OBJETIVO SOLIDO (BLOQUEO)" de `filtrarBanderas()`. Las pruebas son una simulación en el host (g++) que concatena las pestañas del sketch con stubs de Arduino, igual que lo hace el IDE.

**Tech Stack:** Arduino (C++ AVR, Nano), g++ en host para la simulación.

**Spec:** `docs/superpowers/specs/2026-12-02-frente-lleno-design.md`

## Global Constraints

- Solo se modifica `supernova/sumov4TETASSUPREMOpene/AntiBandera.ino`. Ningún otro `.ino` cambia.
- La rampa no se toca: `adelanteRampa()`, `V_RAMPA_INI = 80`, `PASO_RAMPA = 20`, `T_PASO_RAMPA = 80`.
- Velocidades sin cambios (`vAtaque = 200`, `vBusca = 120`, etc.).
- `AB_T_SOLIDO = 60`, `AB_T_BLOQUEO = 160` se mantienen.
- Las pruebas viven fuera de la carpeta del sketch (`test/sim/`) para que el IDE de Arduino no las compile.

## Review Focus

1. Robot sin banderas tocado en ángulo (solo C + DI): no debe girar hacia un lateral mientras C siga encendido; el bloqueo llega a los 60 ms de C estable. → `c_mas_diagonal_no_bloquea_al_instante` y `c_estable_60ms_bloquea`.
2. Bandera ancha ondeando frente a los 3 sensores: no debe bloquear. → `cortina_ondeando_no_bloquea`.
3. Rampa idéntica a la original al atacar con C: 80 → 200 en pasos de 20 cada 80 ms. → `rampa_intacta`.
4. Línea durante el bloqueo: `evitarLinea()` sigue teniendo prioridad (va antes del filtro en `loop()`); no se toca, sin prueba nueva.
5. Escenarios anti-bandera ya validados (bandera lateral ondeando, empuje con bandera rozando, centro ondeando + diagonal, paso de largo, giro fallido) siguen igual. → `regresiones_anti_bandera`.

---

### Task 1: Bloqueo inmediato solo con frente lleno

**Files:**
- Create: `test/sim/arduino_stub.h` (stubs de Arduino + prototipos que genera el IDE; contenido igual al usado en la sesión de validación anterior)
- Create: `test/sim/test_antibandera.cpp`
- Create: `test/sim/run.sh` (concatena en orden: `sumov4TETASSUPREMOpene.ino`, `AntiBandera.ino`, `Ataque.ino`, `Busqueda.ino`, `Imprimir.ino`, `Movimiento.ino`, con un salto de línea entre archivos; compila con `g++ -std=gnu++11 -Wall -Wextra` y ejecuta)
- Modify: `supernova/sumov4TETASSUPREMOpene/AntiBandera.ino` (sección 3 de `filtrarBanderas()` e `imprimirAntiBandera()`)

**Interfaces:**
- Consumes: globales del sketch `rivali..rivald`, `abSolido`, `pwmIzqAct`, `dirIzqActual`, `dirDerActual`; `loop()`.
- Produces: `bool abFrenteLleno` (global en `AntiBandera.ino`, true el ciclo en que DI, C y DD crudos están encendidos y C no parpadea).

Helpers del arnés: `set(I, DI, C, DD, D)` fija pines (A2..A5 digitales, A6 analógico 900/100); `paso()` corre `loop()` y avanza 1 ms; `mov()` devuelve `ADELANTE`, `ARCO`, `GIRA_IZQ`, `GIRA_DER`, `REVERSA` o `PARADO`. Cada prueba arranca de un estado limpio: 2000 ms sin sensores (fuera de la ventana de inicio y con la sospecha olvidada). Línea A0/A1 = 1 (negro).

- [ ] **Step 1: Escribir las pruebas**

```cpp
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
TEST(c_estable_60ms_bloquea) {
  set(0,0,1,0,0); for (int i = 0; i < 59; i++) paso();
  CHECK(!abSolido);
  for (int i = 0; i < 3; i++) paso();
  CHECK(abSolido);
}
TEST(cortina_ondeando_no_bloquea) {
  for (int t = 0; t < 200; t++) { set(0,1,(t/10)%2,1,0); paso(); CHECK(!abSolido); }
}
TEST(rampa_intacta) {                     // desde reposo, C fijo
  set(0,0,1,0,0);
  int esperado[] = {80,100,120,140,160,180,200};
  for (int k = 0; k < 7; k++) { paso(); CHECK(pwmIzqAct == esperado[k]); for (int i = 0; i < 79; i++) paso(); }
}
TEST(regresiones_anti_bandera) {
  // 1) lateral der ondeando 10/10 ms durante 300 ms: nunca GIRA_DER
  // 3) C fijo 300 ms y luego solo I 120 ms: nunca GIRA_IZQ y pwm llega a 200
  // 4) DI fijo + C ondeando cada 15 ms: aparece GIRA_IZQ antes de 100 ms
  // 5) C 40 ms, 5 ms nada, luego D fijo: GIRA_DER a los ≤ 46 ms
}
```

`TEST`/`CHECK` son macros del arnés: `CHECK` imprime archivo, línea y nombre de la prueba y marca fallo; `main` devuelve 1 si alguna falla.

- [ ] **Step 2: Correr y ver el fallo**

Run: `bash test/sim/run.sh`
Expected: FAIL solo en `c_mas_diagonal_no_bloquea_al_instante` (hoy C + DI bloquea al instante). Todas las demás PASS.

- [ ] **Step 3: Implementar en `AntiBandera.ino`**

En la sección 3, `solidoAhora` pasa a ser `abFrenteLleno || (cEstable && abActivo(AB_C, ahora) >= AB_T_SOLIDO)`, con `abFrenteLleno = cEstable && crudo[AB_DI] && crudo[AB_DD]`. Actualizar el comentario de la cabecera (punto 6) y el de la sección 3. En `imprimirAntiBandera()`, agregar `"  lleno: "` seguido de `abFrenteLleno ? 1 : 0` antes de `bloqueo`.

- [ ] **Step 4: Correr y ver que todo pasa**

Run: `bash test/sim/run.sh`
Expected: todas PASS, sin warnings del sketch.

- [ ] **Step 5: Commit y push a main**

```bash
git add test/sim supernova/sumov4TETASSUPREMOpene/AntiBandera.ino
git commit -m "Bloqueo inmediato solo con los 3 sensores frontales"
git push origin main
```
