// Variables globales con el estado de cada sensor de presencia

// Lee todos los sensores de presencia (1 = detecta rival, 0 = no)
void leerSensores()
{
  rivali  = digitalRead(sizq);      // lateral izquierdo
  rivaldi = digitalRead(digizq);    // diagonal izquierdo
  rivalc  = digitalRead(sc);        // centro
  rivaldd = digitalRead(digder);    // diagonal derecho
  rivald  = (analogRead(sder) >= 500) ? 1 : 0;  // lateral derecho (A6 solo analogico)
}

// Imprime el estado por Serial, de izquierda a derecha
void imprimirSensores()
{
  Serial.print("I:");   Serial.print(rivali);
  Serial.print("  DI:"); Serial.print(rivaldi);
  Serial.print("  C:");  Serial.print(rivalc);
  Serial.print("  DD:"); Serial.print(rivaldd);
  Serial.print("  D:");  Serial.print(rivald);
  Serial.print("  | A6 raw: "); Serial.println(analogRead(sder));
}