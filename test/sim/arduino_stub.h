// Stubs minimos de Arduino para simular el sketch en el PC (g++).
// Los prototipos al final los genera solo el IDE de Arduino; aqui van a mano.
#include <cstdint>
#include <cstdio>
#include <algorithm>
typedef uint8_t byte;
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
enum { A0=14,A1,A2,A3,A4,A5,A6,A7 };
extern unsigned long g_ms; extern int g_pin[32]; extern int g_a6;
inline unsigned long millis(){return g_ms;}
inline void delay(unsigned long d){g_ms+=d;}
inline int digitalRead(int p){return g_pin[p];}
inline int analogRead(int p){return p==A6?g_a6:0;}
inline void digitalWrite(int,int){}
inline void pinMode(int,int){}
inline long map(long x,long a,long b,long c,long d){return (x-a)*(d-c)/(b-a)+c;}
using std::min; using std::max;
extern unsigned int OCR1A,OCR1B,ICR1,TCCR1A,TCCR1B;
enum {COM1A1=7,COM1B1=5,WGM11=1,WGM13=4,WGM12=3,CS10=0};
struct SerialS{void begin(int){} template<class T>void print(T){} template<class T>void println(T){} void println(){} };
extern SerialS Serial;
// prototipos (el IDE de Arduino los genera solo)
void setPWM(int,int); void rutinaInicio(); bool evitarLinea(); bool esperar(unsigned long); int rd();
void filtrarBanderas(); void imprimirAntiBandera(); unsigned long abActivo(byte,unsigned long); bool abParpadea(byte,byte); void abSubirSosp(byte,unsigned long);
bool atacar(); void iniciarGiroAtaque(int,unsigned long); void aplicarGiroAtaque(); void buscar(); void buscarArco();
void leerSensores(); void imprimirSensores(); bool cambiarDir(int,int); void liberarDir(); void adelante(int); void adelanteRampa(int);
void reversa(int); void izq(int); void der(int); void stop();
