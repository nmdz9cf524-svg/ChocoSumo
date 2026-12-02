# Frente lleno: bloqueo y acelerón al confirmar contacto

## Intención
Un solo código que pelee bien contra robots con y sin banderas, sin cambiar
nada entre combates. Idea del dueño: atacar con todo cuando los 3 sensores
frontales (DI, C, DD) estén encendidos, porque eso asegura que el rival está
centrado y no es una bandera suelta.

## Metas
- Contra robots sin banderas: igual que hoy (C → recto con rampa 80→200),
  y más fuerza en el choque.
- Contra robots con banderas: el anzuelo nunca recibe el bloqueo ni el acelerón.
- Confirmar no debe frenar: la velocidad y el impulso son la fuerza del robot.

## No metas / anti-metas
- No acercarse lento para confirmar (el rival decidiría el choque).
- No limitar la velocidad máxima si el frente no está lleno.
- No reescribir `atacar()`, `buscar*()` ni `evitarLinea()`.

## Restricciones
- Diagonales a 45° hacia afuera: los 3 LEDs se prenden con un robot de 10 cm
  solo a unos 2–5 cm (casi contacto); con banderas un poco antes.
- Sensores digitales, sin medir distancia. Rampa existente para no levantar la nariz.

## Enfoques
- **A (elegido):** frente lleno = bloqueo inmediato y rampa más rápida, montado
  sobre `AntiBandera.ino`. Cambia poco código y conserva la lógica probada.
- B: solo 200 con frente lleno; si no, máximo 150. Descartado: llega débil
  contra robots rápidos sin banderas.
- C: máquina de estados nueva. Descartado: reemplaza la lógica probada; mucho riesgo.

## Diseño
1. **Detección** (en `filtrarBanderas()`): frente lleno = DI, C y DD crudos
   encendidos a la vez y C sin parpadeo (una cortina de bandera ondea).
   No pide tiempo mínimo: la geometría ya exige que esté cerca y sea ancho.
2. **Bloqueo inmediato:** el frente lleno activa el bloqueo existente
   (`abSolido`) al instante, sin los 60 ms de `AB_T_SOLIDO`. El bloqueo ya
   mantiene el empuje recto hasta 160 ms si C se corta e ignora laterales.
3. **Acelerón:** variable global `rampaRapida`. `adelanteRampa()` usa
   `T_PASO_RAMPA_RAPIDA = 40` ms en vez de 80 mientras esté activa:
   80→200 en ~240 ms en lugar de ~480 ms. Se activa con frente lleno y se
   apaga cuando termina ese bloqueo.
4. Con `ANTI_BANDERA = false`, `rampaRapida` queda en false: comportamiento original.
5. `imprimirAntiBandera()` muestra también si hay frente lleno y rampa rápida.

## Decisiones mías (revisables)
- Paso rápido de 40 ms (punto medio entre no levantar la nariz y empujar fuerte).
- Exigir C sin parpadeo para el frente lleno.
- Mantener el bloqueo en 160 ms.

## Para el constructor
- Valores finos (40 ms, umbral de parpadeo) se calibran en pista con
  `imprimirAntiBandera()`.
- Validar en simulación: C solo = igual que antes; frente lleno = bloqueo
  inmediato y llegada a 200 en ~240 ms; cortina ondeando en los 3 = sin bloqueo.
