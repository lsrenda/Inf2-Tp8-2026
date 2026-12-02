/*
 * TP8 - Informática II - Programación Orientada a Objetos
 * Ejercicio 3: Control de tiempo (clase Timer)
 *
 * Sólo se usa millis(); ninguna librería extra.
 * Comandos por monitor serial (9600 baudios):
 *   'A'            -> inicia / reanuda el temporizador
 *   'D' (o cualquier otro carácter distinto de A y R) -> lo detiene
 *   'R'            -> lo resetea (vuelve a 0 y queda detenido)
 */

#include <Arduino.h>

class Timer {
  private:
    bool corriendo;
    unsigned long inicio;      // millis() al momento de iniciar
    unsigned long acumulado;   // tiempo ya acumulado en corridas anteriores (ms)

  public:
    Timer() : corriendo(false), inicio(0), acumulado(0) {}

    // Inicia o reanuda (si ya corre, no hace nada)
    void iniciar() {
      if (!corriendo) {
        inicio = millis();
        corriendo = true;
      }
    }

    // Detiene y conserva el tiempo acumulado
    void detener() {
      if (corriendo) {
        acumulado += millis() - inicio;
        corriendo = false;
      }
    }

    // Vuelve a cero y detiene
    void reiniciar() {
      corriendo = false;
      acumulado = 0;
      inicio = 0;
    }

    bool estaCorriendo() { return corriendo; }

    // Tiempo total transcurrido en ms
    unsigned long tiempoMs() {
      return corriendo ? acumulado + (millis() - inicio) : acumulado;
    }

    // Imprime el tiempo con formato mm:ss.mmm
    void imprimir() {
      unsigned long t = tiempoMs();
      unsigned long min = t / 60000UL;
      unsigned long seg = (t / 1000UL) % 60UL;
      unsigned long ms  = t % 1000UL;

      if (min < 10) Serial.print('0');
      Serial.print(min);
      Serial.print(':');
      if (seg < 10) Serial.print('0');
      Serial.print(seg);
      Serial.print('.');
      if (ms < 100) Serial.print('0');
      if (ms < 10)  Serial.print('0');
      Serial.println(ms);
    }
};

Timer cronometro;
const unsigned long PERIODO_IMPRESION = 500;   // ms entre impresiones mientras corre
unsigned long ultimaImpresion = 0;

void setup() {
  Serial.begin(9600);
  Serial.println(F("=== TP8 - Ejercicio 3: Timer ==="));
  Serial.println(F("A = iniciar | D = detener | R = resetear"));
  cronometro.imprimir();
}

void loop() {
  // Procesa los caracteres recibidos
  while (Serial.available() > 0) {
    char c = toupper(Serial.read());

    if (c == '\n' || c == '\r' || c == ' ') continue;   // ignora fin de línea

    if (c == 'A') {
      cronometro.iniciar();
      Serial.println(F("> Iniciado"));
    } else if (c == 'R') {
      cronometro.reiniciar();
      Serial.println(F("> Reseteado"));
      cronometro.imprimir();
    } else {                       // 'D' u otro carácter distinto
      cronometro.detener();
      Serial.print(F("> Detenido en "));
      cronometro.imprimir();
    }
  }

  // Muestra el tiempo periódicamente mientras está corriendo
  if (cronometro.estaCorriendo() && millis() - ultimaImpresion >= PERIODO_IMPRESION) {
    ultimaImpresion = millis();
    cronometro.imprimir();
  }
}
