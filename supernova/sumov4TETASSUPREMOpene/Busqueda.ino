//====================== BUSQUEDA ======================
//-----------BUSCAR CON SOLO GIRO EN SU EJE-------------


void buscar()
{
  // Giro rapido inicial (rival a un lado)
  if (primerGiro)
  {
    if (ultimoLado > 0) der(140);
    else                izq(140);
    return;
  }

  // Giro hacia el ultimo lado + avance corto, en ciclo
  unsigned long ahora = millis();

  if (faseBusqueda == 0)
  {
    if (ultimoLado > 0) der(vBusca);
    else                izq(vBusca);

    if (ahora - tFase >= T_BUSCA_GIRO)
    {
      faseBusqueda = 1;
      tFase = ahora;
    }
  }
  else
  {
    adelante(vBusca);

    if (ahora - tFase >= T_BUSCA_AVANCE)
    {
      faseBusqueda = 0;
      tFase = ahora;
    }
  }
}

//---------------------- BUSQUEDA CON UN MOTOR MAS RAPIDO ----------------------
const int V_RAPIDO = 120;   // motor externo del arco
const int V_LENTO  = 40;    // motor interno (0 = pivote sobre una rueda)

void buscarArco()
{
  if (!cambiarDir(1, 0)) return;
  enMovimiento = true;

  if (ultimoLado > 0)
    setPWM(V_RAPIDO, V_LENTO);   // arco a la derecha
  else
    setPWM(V_LENTO, V_RAPIDO);   // arco a la izquierda
}