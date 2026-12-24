# Reference Audio Laboratory (`ReferenceAudioLab`)

Herramienta independiente de análisis y comparación sonora para verificar fidelidad entre grabaciones WAV de referencia (Reason Studios Malström) y grabaciones del sintetizador **Graintable Synthesizer**, sin añadir carga alguna al hilo de audio del plugin.

## Capacidades

1. **Importación sin modificar originales:** WAV mono/estéreo PCM 16-bit, PCM 24-bit y IEEE 32-bit float (`sampleRate`, `bitDepth`, canales, duración, Peak dBFS, RMS dBFS, Crest Factor, DC offset).
2. **Alineación:** Detección de inicio (onset), compensación de latencia mediante correlación cruzada normalizada, comparación de duración e igualación perceptual de RMS (sin alterar pitch ni espectro ni archivos originales).
3. **Análisis espectral:** FFT Hann de 8192 puntos, estimación de fundamental `f0` (YIN + nota y desviación en cents), distribución armónica `H1..H16`, centroide espectral, rolloff 85%, spectral flatness, espectrograma STFT y conteo de transitorios por flujo espectral.
4. **Análisis temporal:** Envolvente RMS (ventanas de 5 ms), estimación empírica de `Attack / Decay / Sustain / Release`, diferencia de fase coherente y correlación de Pearson.
5. **Análisis de diferencias:** Separa explícitamente diferencias de **volumen** (`Raw RMS Diff`, `Raw Peak Diff`) de diferencias **tímbricas** (`LSD`, `Spectral Centroid Diff`, `Harmonic Cosine Similarity`, `Spectrogram Delta`) y calcula el **residuo de cancelación** cuando existe coherencia de fase.
6. **Reportes e historial:** Genera en `Analysis/Reports/<timestamp>_<nombre>/`:
   - `REPORT.md`
   - `metrics.json`
   - `01_waveform_overlay_residue.png`
   - `02_spectral_fft_overlay.png`
   - `03_spectrogram_comparison.png`
   - `04_envelope_adsr_rms.png`
   - Registro acumulativo en `Analysis/Reports/history.jsonl`.

## Uso desde línea de comandos

```bash
./Builds/Linux/ReferenceAudioLab \
  --ref ruta/a/malstrom_original.wav \
  --rec ruta/a/graintable_recreation.wav \
  --name "Patch_Test_01" \
  --params "OscA Sweeper Index 0,LP12 800Hz"
```
