# REFERENCE_SPECIFICATION.md
## Graintable Synthesizer — Especificación Funcional de Referencia (Inspirado en Reason Studios Malström)

**Fuente documental principal:** Reason Studios — *Malström Synthesizer* (`https://docs.reasonstudios.com/reason13/malstrom-synthesizer`)  
**Propósito del documento:** Documentar de forma rigurosa la arquitectura, parámetros, flujo de señal y comportamiento del instrumento de referencia, separando explícitamente los hechos documentados de las interpretaciones DSP, decisiones de ingeniería y limitaciones o aproximaciones necesarias.

---

## 1. Funcionalidad Documentada (Según Documentación Oficial de Reason Studios)

### 1.1 Visión General del Instrumento
- Sintetizador polifónico de hasta **16 voces** (rango 1–16).
- Arquitectura basada en **Graintable Synthesis** (combinación de síntesis granular y síntesis wavetable).
- **2 Osciladores** independientes (`Osc A`, `Osc B`), cada uno con selector de Graintable, afinación, control de reproducción (`Index`, `Motion`, `Shift`), volumen y envolvente de amplitud `ADSR`.
- **2 Moduladores** (`Mod A`, `Mod B`) de baja frecuencia (LFO) con sincronización al tempo (`16` divisiones rítmicas), modo `One Shot`, selector de curva (`Curve`), selector de destino `A / Both / B` y perillas de cantidad bipolares.
- **2 Filtros multimodo** (`Filter A`, `Filter B`) con modos `LP12`, `BP12`, `Comb +`, `Comb -`, `AM`, tracking de teclado (`Kbd`), activación de envolvente (`Env`), `Freq` y `Res`.
- **1 Envolvente de filtro común** (`Filter Env`) compartida por ambos filtros, con `Attack`, `Decay`, `Sustain`, `Release`, `Inv` (inversión) y `Amt` (cantidad).
- **1 Waveshaper (`Shaper`)** ubicado antes de `Filter A`, con 5 modos (`Sine`, `Saturate`, `Clip`, `Quant`, `Noise`) y control `Amt`.
- **Sistema de Routing flexible** mediante botones de ruteo por módulo (incluyendo ruteo de Osc A/B hacia Shaper/Filter A o Filter B, Filter B hacia Shaper/Filter A en serie, y bypass a salida).
- **Controles de salida:** `Volume` maestro y `Spread` (anchura estéreo entre salidas A y B).
- **Controles de interpretación (`Play controls`):** `Polyphony` (1–16), `Porta` (portamento), `Legato` (comportamiento monofónico ligado cuando se superponen notas, polifónico si las notas están separadas y Polyphony > 1), `Pitch Bend` con `Range` (hasta 24 semitonos), `Mod Wheel`, matriz bipolar de `Velocity` (`Lvl A`, `Lvl B`, `F.env`, más `Atk`, `Shift`, `Mod` con selector `A/Both/B`) y matriz bipolar de `Mod Wheel` (`Index`, `Shift`, `Filter`, `Mod` con selector `A/Both/B`).
- **Diferencia clave en la cadena de señal:** Las envolventes de amplitud de `Osc A` y `Osc B` están colocadas **antes** de la sección de filtros, shaper y routing (es decir, la envolvente de amplitud moldea cada oscilador antes de entrar en filtros/shaper). En funcionamiento polifónico estándar, cada voz posee su propia instancia de filtros y envolvente de filtro.

### 1.2 Graintable Synthesis y Osciladores (`Osc A` / `Osc B`)
- Una **Graintable** está formada por una secuencia ordenada y contigua de segmentos periódicos de audio (**grains**), donde cada tabla tiene un número variable de grains (documentado explícitamente: desde tablas muy cortas como 3 grains hasta cientos como 333 grains), un **patrón de movimiento** predefinido (`Forward` o `Forward-Backward`) y una **velocidad de movimiento por defecto**.
- El oscilador realiza dos tareas independientes:
  1. Reproducir la Graintable (selección/recorrido de grains).
  2. Generar el pitch fundamental (frecuencia de reproducción periódica de los segmentos).
- Controles por oscilador:
  - **On/Off:** Activa o desactiva el oscilador.
  - **Graintable Selector:** Selección por categorías tímbricas ordenadas alfabéticamente.
  - **Octave:** `-4` a `+4` octavas (`0` = referencia A4 = 440 Hz en nota central).
  - **Semi:** `0` a `+12` semitonos.
  - **Cent:** `-50` a `+50` centésimas de semitono.
  - **Index:** Rango mostrado `0–127`. Define el grain inicial al recibir `Note On` y se mapea siempre al rango completo de grains de la tabla activa, sin importar su longitud real.
  - **Motion:** Controla la velocidad de avance entre grains según el patrón de la tabla. Posición central = velocidad normal por defecto de la tabla; izquierda = más lento (extremo izquierdo = `0`, reproducción estática en el grain de `Index`); derecha = más rápido. El patrón de movimiento (`Forward` o `Forward-Backward`) es propio de cada tabla y no es editable por el usuario.
  - **Shift:** Modifica el contenido armónico / espectro de formantes mediante resampling del segmento sin alterar el pitch fundamental percibido (al cambiar la tasa de lectura interna del grano manteniendo constante la tasa de repetición/pitch fundamental, se reproduce más o menos de la forma de onda del segmento).
  - **Vol:** Nivel de salida del oscilador hacia su envolvente/ruta.
  - **ADSR:** `Attack`, `Decay`, `Sustain`, `Release` por oscilador.

### 1.3 Moduladores (`Mod A` / `Mod B`)
- Controles comunes:
  - **On/Off**
  - **Curve:** Selector de forma de onda del LFO (incluye formas cíclicas y curvas de caída suave diseñadas para `One Shot`).
  - **Rate:** Frecuencia libre del LFO, o selector de una de **16 divisiones rítmicas** cuando `Sync` está activo.
  - **Sync:** Sincroniza el ciclo del modulador al tempo del DAW/secuenciador.
  - **One Shot:** Reproduce la curva una sola vez por nota (actuando como generador de envolvente).
  - **Selector A/Both/B:** Selecciona si modula al destino `A`, `B` o ambos (posición central).
- Destinos bipolares (centro = 0, izquierda = inversión de polaridad/onda, derecha = polaridad directa):
  - **Mod A:** `Pitch`, `Index`, `Shift`.
  - **Mod B:** `Motion`, `Vol`, `Filter`, `Mod A` (modulación cruzada sobre la cantidad total de `Mod A`).

### 1.4 Filtros (`Filter A` / `Filter B`) y Envolvente de Filtro
- Ambos filtros poseen parámetros idénticos: `On/Off`, `Mode`, `Kbd`, `Env`, `Freq`, `Res`.
- Modos documentados:
  - **LP 12:** Filtro paso bajo de 12 dB/octava.
  - **BP 12:** Filtro paso banda de 12 dB/octava por pendiente.
  - **Comb +:** Filtro peine con picos resonantes (retroalimentación positiva).
  - **Comb -:** Filtro peine con picos desplazados respecto a `Comb +`, produciendo atenuación característica de graves.
  - **AM:** Modulación en anillo / amplitud contra un oscilador senoidal interno cuya frecuencia es controlada por `Freq`, y cuyo balance limpio/modulado es controlado por `Res`.
- **Filter Envelope:** Envolvente `ADSR` común + `Inv` (inversión) + `Amt` (profundidad de apertura respecto a la frecuencia base).

### 1.5 Shaper
- Ubicado antes de `Filter A`.
- Controles: `On/Off`, `Mode`, `Amt`.
- Modos documentados:
  - **Sine:** Saturación sinusoidal suave y redondeada.
  - **Saturate:** Saturación rica tipo overdrive suave.
  - **Clip:** Recorte digital (clipping duro).
  - **Quant:** Cuantización / reducción de resolución (efecto lo-fi / 8-bit).
  - **Noise:** Multiplicación de la señal por ruido (ring modulation con ruido).

### 1.6 Routing y Salida
- Flujos documentados:
  - **Osc A -> Shaper/Filter A** (o directo a salida A si `Filter A` y `Shaper` están apagados o ruteo directo).
  - **Osc A -> Filter B** (exclusivo de Osc A: permite procesamiento paralelo Osc A -> Filter A y Osc A -> Filter B).
  - **Osc B -> Shaper/Filter A** o **Osc B -> Filter B** (Osc B puede ir a `Filter B` y de ahí en serie a `Shaper/Filter A`, pero **no** a ambos filtros en paralelo como Osc A).
  - **Filter B -> Shaper/Filter A** (conexión en serie de Filter B hacia la entrada de Shaper/Filter A).
- **Salidas:** Canal A (izquierdo cuando se aplica `Spread`) y Canal B (derecho cuando se aplica `Spread`). `Spread = 0` suma ambos canales al centro (mono dual); `Spread > 0` separa progresivamente el paneo estéreo de A (izquierda) y B (derecha).

---

## 2. Interpretación Técnica Necesaria (Aspectos No Especificados Matemáticamente en el Manual)

El manual describe el comportamiento funcional, pero no publica fórmulas DSP internas ni tablas exactas de parámetros propietarios. Se requieren las siguientes interpretaciones técnicas:

1. **Síntesis Graintable (Desacoplamiento Pitch vs. Formante/Shift vs. Motion):**
   - Cada Graintable es una secuencia de $N$ grains periódicos normalizados a una longitud fija por ciclo ($L = 2048$ muestras por grain en nuestro diseño, con mip-maps band-limited opcionales para evitar aliasing en agudos).
   - **Pitch fundamental:** Se determina por el acumulador de fase fundamental $\phi_{\text{pitch}} \in [0, 1)$, que avanza a razón de $f_0 / f_s$ por muestra, donde $f_0 = 440 \cdot 2^{(n_{\text{midi}} - 69 + \text{oct}\cdot 12 + \text{semi} + \text{cent}/100 + \text{bend} + \text{mod}_{\text{pitch}}) / 12}$.
   - **Lectura del grain y Shift:** Para reproducir un grain sin cambiar el pitch fundamental, dentro de cada ciclo fundamental $\phi_{\text{pitch}} \in [0, 1)$, el lector de fase interna del grain avanza como:
     $$\phi_{\text{grain}}(\phi_{\text{pitch}}) = \phi_{\text{pitch}} \cdot 2^{\text{shift\_octaves}}$$
     Cuando `Shift = 0`, $\phi_{\text{grain}}$ recorre exactamente `[0, 1)` por cada ciclo fundamental. Cuando `Shift > 0` (p. ej. hasta `+2` octavas), recorre el grain más rápido y se envuelve/ventanea dentro del ciclo fundamental, elevando los formantes sin alterar la frecuencia fundamental $f_0$. Cuando `Shift < 0` (hasta `-2` octavas), recorre solo una fracción del grain antes de reiniciar en el siguiente ciclo fundamental, aplicando una ventana Hann/raised-cosine suave en los bordes del ciclo (o crossfade overlap-add de dos ventanas desfasadas) para evitar discontinuidades de fase y clicks al truncar o envolver el grano.
   - **Motion e Index:** Un acumulador independiente de índice continuo $I \in [0, N-1]$ comienza en $I_0 = (\text{Index} / 127) \cdot (N - 1)$ en `Note On` (con modulación aditiva de `Mod A` / `Mod Wheel`), y avanza continuamente según la tasa `Motion` (mapeada exponencialmente alrededor de `0.5` = velocidad nominal de la tabla, con `0.0` = detenido) siguiendo el patrón de la tabla (`Forward`: módulo $N$, o `Forward-Backward`: ping-pong triangular). Para evitar saltos audibles al transicionar entre grains adyacentes, se realiza **interpolación cúbica/lineal continua entre el grain $\lfloor I \rfloor$ y $\lceil I \rceil$** según la parte fraccionaria de $I$.

2. **Topología de Filtros:**
   - **LP12 / BP12:** Topología State Variable Filter (SVF / TPT-SVF según Zavalishin) con 2 polos (12 dB/octava), estable bajo modulación rápida a tasa de audio y libre de explosiones numéricas con saturación suave en el bucle de resonancia.
   - **Comb + / Comb -:** Línea de retardo fraccionario (interpolación Lagrange/hermite o lineal + allpass) con longitud $D = f_s / f_{\text{comb}}$ y retroalimentación $g = \pm r$ (positiva para `Comb +`, negativa para `Comb -`, donde los picos se desplazan a múltiplos impares de $f_{\text{comb}}/2$ causando atenuación de graves). Limitación estricta de $|g| < 0.985$ y soft-clipping en el lazo de realimentación para evitar auto-oscilación descontrolada o NaN.
   - **AM:** Oscilador senoidal interno a frecuencia `Freq` (con soporte `Kbd` y `Env`) multiplicado con la señal entrante (`x * sin(phase)`), mezclado con la señal limpia mediante `Res` ($y = (1 - r) x + r (x \cdot \sin(\theta))$).

3. **Curvas del Waveshaper:**
   - Con oversampling 2x/4x en modos no lineales (`Sine`, `Saturate`, `Clip`) para controlar el aliasing armónico.
   - `Sine`: wavefolder sinusoidal suave $\sin(\text{drive} \cdot x)$ mezclado o interpolado con `Amt`.
   - `Saturate`: $\tanh(\text{drive} \cdot x) / \tanh(\text{drive})$.
   - `Clip`: hard clipping simétrico $\text{clamp}(\text{drive} \cdot x, -1, 1)$.
   - `Quant`: reducción de bits / niveles de cuantización según `Amt` (de 16 bits hasta ~2-4 bits).
   - `Noise`: modulación multiplicativa con ruido blanco suavizado/filtrado según `Amt`: $(1 - a)x + a(x \cdot n(t))$.

4. **Curvas y Escalas de Parámetros (Envolventes, LFOs, Sync):**
   - El manual menciona 16 divisiones rítmicas en `Sync` pero no enumera las 16 fracciones exactas en el texto del manual de Malström. Se adopta una tabla estándar musical de 16 divisiones sincronizadas al PPQ/BPM del host (desde `8/1` o `4/1` hasta `1/32` incluyendo tresillos y puntillos).
   - Curvas de envolvente ADSR con respuesta exponencial/logarítmica musical (ataque cuasi-lineal/suavizado, decay y release exponenciales) y tiempos entre ~1 ms y ~15 s.
   - Curvas de Moduladores (LFO): conjunto completo de formas cíclicas (Sine, Triangle, Saw Up, Saw Down, Square, Random S&H, Soft Random) y curvas One-Shot (Ramp Up, Ramp Down, Exp Decay, Bell/Pulse, Stepped).

---

## 3. Decisiones de Implementación

1. **Framework y Estándar:** C++20 + **JUCE 8.0.9** + **CMake 3.22+**. JUCE provee integración oficial con VST3 SDK (embebido), Audio Unit (macOS), Standalone, gestión de parámetros thread-safe (`AudioProcessorValueTreeState`) y tiempo real sin asignaciones en el hilo de audio.
2. **Motor Graintable Original (Sin Datos Propietarios):**
   - Diseño de un formato propio abierto y determinista en memoria (`GraintableAsset` / JSON o binario ligero + generador espectral/granular algorítmico en C++ para la biblioteca de fábrica inicial) con 8 categorías documentadas: `Analog`, `Digital`, `Metallic`, `Organic`, `Vocal-like`, `Noise`, `Textures`, `Experimental`.
   - Cada grain contiene 2048 muestras normalizadas y pre-alineadas en fase (zero-crossing / fase fundamental coherente) + tabla multi-banda (mipmaps FFT) para reproducción sin aliasing en notas agudas.
3. **Separación de Arquitectura Modular:**
   - Todo el DSP reside en clases C++ puras desacopladas de la UI (`Source/DSP/...`), lo que permite ejecutar pruebas unitarias e integración headless (verificación de frecuencia fundamental, contenido armónico al variar `Shift`, avance de índice con `Motion`, ausencia de NaN/Inf/clicks, multi-sample-rate) de forma independiente.
4. **Hilo de Audio 100% Real-Time Safe:**
   - Pre-asignación completa de voces (`16` voces), buffers de delay de filtros Comb, buffers de oversampling del Shaper y tablas en `prepareToPlay()`.
   - Cero `malloc`/`new`, cero E/S de disco y cero mutexes en `processBlock()`.
   - Suavizado (`juce::SmoothedValue`) en todos los parámetros continuos críticos para evitar *zipper noise* y clicks ante automatización de DAW.
5. **Routing Modular Explícito:**
   - Implementación mediante nodos funcionales por voz (y soporte de arquitectura modular verificable) que reflejan exactamente los botones de ruteo del panel frontal:
     - `oscA -> shaper/filterA` (`oscAToFilterA`)
     - `oscA -> filterB` (`oscAToFilterB`)
     - `oscB -> shaper/filterA` (`oscBToFilterA`)
     - `oscB -> filterB` (`oscBToFilterB`)
     - `filterB -> shaper/filterA` (`filterBToFilterA`, serie)
     - Salida estéreo con ley de paneo controlada por `Spread`.

---

## 4. Comportamientos que No Pueden Reproducirse Exactamente (Diferencias y Aproximaciones)

| Área | Limitación / Diferencia respecto a Reason Malström | Aproximación Técnica Adoptada |
| :--- | :--- | :--- |
| **Graintables de fábrica originales** | Los samples/graintables propietarios de Reason Studios (ej. *Bowed Glass*, *Robot Voice*, etc.) están protegidos por derechos de autor y no deben extraerse ni copiarse. | Se diseña una biblioteca 100% original de Graintables organizadas en las 8 categorías tímbricas (`Analog`, `Digital`, `Metallic`, `Organic`, `Vocal-like`, `Noise`, `Textures`, `Experimental`), sintetizadas mediante síntesis aditiva, FM, modelado de formantes, ruido filtrado y morphing espectral. |
| **Algoritmo propietario de Pitch/Formant Shifting** | El algoritmo exacto de resampling/windowing interno de Propellerhead/Reason en 2002 no es de código abierto. | Se implementa resampling fraccionario cúbico/Hermite dentro del ciclo fundamental con ventaneo overlap-crossfade sincronizado a fase, reproduciendo el efecto funcional documentado: variación continua de formantes y armónicos independiente del pitch fundamental. |
| **Rango y curvas exactas de ADSR / Rate / Filter Freq** | El manual no publica las tablas exactas en milisegundos o Hz de cada paso de potenciómetro (0–127). | Se calibran curvas logarítmicas/exponenciales musicales estándar (Filter Freq: 20 Hz – 20 kHz, LFO Rate: 0.05 Hz – 40 Hz, ADSR: 1 ms – 12 s) con 16 divisiones rítmicas musicales estándar en modo Sync. |
| **CV/Gate Rack Backpanel & Audio Inputs externos** | Reason Rack posee cables físicos virtuales de CV/Audio en el panel trasero entre dispositivos del Rack. En VST3/AU estándar esto no existe de forma nativa como jacks de Rack. | Se mapean los controles de interpretación MIDI estándar (Velocity, Pitch Bend, Mod Wheel, Aftertouch/CC) y automatización VST3/AU por parámetro. Un eventual soporte de sidechain externo para los filtros se documenta como extensión opcional en `KNOWN_LIMITATIONS.md`. |
| **Compilación y validación nativa en Windows/macOS desde VM Linux** | El entorno actual de desarrollo corre sobre Linux x86_64. Los binarios nativos `.vst3` Windows y `.vst3`/`.component` (AU) macOS requieren compilación en Windows (MSVC) y macOS (Xcode). | Se configura CMake multiplataforma completo + flujo de compilación CI (GitHub Actions) para Windows x64 y macOS Universal (`arm64` + `x86_64`), mientras que la compilación y las pruebas DSP/VST3 en Linux se verifican directamente en esta máquina. |
