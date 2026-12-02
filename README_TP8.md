# TP8 – Informática II – Programación Orientada a Objetos (Arduino / C++)

## Archivos

| Archivo | Contenido |
|---|---|
| `tp8_ej1.ino` | Clase `Sensor`, 3 sensores simulados + 1 sensor real (herencia) |
| `tp8_ej2.ino` | Clase `Led`, 3 objetos independientes, reacción al sensor de temperatura |
| `tp8_ej3.ino` | Clase `Timer` con `millis()`, controlada por el monitor serial |

Para compilar: cada `.ino` va en una carpeta con su mismo nombre (`tp8_ej1/tp8_ej1.ino`, etc.). Monitor serial a **9600 baudios**.

---

## Diagrama de conexión

### Ejercicio 1 (sólo el sensor real)

```
        Arduino                 LM35 (cara plana hacia vos)
   ┌─────────────┐             ┌───────────┐
   │          5V ├─────────────┤ 1  +Vs    │
   │          A0 ├─────────────┤ 2  Vout   │
   │         GND ├─────────────┤ 3  GND    │
   └─────────────┘             └───────────┘
```
- LM35: 10 mV/°C. Si usás **TMP36** (Tinkercad) la conexión es igual, pero creá el objeto con offset: `SensorAnalogicoReal sReal(A0, 0.5);`
- Los sensores de temperatura, luz y ultrasonido son **simulados**: no requieren conexión.

### Ejercicio 2 (LEDs)

```
   D8  ──[220Ω]──►|── GND     LED verde
   D9  ──[220Ω]──►|── GND     LED amarillo
   D10 ──[220Ω]──►|── GND     LED rojo
```
(ánodo/pata larga hacia la resistencia, cátodo/pata corta a GND)

### Ejercicio 3
No necesita componentes: sólo el cable USB y el monitor serial.

---

## Respuestas teóricas

### 1.2 – Métodos y atributos agregados en cada clase hija

**Clase base `Sensor`:** atributos `valor`, `magnitud`, `unidad`; métodos `generarMedicion()` (virtual), `leerMedicion()`, `imprimir()`, getters.

| Clase | Atributos agregados | Métodos agregados / redefinidos |
|---|---|---|
| `SensorTemperatura` | `minimo`, `maximo`, `pasoMax` | `generarMedicion()` (caminata aleatoria acotada), `estaEnAlerta(umbral)` |
| `SensorLuz` | `periodoMs`, `ruido` | `generarMedicion()` (senoide día/noche + ruido), `esOscuro(umbral)` |
| `SensorUltrasonido` | `distanciaMin`, `distanciaMax`, `tiempoEcho` | `generarMedicion()` (distancia variable + tiempo de eco ≈ 58 µs/cm), `getTiempoEcho()` |
| `SensorAnalogicoReal` | `pin`, `offsetV`, `muestras` | `begin()`, `generarMedicion()` (lee el ADC y promedia) |

`generarMedicion()` es **virtual**: se recorre un arreglo de `Sensor*` y cada objeto ejecuta su propia versión (polimorfismo).

### 1.4 – ¿Qué modificaría para agregar un sensor real?

La clase base **no cambia**. Sólo hay que:
1. Crear una clase hija (`SensorAnalogicoReal`) que reciba el **pin** en el constructor.
2. Agregar un método `begin()` para configurar el pin (`pinMode`) desde `setup()`.
3. **Redefinir `generarMedicion()`** para que, en vez de inventar un número, lea el hardware (`analogRead`) y lo convierta a la unidad física (V → °C con 10 mV/°C). Se promedian varias muestras para reducir ruido.
4. Instanciarla en el programa principal y agregarla al arreglo `Sensor*`: el resto del programa (`imprimir()`, lógica de LEDs) funciona sin tocar nada.

Se eligió el LM35 (analógico, sin librerías). Un sensor digital (DHT11, HC-SR04 real) seguiría el mismo esquema, cambiando la lectura dentro de `generarMedicion()`.

### 2.3 – Reglas de los LEDs según la temperatura simulada

| Temperatura | Comportamiento |
|---|---|
| < 25 °C | Verde fijo |
| 25 a 30 °C | Amarillo parpadeando cada 500 ms |
| > 30 °C | Rojo parpadeando cada 150 ms |

Los primeros 6 s se muestra la demo del punto 2.2 (verde fijo, amarillo lento, rojo rápido, a la vez). El parpadeo es **no bloqueante** (usa `millis()` y `actualizar()`), por eso los tres LEDs son realmente independientes.

### Ejercicio 3 – Comandos

| Carácter | Acción |
|---|---|
| `A` | Inicia / reanuda el temporizador |
| `D` (o cualquier otro distinto de `A` y `R`) | Lo detiene y muestra el tiempo |
| `R` | Lo resetea a 00:00.000 y queda detenido |

Se ignoran `\n` y `\r`, así que funciona con cualquier configuración de fin de línea del monitor serial. Formato: `mm:ss.mmm`.

---

## Cómo probar

- **Wokwi / Tinkercad:** pegá cada sketch en un proyecto nuevo (Arduino Uno). Para el Ej. 1, el sensor real en Tinkercad es el TMP36 (usar offset 0.5). En Wokwi podés usar un potenciómetro en A0 para ver cómo cambia el valor.
- **Placa real:** `arduino-cli compile --fqbn arduino:avr:uno tp8_ej1` (ajustá el FQBN a tu placa).

Nota: el código se verificó con un chequeo de sintaxis (g++ con un stub de Arduino.h); no se ejecutó en una placa ni en el simulador.
