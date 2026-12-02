//====================== ATAQUE ======================
const int V_GIRO_ATAQUE = 120;
const unsigned long T_GIRO_DIAGONAL = 75;   // ms, ~45° (ajustar)
const unsigned long T_GIRO_LATERAL  = 100;  // ms, ~90° (ajustar)

// Devuelve true si hizo algo (ataque/giro); false si no hay rival -> buscar
bool atacar()
{
  // Centro: ataque directo, cancela cualquier giro
  if (rivalc) {
    giroAtaqueActivo = false;
    primerGiro = false;
    liberarDir();
    adelanteRampa(vAtaque);
    return true;
  }

  // Giro en curso: terminarlo
  if (giroAtaqueActivo) {
    if (millis() - tGiroAtaque < tGiroDuracion) {
      aplicarGiroAtaque();
      return true;
    }
    giroAtaqueActivo = false;
  }

  // Diagonales primero
  if (rivaldi && !rivaldd)      { iniciarGiroAtaque(-1, T_GIRO_DIAGONAL); return true; }
  if (rivaldd && !rivaldi)      { iniciarGiroAtaque( 1, T_GIRO_DIAGONAL); return true; }
  if (rivaldi && rivaldd)       { primerGiro = false; adelanteRampa(vAtaque);  return true; }

  // Laterales
  if (rivali && !rivald)        { iniciarGiroAtaque(-1, T_GIRO_LATERAL);  return true; }
  if (rivald && !rivali)        { iniciarGiroAtaque( 1, T_GIRO_LATERAL);  return true; }
  if (rivali && rivald)         { primerGiro = false; adelanteRampa(vAtaque);  return true; }

  return false;
}

void iniciarGiroAtaque(int dir, unsigned long duracion)
{
  primerGiro = false;
  ultimoLado = dir;            // para que la busqueda siga hacia ese lado
  giroAtaqueActivo = true;
  giroAtaqueDir = dir;
  tGiroAtaque = millis();
  tGiroDuracion = duracion;
  aplicarGiroAtaque();
}

void aplicarGiroAtaque()
{
  if (giroAtaqueDir > 0) der(V_GIRO_ATAQUE);
  else                   izq(V_GIRO_ATAQUE);
}