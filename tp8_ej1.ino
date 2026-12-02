/*
 * TP8 - Informática II - Programación Orientada a Objetos
 * Ejercicio 1: Simulación de sensores con clases
 *
 * Jerarquía:
 *   Sensor (clase base)
 *     |- SensorTemperatura   (simulado)
 *     |- SensorLuz           (simulado)
 *     |- SensorUltrasonido   (simulado)
 *     |- SensorAnalogicoReal (NO simulado: LM35 / TMP36 en un pin analógico)
 *
 * Salida: monitor serial a 9600 baudios.
 */

#include <Arduino.h>
#include <math.h>

// ---------------------------------------------------------------
// 1.1 Clase base Sensor
//   Atributos: valor, magnitud (y unidad)
//   Métodos:   leerMedicion() -> devuelve el último valor
//              generarMedicion() -> simula/obtiene un nuevo valor
// ---------------------------------------------------------------
class Sensor {
  protected:
    float valor;             // última medición
    const char* magnitud;    // qué mide ("Temperatura", "Luz", ...)
    const char* unidad;      // unidad de la magnitud ("C", "lux", "cm")

  public:
    Sensor(const char* magnitud, const char* unidad)
      : valor(0), magnitud(magnitud), unidad(unidad) {}

    virtual ~Sensor() {}

    // Simula un valor. Las clases hijas lo redefinen (polimorfismo).
    // Por defecto genera un número aleatorio entre 0.0 y 100.0.
    virtual void generarMedicion() {
      valor = random(0, 1001) / 10.0;
    }

    // Devuelve la última medición generada
    float leerMedicion() { return valor; }

    const char* getMagnitud() { return magnitud; }
    const char* getUnidad()   { return unidad; }

    // Muestra "Magnitud: valor unidad" en el monitor serial
    void imprimir() {
      Serial.print(magnitud);
      Serial.print(": ");
      Serial.print(valor, 1);
      Serial.print(' ');
      Serial.println(unidad);
    }
};

// ---------------------------------------------------------------
// 1.2 Sensor de temperatura simulado
//   Atributos extra: minimo, maximo, pasoMax (variación máxima por lectura)
//   Métodos extra:   estaEnAlerta(umbral)
//   Simula una "caminata aleatoria" acotada: cambia de a poco, como
//   lo haría una temperatura real.
// ---------------------------------------------------------------
class SensorTemperatura : public Sensor {
  private:
    float minimo, maximo, pasoMax;

  public:
    SensorTemperatura(float minimo = 15.0, float maximo = 40.0, float pasoMax = 1.5)
      : Sensor("Temperatura", "C"), minimo(minimo), maximo(maximo), pasoMax(pasoMax) {
      valor = (minimo + maximo) / 2.0;   // arranca en el punto medio
    }

    void generarMedicion() override {
      // variación aleatoria entre -pasoMax y +pasoMax
      float delta = random(-100, 101) / 100.0 * pasoMax;
      valor = constrain(valor + delta, minimo, maximo);
    }

    bool estaEnAlerta(float umbral) { return valor >= umbral; }
};

// ---------------------------------------------------------------
// 1.2 Sensor de luz simulado
//   Atributos extra: periodoMs (duración de un "día"), ruido
//   Métodos extra:   esOscuro(umbral)
//   Simula el ciclo día/noche con una senoide más algo de ruido.
// ---------------------------------------------------------------
class SensorLuz : public Sensor {
  private:
    unsigned long periodoMs;
    float ruido;

  public:
    SensorLuz(unsigned long periodoMs = 60000UL, float ruido = 30.0)
      : Sensor("Luz", "lux"), periodoMs(periodoMs), ruido(ruido) {}

    void generarMedicion() override {
      float fase = 2.0 * PI * (millis() % periodoMs) / (float)periodoMs;
      float base = 500.0 + 500.0 * sin(fase);              // 0 .. 1000 lux
      float n = random(-100, 101) / 100.0 * ruido;
      valor = constrain(base + n, 0.0, 1000.0);
    }

    bool esOscuro(float umbral) { return valor < umbral; }
};

// ---------------------------------------------------------------
// 1.2 Sensor de ultrasonido simulado (tipo HC-SR04)
//   Atributos extra: tiempoEcho (us), distanciaMin, distanciaMax
//   Métodos extra:   getTiempoEcho()
//   El HC-SR04 mide el tiempo de ida y vuelta del eco: ~58 us por cm.
// ---------------------------------------------------------------
class SensorUltrasonido : public Sensor {
  private:
    float distanciaMin, distanciaMax;
    unsigned long tiempoEcho;   // microsegundos

  public:
    SensorUltrasonido(float distanciaMin = 2.0, float distanciaMax = 400.0)
      : Sensor("Distancia", "cm"), distanciaMin(distanciaMin),
        distanciaMax(distanciaMax), tiempoEcho(0) {
      valor = 100.0;
    }

    void generarMedicion() override {
      // un objeto que se acerca/aleja hasta 20 cm por lectura
      float delta = random(-200, 201) / 10.0;
      valor = constrain(valor + delta, distanciaMin, distanciaMax);
      tiempoEcho = (unsigned long)(valor * 58.0);
    }

    unsigned long getTiempoEcho() { return tiempoEcho; }
};

// ---------------------------------------------------------------
// 1.4 Sensor REAL (no simulado)
//   Hereda de Sensor y redefine generarMedicion() para LEER el
//   hardware en lugar de inventar un número.
//   - LM35 : 10 mV/°C, sin offset            -> offsetV = 0.0
//   - TMP36: 10 mV/°C, offset de 500 mV      -> offsetV = 0.5
//   Atributos extra: pin, offsetV, muestras (promedio para reducir ruido)
// ---------------------------------------------------------------
class SensorAnalogicoReal : public Sensor {
  private:
    uint8_t pin;
    float offsetV;
    uint8_t muestras;

  public:
    SensorAnalogicoReal(uint8_t pin, float offsetV = 0.0, uint8_t muestras = 10)
      : Sensor("Temperatura real", "C"), pin(pin), offsetV(offsetV), muestras(muestras) {}

    void begin() { pinMode(pin, INPUT); }

    void generarMedicion() override {
      long suma = 0;
      for (uint8_t i = 0; i < muestras; i++) {
        suma += analogRead(pin);
        delay(2);
      }
      float adc = suma / (float)muestras;      // 0..1023
      float volts = adc * 5.0 / 1023.0;        // referencia de 5 V
      valor = (volts - offsetV) * 100.0;       // 10 mV por grado
    }
};

// ---------------------------------------------------------------
// 1.3 Programa principal
// ---------------------------------------------------------------
const uint8_t PIN_LM35 = A0;

SensorTemperatura   sTemp;
SensorLuz           sLuz;
SensorUltrasonido   sUltra;
SensorAnalogicoReal sReal(PIN_LM35);   // LM35 (offset 0). Para TMP36: (PIN_LM35, 0.5)

// Arreglo de punteros a la clase base: se recorre de forma polimórfica
Sensor* sensores[] = { &sTemp, &sLuz, &sUltra, &sReal };
const uint8_t N_SENSORES = sizeof(sensores) / sizeof(sensores[0]);

void setup() {
  Serial.begin(9600);
  randomSeed(analogRead(A5));   // pin flotante -> semilla distinta en cada arranque
  sReal.begin();
  Serial.println(F("=== TP8 - Ejercicio 1: sensores ==="));
}

void loop() {
  for (uint8_t i = 0; i < N_SENSORES; i++) {
    sensores[i]->generarMedicion();   // cada objeto ejecuta SU versión
    sensores[i]->imprimir();
  }
  Serial.println(F("---------------------------"));
  delay(1000);
}
