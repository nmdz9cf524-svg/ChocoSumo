# Frente lleno: bloqueo inmediato al confirmar contacto

## Intención
Un solo código que pelee bien contra robots con y sin banderas, sin cambiar
nada entre combates. Idea del dueño: atacar con todo cuando los 3 sensores
frontales (DI, C, DD) estén encendidos, porque eso asegura que el rival está
centrado y no es una bandera suelta.

## Metas
- Contra robots sin banderas: igual que hoy (C → recto con rampa 80→200),
  y sin soltar el empuje en el choque.
- Contra robots con banderas: el anzuelo nunca recibe el bloqueo inmediato.
- Confirmar no debe frenar: la velocidad y el impulso son la fuerza del robot.

## No metas / anti-metas
- No acercarse lento para confirmar (el rival decidiría el choque).
- No limitar la velocidad máxima si el frente no está lleno.
- No reescribir `atacar()`, `buscar*()` ni `evitarLinea()`.
- **No tocar la rampa** (`adelanteRampa()` y sus constantes quedan igual). Decisión del dueño.

## Restricciones
- Diagonales a 45° hacia afuera: los 3 LEDs se prenden con un robot de 10 cm
  solo a unos 2–5 cm (casi contacto); con banderas un poco antes.
- Sensores digitales, sin medir distancia. Rampa existente para no levantar la nariz.

## Enfoques
- **A (elegido):** frente lleno = bloqueo inmediato, montado sobre
  `AntiBandera.ino`. Cambia poco código y conserva la lógica probada.
  (Se propuso además acelerar la rampa; el dueño lo rechazó: la rampa no se toca.)
- B: solo 200 con frente lleno; si no, máximo 150. Descartado: llega débil
  contra robots rápidos sin banderas.
- C: máquina de estados nueva. Descartado: reemplaza la lógica probada; mucho riesgo.

## Diseño
1. **Detección** (en `filtrarBanderas()`): frente lleno = DI, C y DD crudos
   encendidos a la vez y C sin parpadeo (una cortina de bandera ondea).
   No pide tiempo mínimo: la geometría ya exige que esté cerca y sea ancho.
2. **Bloqueo más exigente:** el bloqueo existente (`abSolido`) se activa:
   - al instante con **frente lleno**, o
   - con **C estable durante `AB_T_SOLIDO` (60 ms)**, como hoy.
   **C + una sola diagonal ya NO bloquea al instante** (hoy sí). Así una
   bandera quieta frente a C con el cuerpo en una diagonal no provoca bloqueo.
   El bloqueo sigue igual: mantiene el empuje recto hasta 160 ms si C se corta
   e ignora laterales; una diagonal firme sola lo rompe.
3. Solo se modifica `AntiBandera.ino`. La rampa y el resto del código no se
   tocan. Con `ANTI_BANDERA = false` el comportamiento es el original.
4. `imprimirAntiBandera()` muestra también si hay frente lleno.

## Decisiones mías (revisables)
- Exigir C sin parpadeo para el frente lleno.
- Mantener el bloqueo en 160 ms.

## Para el constructor
- Valores finos (umbral de parpadeo, 160 ms) se calibran en pista con
  `imprimirAntiBandera()`.
- Validar en simulación: frente lleno = bloqueo inmediato; C + una diagonal
  = sin bloqueo inmediato; C solo estable 60 ms = bloqueo; cortina ondeando
  en los 3 = sin bloqueo; rampa idéntica a la original.
