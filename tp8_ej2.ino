/*
 * TP8 - Informática II - Programación Orientada a Objetos
 * Ejercicio 2: Control de LEDs
 *
 * 2.1 Clase Led (encender, apagar, parpadear)
 * 2.2 Varios objetos Led con distintos pines, controlados de forma independiente
 * 2.3 Los LEDs reaccionan a un sensor simulado (SensorTemperatura del Ej. 1)
 *
 * Conexión: LED verde -> D8, LED amarillo -> D9, LED rojo -> D10
 *           (cada LED con resistencia de 220 ohm a GND)
 */

#include <Arduino.h>

// ======================= Clases del Ejercicio 1 =======================
// (copiadas del Ej. 1; sólo se necesita la base y el sensor de temperatura)

class Sensor {
  protected:
    float valor;
    const char* magnitud;
    const char* unidad;

  public:
    Sensor(const char* magnitud, const char* unidad)
      : valor(0), magnitud(magnitud), unidad(unidad) {}
    virtual ~Sensor() {}

    virtual void generarMedicion() { valor = random(0, 1001) / 10.0; }
    float leerMedicion() { return valor; }

    void imprimir() {
      Serial.print(magnitud);
      Serial.print(": ");
      Serial.print(valor, 1);
      Serial.print(' ');
      Serial.println(unidad);
    }
};

class SensorTemperatura : public Sensor {
  private:
    float minimo, maximo, pasoMax;

  public:
    SensorTemperatura(float minimo = 15.0, float maximo = 40.0, float pasoMax = 1.5)
      : Sensor("Temperatura", "C"), minimo(minimo), maximo(maximo), pasoMax(pasoMax) {
      valor = (minimo + maximo) / 2.0;
    }

    void generarMedicion() override {
      float delta = random(-100, 101) / 100.0 * pasoMax;
      valor = constrain(valor + delta, minimo, maximo);
    }
};

// ======================= 2.1 Clase Led =======================
class Led {
  private:
    uint8_t pin;
    bool encendido;
    bool parpadeando;
    unsigned long intervalo;      // ms entre cambios de estado al parpadear
    unsigned long ultimoCambio;   // instante del último cambio (millis)

    void escribir(bool nivel) {
      encendido = nivel;
      digitalWrite(pin, nivel ? HIGH : LOW);
    }

  public:
    Led(uint8_t pin)
      : pin(pin), encendido(false), parpadeando(false), intervalo(0), ultimoCambio(0) {}

    // Configura el pin como salida (llamar desde setup())
    void begin() {
      pinMode(pin, OUTPUT);
      escribir(false);
    }

    void encender() {
      parpadeando = false;     // un encendido fijo cancela el parpadeo
      escribir(true);
    }

    void apagar() {
      parpadeando = false;
      escribir(false);
    }

    // Inicia un parpadeo NO bloqueante con 'ms' entre cambios.
    // Si ya estaba parpadeando con el mismo intervalo no hace nada
    // (así se puede llamar en cada loop() sin reiniciar el parpadeo).
    void parpadear(unsigned long ms) {
      if (parpadeando && intervalo == ms) return;
      parpadeando = true;
      intervalo = ms;
      ultimoCambio = millis();
      escribir(true);
    }

    // Hay que llamarlo en cada vuelta de loop(): hace avanzar el parpadeo
    void actualizar() {
      if (parpadeando && (millis() - ultimoCambio >= intervalo)) {
        ultimoCambio = millis();
        escribir(!encendido);
      }
    }

    bool estaEncendido() { return encendido; }
    bool estaParpadeando() { return parpadeando; }
};

// ======================= 2.2 Objetos independientes =======================
Led ledVerde(8);
Led ledAmarillo(9);
Led ledRojo(10);

SensorTemperatura sTemp;

const unsigned long DURACION_DEMO = 6000;   // ms de demostración del punto 2.2
const unsigned long PERIODO_LECTURA = 1000; // ms entre lecturas del sensor
unsigned long ultimaLectura = 0;

void setup() {
  Serial.begin(9600);
  randomSeed(analogRead(A5));

  ledVerde.begin();
  ledAmarillo.begin();
  ledRojo.begin();

  // 2.2: cada LED con su propio comportamiento, al mismo tiempo
  ledVerde.encender();        // fijo
  ledAmarillo.parpadear(500); // lento
  ledRojo.parpadear(150);     // rápido

  Serial.println(F("=== TP8 - Ejercicio 2: LEDs ==="));
  Serial.println(F("Demo 2.2: verde fijo, amarillo 500 ms, rojo 150 ms..."));
}

// 2.3: reacción a la temperatura
//   < 25 C         -> verde fijo (normal)
//   25 C a 30 C    -> amarillo parpadeando lento (precaución)
//   > 30 C         -> rojo parpadeando rápido (alerta)
void reaccionarATemperatura(float t) {
  if (t < 25.0) {
    ledVerde.encender();
    ledAmarillo.apagar();
    ledRojo.apagar();
  } else if (t <= 30.0) {
    ledVerde.apagar();
    ledAmarillo.parpadear(500);
    ledRojo.apagar();
  } else {
    ledVerde.apagar();
    ledAmarillo.apagar();
    ledRojo.parpadear(150);
  }
}

void loop() {
  // Los tres LEDs avanzan su parpadeo sin bloquear el programa
  ledVerde.actualizar();
  ledAmarillo.actualizar();
  ledRojo.actualizar();

  // Durante la demo 2.2 sólo se muestran los comportamientos independientes
  if (millis() < DURACION_DEMO) return;

  // Pasada la demo: modo 2.3, los LEDs siguen al sensor
  if (millis() - ultimaLectura >= PERIODO_LECTURA) {
    ultimaLectura = millis();
    sTemp.generarMedicion();
    sTemp.imprimir();
    reaccionarATemperatura(sTemp.leerMedicion());
  }
}
