# DSP_ARCHITECTURE.md
## Arquitectura Técnica DSP — Graintable Synthesizer

---

## 1. Diagrama de Flujo de Señal (Por Voz y Maestro)

```
MIDI Note On/Off, Velocity, PitchBend, ModWheel, Host Tempo/PPQ
                           │
                           ▼
                ┌─────────────────────┐
                │    VoiceManager     │ (16 voces máx., Legato/Poly, Portamento, Voice Stealing)
                └──────────┬──────────┘
                           │ por cada voz activa (hasta 16)
                           ▼
        ┌──────────────────┴──────────────────┐
        │                                     │
        ▼                                     ▼
┌───────────────┐                     ┌───────────────┐
│     Osc A     │◄─── Mod A/B (A)     │     Osc B     │◄─── Mod A/B (B)
│ (Graintable)  │                     │ (Graintable)  │
└───────┬───────┘                     └───────┬───────┘
        │                                     │
        ▼                                     ▼
┌───────────────┐                     ┌───────────────┐
│  Amp Env A    │ (Pre-Filtro!)       │  Amp Env B    │ (Pre-Filtro!)
│   * Vol A     │                     │   * Vol B     │
└───────┬───────┘                     └───────┬───────┘
        │                                     │
        ├─────────(oscAToFilterB)─────┐       │
        │                             ▼       ▼ (oscBToFilterB)
        │                          ┌──────────────┐
        │                          │   Filter B   │◄── Filter Env + Mod B (Filter)
        │                          │ (LP12/BP12/  │
        │                          │ Comb+/Comb-/ │
        │                          │     AM)      │
        │                          └──────┬───────┘
        │                                 │
        │ (oscAToFilterA)                 ├────(filterBToFilterA)────┐
        │                                 │                          │
        ▼                                 ▼ (si no va solo a Out B)  │
  ┌──────────────────────────────────────────────────────────────────┘
  │ (oscAToFilterA + oscBToFilterA + filterBToFilterA)
  ▼
┌───────────────┐
│    Shaper     │ (Si Shaper On; ubicado antes de Filter A)
│ Sine/Sat/Clip │
│  Quant/Noise  │
└───────┬───────┘
        │
        ▼
┌───────────────┐
│   Filter A    │◄── Filter Env + Mod B (Filter)
│ (LP12/BP12/   │
│ Comb+/Comb-/  │
│     AM)       │
└───────┬───────┘
        │                                 │
        ▼ (Canal A)                       ▼ (Canal B: salida directa de Filter B / Osc B)
  ┌───────────────────────────────────────────┐
  │        Stereo Spread & Master Bus         │
  │  panA = -spread, panB = +spread           │
  │  Master Volume + DC Blocker + Soft Guard  │
  └───────────────────────────────────────────┘
```

> **Nota crítica sobre el orden de la cadena:** Tal como documenta el instrumento de referencia, las envolventes de amplitud (`Amp Env A` y `Amp Env B`) operan **antes** de `Shaper`, `Filter A` y `Filter B`. Esto permite que las colas de resonancia de `Filter A/B` (especialmente en `Comb +` / `Comb -`) sigan resonando naturalmente cuando el oscilador entra en fase de decaimiento o silencio, y que el grado de distorsión del `Shaper` responda dinámicamente a la envolvente de amplitud.

---

## 2. Motor Graintable (`GraintableEngine`)

### 2.1 Estructura de Datos de una Graintable
Una `Graintable` consta de:
- `id` / `name` / `category` (`Analog`, `Digital`, `Metallic`, `Organic`, `Vocal-like`, `Noise`, `Textures`, `Experimental`).
- `motionPattern`: `Forward` o `ForwardBackward`.
- `defaultMotionRate`: velocidad nominal en grains/segundo cuando la perilla `Motion` está en el centro (`0.5`).
- `grains`: vector de $N$ grains ($N \in [4, 256+]$), donde cada grain tiene $L = 2048$ muestras en punto flotante (`float`), normalizadas a pico y alineadas en fase (zero-crossing inicial ascendente cuando es tonal).
- **Tablas band-limited (Mipmaps) por grain:** Para evitar aliasing en notas agudas y en valores positivos de `Shift`, cada grain precalcula en la inicialización (fuera del hilo de audio) niveles mipmap filtrados por FFT/band-limiting (octavas de armónicos máximos permitidos: 512, 256, 128, 64, 32, 16, 8, 4, 2 armónicos). En tiempo real, el nivel de mipmap se selecciona en función de la frecuencia efectiva de lectura del grain $f_{\text{eff}} = f_0 \cdot 2^{\text{shift\_octaves}}$.

### 2.2 Algoritmo de Lectura en Tiempo Real (`GraintableOscillator`)
En cada muestra del bloque de audio:
1. **Cálculo de frecuencia fundamental $f_0$:**
   - Base MIDI note + `Octave * 12` + `Semi` + `Cent * 0.01` + `PitchBend` + `ModA_Pitch` + `Portamento`.
   - $\Delta\phi_{\text{pitch}} = \frac{f_0}{f_s}$, $\phi_{\text{pitch}} = \text{wrap}_{[0,1)}(\phi_{\text{pitch}} + \Delta\phi_{\text{pitch}})$.
2. **Avance de posición en la tabla (`Index` + `Motion`):**
   - Al recibir `Note On`, la posición de lectura `tablePos` se inicializa en:
     $$I_0 = \text{clamp}\left(\frac{\text{Index} + \text{modIndex}}{127}, 0, 1\right) \cdot (N - 1)$$
   - Durante la reproducción, si `Motion > 0` (con modulación de `ModB_Motion`), `tablePhase` avanza a velocidad:
     $$v_{\text{motion}} = \text{defaultRate} \cdot \text{curve}(\text{Motion})$$
     donde $\text{curve}(0) = 0$ (congelado en el grain seleccionado por `Index + modIndex`) y $\text{curve}(0.5) = 1.0$.
   - Si el usuario mueve `Index` (o lo modula en tiempo real con `Mod A` o `Mod Wheel`), el desplazamiento $\Delta \text{Index}$ se suma como offset en tiempo real sobre la posición actual para permitir barridos suaves de tabla incluso con `Motion = 0`.
   - **Patrón de recorrido:**
     - `Forward`: $I = \text{fmod}(I_{\text{raw}}, N)$. En el salto de $N-1 \to 0$, si la tabla no es cíclica continua, se interpola circularmente entre el grain $N-1$ y el grain $0$.
     - `ForwardBackward`: onda triangular sobre $[0, N-1]$ de periodo $2(N-1)$, sin discontinuidades en los extremos.
3. **Resampling Formántico (`Shift`) sin alterar el pitch fundamental:**
   - `Shift` normalizado $\in [-1, +1]$ se mapea a $[-2.0, +2.0]$ octavas de desplazamiento formántico ($s = 2^{\text{shift\_octaves}} \in [0.25, 4.0]$).
   - Para eliminar clics cuando $s \neq 1$ (donde la fase interna del grain al final del ciclo fundamental $\psi = s \bmod 1$ no coincide con $0$), se emplea **crossfade cosenoidal sincronizado al ciclo fundamental** en la zona de transición $\phi_{\text{pitch}} \in [0, w_{\text{fade}}]$ (con $w_{\text{fade}} = 0.125$):
     - Rama principal: lee el grain en $\psi_A = (\phi_{\text{pitch}} \cdot s) \bmod 1$.
     - Rama de cola del ciclo anterior: continúa leyendo el grain desde la fase final del ciclo previo $\psi_{\text{prev}} = ((1 + \phi_{\text{pitch}}) \cdot s) \bmod 1$.
     - Mezcla suave: $y = \alpha(\phi_{\text{pitch}}) \cdot x(\psi_A) + (1 - \alpha(\phi_{\text{pitch}})) \cdot x(\psi_{\text{prev}})$, donde $\alpha(\phi) = \frac{1}{2}(1 - \cos(\pi \phi / w_{\text{fade}}))$ para $\phi < w_{\text{fade}}$ y $\alpha = 1$ para $\phi \ge w_{\text{fade}}$.
     - **Transparencia exacta en `Shift = 0` ($s = 1.0$):** $\psi_{\text{prev}} = (1 + \phi_{\text{pitch}}) \bmod 1 = \psi_A$, por lo que $x(\psi_{\text{prev}}) \equiv x(\psi_A)$ y la salida es idéntica bit a bit a la lectura pura del grain sin coloración ni filtrado peine.
   - Cada lectura de grain realiza **interpolación cúbica de Hermite** sobre los $L=2048$ samples del grain `floor(I)` y del grain `ceil(I)` (en el nivel mipmap adecuado a $f_0 \cdot \max(1.0, s)$), e interpola linealmente entre ambos grains según `frac(I)`.

---

## 3. Seguridad en Tiempo Real y Anti-Artefactos

- **Cero asignaciones en `processBlock()`:** Todos los vectores de grains, voces, buffers temporales y líneas de delay se asignan en construcción / `prepareToPlay()`.
- **Prevención de Denormals:** `juce::ScopedNoDenormals` al inicio de `processBlock()`.
- **Prevención de NaN / Inf:** Verificación de finitud (`std::isfinite`) y limitador de seguridad suave (`tanh` guard) a la salida master antes de escribir al buffer del host.
- **Suavizado de parámetros:** `juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>` o multiplicativo para frecuencias de filtro, ganancias, shift, index, spread y shaper amount (~5–20 ms), evitando *zipper noise* en automatización de Ableton Live y FL Studio.
- **Sample Rates soportados:** `44100`, `48000`, `88200`, `96000`, `192000` Hz, con cálculo dinámico de coeficientes en `prepareToPlay()`.
