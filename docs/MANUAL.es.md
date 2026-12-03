# Metcha Slope: Manual de usuario

*English: [MANUAL.md](MANUAL.md)*

![Temas del panel de Metcha Slope](../res/preview.png)

## Índice

1. [Descripción general](#1-descripción-general)
2. [Instalación](#2-instalación)
3. [Distribución del panel](#3-distribución-del-panel)
4. [Canales de función (1 y 4)](#4-canales-de-función-1-y-4)
5. [Atenuversores y offsets (canales 2 y 3)](#5-atenuversores-y-offsets-canales-2-y-3)
6. [Salidas y bus de mezcla](#6-salidas-y-bus-de-mezcla)
7. [Luces](#7-luces)
8. [Menú del botón derecho](#8-menú-del-botón-derecho)
9. [Ideas de patch](#9-ideas-de-patch)
10. [Referencia técnica](#10-referencia-técnica)
11. [Solución de problemas](#11-solución-de-problemas)

---

## 1. Descripción general

Metcha Slope es un generador de funciones doble para VCV Rack 2, al estilo de
los módulos de "computadora analógica" del mundo Eurorack. En un solo módulo
tienes:

- **Dos canales de función (1 y 4).** Cada uno puede ser una envolvente, un
  LFO, un limitador de slew / portamento, un retardo de triggers o incluso un
  oscilador de audio, según cómo lo conectes.
- **Dos canales de señal/offset (2 y 3).** Entradas normalizadas a +10 V y
  +5 V, así que sus knobs funcionan como fuentes de tensión fija cuando no
  hay nada conectado.
- **Cuatro atenuversores**, uno por canal.
- **Un bus de mezcla** con salidas SUM, INV (suma invertida) y OR (máximo).
- **Salidas de gate**: EOR (End of Rise, fin de subida) en el canal 1 y EOC
  (End of Cycle, fin de ciclo) en el canal 4.
- **Tres temas de panel**: Black (por defecto), White y Gray.

El módulo es monofónico (una voz por cable).

## 2. Instalación

1. Ve a la [página de Releases](https://github.com/inforlk/Metcha-Slope/releases/latest)
   y descarga el archivo `.vcvplugin` de tu sistema:
   - `win-x64`: Windows
   - `lin-x64`: Linux
   - `mac-x64`: macOS con procesador Intel
   - `mac-arm64`: macOS con Apple Silicon (M1, M2, M3…)
2. En Rack, abre *Help → Open user folder*.
3. Copia el `.vcvplugin` en la carpeta `plugins-<sistema>-<cpu>`
   (por ejemplo `plugins-win-x64`).
4. Reinicia Rack. El módulo aparece en el navegador como **Metcha Slope**,
   marca **Metcha**.

Para actualizar, copia el nuevo `.vcvplugin` en la misma carpeta y reinicia
Rack.

## 3. Distribución del panel

El panel es simétrico:

| Zona | Qué hay |
|---|---|
| **Columna izquierda** | Canal 1: TRIG, IN, botón CYCLE, RISE, FALL, CURVE, entradas de CV RISE / BOTH / FALL, entrada de gate CYCLE, EOR y UNITY. |
| **Columna derecha** | Canal 4: los mismos controles que el canal 1, pero con EOC en lugar de EOR. |
| **Centro** | IN 2 e IN 3, y los cuatro knobs atenuversores, numerados del 1 al 4 de arriba abajo. |
| **Fila inferior** | OUT 1, OUT 2, OUT 3 y OUT 4, y después OR, SUM e INV. |

## 4. Canales de función (1 y 4)

Los canales 1 y 4 son iguales, salvo por su salida de gate (EOR en el canal 1,
EOC en el canal 4).

### 4.1 Cómo funciona la función

Un canal de función genera una tensión que **sube** hasta un objetivo y luego
**baja**, a las velocidades que marcan RISE y FALL. Funciona de tres formas:

- **Disparado.** Un trigger en TRIG dispara un ciclo completo: sube desde el
  nivel actual hasta 8 V y luego baja al reposo (0 V, o el nivel de IN). Así
  obtienes una envolvente AR (Attack-Release).
- **Slew.** Con un cable en IN, la salida sigue la tensión de entrada, pero
  no puede moverse más rápido de lo que permiten RISE (al subir) y FALL (al
  bajar). Es portamento / lag / limitador de slew.
- **Ciclo.** Con CYCLE activado, la función se redispara sola al final de
  cada bajada y se convierte en un LFO (o en un oscilador con tiempos cortos).

Se pueden combinar. Por ejemplo, con IN conectado y un trigger en TRIG, la
salida salta hasta 8 V y luego vuelve a lo que esté haciendo la entrada.

### 4.2 Controles

| Control | Descripción |
|---|---|
| **TRIG** (entrada) | Un flanco de subida por encima de 2,5 V (se rearma por debajo de 1 V) dispara un ciclo completo. Los triggers que llegan **durante la subida se ignoran**; un trigger **durante la bajada vuelve a empezar la subida** desde el nivel actual. |
| **IN** (entrada) | Señal a seguir (slew). Sin nada conectado, el nivel de reposo es 0 V. |
| **RISE** (knob) | Tiempo de subida, de 0,5 ms (todo a la izquierda) a unos 4,4 minutos (todo a la derecha). La escala es exponencial, así que el knob es preciso en tiempos cortos. En el centro son unos 0,36 s. |
| **FALL** (knob) | Tiempo de bajada, con el mismo rango que RISE. |
| **CURVE** (knob) | Forma de la subida y la bajada. Izquierda: **LOG** (empieza rápido y acaba lento). Centro: **LIN** (líneas rectas). Derecha: **EXP**, que llega a hiperexponencial en el extremo (empieza lento y acaba muy rápido). |
| **CYCLE** (botón) | Activa o desactiva el modo ciclo. La luz de al lado indica cuándo está ciclando. |
| **RISE** (entrada de CV) | CV lineal que se suma al knob RISE. Tensión positiva hace la subida **más larga**; negativa, más corta. ±8 V recorren todo el rango del knob. |
| **FALL** (entrada de CV) | Igual que el CV de RISE, para la bajada. |
| **BOTH** (entrada de CV) | CV exponencial para subida y bajada a la vez: **+1 V hace toda la función el doble de rápida**, −1 V el doble de lenta. Úsala como entrada de afinación tipo V/Oct cuando el canal funciona como oscilador. |
| **CYCLE** (entrada de gate) | Un gate de 2,5 V o más activa el modo ciclo. Funciona junto con el botón: cicla si cualquiera de los dos está activo. |
| **UNITY** (salida) | La salida de la función, sin pasar por el atenuversor. De 0 a 8 V cuando se dispara o cicla; con IN conectado, sigue a la entrada (±10 V). |
| **EOR** (salida, solo canal 1) | End of Rise. 10 V desde que la función llega al pico hasta el final de la bajada; 0 V durante la subida y en reposo. |
| **EOC** (salida, solo canal 4) | End of Cycle. 10 V en reposo; baja a 0 V mientras la función sube o baja, y vuelve a 10 V al final de la bajada. En modo ciclo da un pulso corto al final de cada ciclo (hasta 1 ms). |

### 4.3 Rango de tiempos

| Ajuste | Tiempo por etapa |
|---|---|
| Knob todo a la izquierda | 0,5 ms |
| Knob en el centro | unos 0,36 s |
| Knob todo a la derecha | unos 4,4 min |
| Con CV de RISE/FALL positivo | hasta 25 min |
| Con CV de BOTH positivo | hasta 0,05 ms |

Con RISE y FALL al mínimo y CYCLE activado, el canal cicla a 1 kHz
aproximadamente. Con el CV de BOTH puede subir más dentro del rango de audio.

### 4.4 Dar forma al LFO

Con CYCLE activado, el equilibrio entre RISE y FALL decide la forma de onda:

- RISE corto, FALL largo: **diente de sierra descendente** (rampa hacia abajo).
- RISE = FALL: **triángulo**.
- RISE largo, FALL corto: **diente de sierra ascendente** (rampa hacia arriba).

Después CURVE la redondea o la afila: hacia LOG se vuelve más "redonda",
parecida a una senoidal; hacia EXP se vuelve puntiaguda.

## 5. Atenuversores y offsets (canales 2 y 3)

Los cuatro knobs del centro son atenuversores: escalan y/o invierten la señal
de su canal.

| Knob | Fuente | Rango |
|---|---|---|
| **1** | Función del canal 1 (la misma señal que UNITY 1) | ×−1 … ×+1 |
| **2** | IN 2 (normalizada a **+10 V**) | ×−2 … ×+2 |
| **3** | IN 3 (normalizada a **+5 V**) | ×−2 … ×+2 |
| **4** | Función del canal 4 (la misma señal que UNITY 4) | ×−1 … ×+1 |

En el centro la ganancia es 0 (silencio). Hacia la derecha la ganancia es
positiva; hacia la izquierda invierte la señal.

**Offsets.** Sin nada conectado en IN 2 o IN 3, los knobs 2 y 3 se convierten
en fuentes de tensión fija:

- Knob 2: de −20 V a +20 V en teoría, limitado a ±10 V en la salida.
- Knob 3: de −10 V a +10 V.

Estos offsets sirven para desplazar otra señal en el bus SUM o como fuentes de
CV manuales.

**Ganancia.** Cuando conectas algo en IN 2 o IN 3, el rango ×2 te deja
amplificar señales pequeñas, no solo atenuarlas.

## 6. Salidas y bus de mezcla

| Salida | Descripción |
|---|---|
| **OUT 1 … OUT 4** | Cada canal después de su atenuversor, limitado a ±10 V. |
| **SUM** | Suma de todos los canales del bus, limitada a ±10 V. |
| **INV** | SUM invertida (SUM × −1). |
| **OR** | La tensión más alta entre los canales del bus (OR analógico / máximo), de 0 a 10 V. Por OR nunca salen tensiones negativas. |

> **Importante: conectar una OUT saca ese canal del bus.**
> Si conectas un cable en OUT 2, el canal 2 deja de entrar en SUM, INV y OR.
> Así puedes sacar un canal por separado, o mezclar solo los canales que
> quieras.

## 7. Luces

| Luz | Significado |
|---|---|
| UNITY 1 / UNITY 4 | Verde para tensión positiva, roja para negativa. El brillo sigue el nivel. |
| OUT 1 … OUT 4 | Verde / roja según el nivel de cada canal tras el atenuversor. |
| SUM | Verde / roja según el nivel de SUM. |
| EOR / EOC | Amarilla cuando el gate está alto. |
| CYCLE | Encendida cuando el modo ciclo está activo (por el botón o por la entrada de gate). |

## 8. Menú del botón derecho

- **Panel theme**: elige **Black** (por defecto), **White** o **Gray**. El
  tema se guarda con el patch.
- **Bypass** (Ctrl+E): IN 1 pasa directamente a UNITY 1, e IN 4 a UNITY 4.

## 9. Ideas de patch

**Envolvente AR.** Gate o trigger → TRIG 1, UNITY 1 → entrada de CV de un VCA.
RISE es el ataque, FALL el release y CURVE la forma (EXP suena más
"pegada" y percusiva).

**LFO de forma variable.** Activa CYCLE. Mueve RISE y FALL para pasar de
rampa a triángulo a diente de sierra, y CURVE para redondearlo. Sácalo por
UNITY (0-8 V) o por OUT con el atenuversor para ajustar profundidad y
polaridad.

**Portamento.** Pitch del secuenciador → IN 1, UNITY 1 → V/OCT de un VCO. RISE
fija el glide hacia arriba y FALL hacia abajo, así que pueden ser distintos.

**Oscilador de audio.** CYCLE activado, RISE y FALL cerca del mínimo, y el CV de
BOTH como control de afinación (+1 V = una octava arriba). El equilibrio
RISE/FALL cambia el timbre.

**Retardo de triggers.** Trigger → TRIG 4, EOC → destino. El trigger sale
retrasado el tiempo total RISE + FALL del canal 4. Parecido con EOR en el
canal 1, que sube tras el tiempo de RISE.

**Divisor de reloj.** Reloj → TRIG 1. Como los triggers se ignoran durante la
subida, un RISE largo se salta pulsos del reloj: un divisor sencillo.

**Canales encadenados.** EOC 4 → TRIG 1, y EOR → TRIG 4. Cada canal dispara al
otro y se crean formas o ritmos complejos en bucle.

**Offset y mezcla.** Envolvente en el canal 1, LFO en el canal 4 y el knob 3
sin nada conectado como offset. Saca el resultado por SUM: una envolvente con
vibrato sobre una tensión base. INV te da lo mismo, invertido.

**Seguidor de envolvente (aproximado).** Audio → IN 1 con RISE corto y FALL
largo. UNITY sigue los picos de la señal. Funciona mejor con una señal
rectificada.

**Selector de la tensión más alta.** Dos secuencias o LFOs en los canales 2 y
3, y saca OR: siempre da la más alta de las dos (útil para "lógica melódica").

## 10. Referencia técnica

| Parámetro | Valor |
|---|---|
| Formato | Módulo de VCV Rack 2, 20 HP |
| Slug de plugin / módulo | `Metcha` / `MetchaSlope` |
| Polifonía | Monofónico |
| Nivel de pico de la función | 8 V |
| Umbral de TRIG | 2,5 V al subir, 1 V para rearmar (Schmitt trigger) |
| Umbral del gate CYCLE | 2,5 V |
| Tiempo por etapa | 0,5 ms … ~4,4 min con el knob; 0,05 ms … 25 min con CV |
| Ciclo máximo (knobs) | unos 1 kHz |
| CV de RISE / FALL | Lineal, ±8 V = rango completo, + = más largo |
| CV de BOTH | Exponencial, 1 V/octava, + = más rápido |
| Salidas de gate (EOR / EOC) | 0 V / 10 V |
| OUT, SUM, INV | Limitadas a ±10 V |
| OR | 0 … 10 V |
| Normalización de IN 2 / IN 3 | +10 V / +5 V |
| Rango de atenuversores | ×±1 (canales 1 y 4), ×±2 (canales 2 y 3) |
| Licencia | GPL-3.0-or-later |

## 11. Solución de problemas

**El módulo no aparece en Rack.** Comprueba que has bajado el archivo de tu
sistema (en un Mac con Apple Silicon usa `mac-arm64`) y que está en la carpeta
`plugins-…` correcta. Reinicia Rack por completo.

**macOS bloquea el plugin.** Las versiones de Mac no están firmadas. Si Rack no
puede cargarlo, revisa *Ajustes del Sistema → Privacidad y seguridad*. Por
favor, avisa del problema en GitHub.

**TRIG no responde.** Los triggers se ignoran mientras la función sube. Acorta
RISE, o comprueba que tu trigger supera los 2,5 V.

**SUM / OR no sacan nada de un canal.** Probablemente la OUT de ese canal está
conectada: las OUT conectadas salen del bus.

**Los canales 2 o 3 sacan una tensión constante.** Es el offset de la
normalización (+10 V / +5 V). Pon el knob en el centro para tener 0 V, o
conecta una señal en IN 2 / IN 3.

**Avisar de un error:** [GitHub Issues](https://github.com/inforlk/Metcha-Slope/issues).
