# Reference Audio Laboratory — Comparison Report

- **Test Label:** Calibrated_Square4_C4_V2
- **Timestamp (UTC/Local):** 2026-12-24T19:33:49.580Z
- **Parameters / Notes:** Global-norm Square*4 (70.9 gr/s, +/-0.75 drift, 3.15x H1) vs Reason Square*4

## 1. Imported WAV Files (Original Files Unmodified)

| Role | File | Sample Rate | Bit Depth | Channels | Duration | Peak (dBFS) | RMS (dBFS) | Crest Factor |
|---|---|---|---|---|---|---|---|---|
| Reference | `ref_note_c4.wav` | 48000 Hz | 24-bit PCM | 2 | 3.250 s | -3.28 | -15.36 | 12.08 dB |
| Recreation | `pro_note_c4_v2.wav` | 48000 Hz | 24-bit PCM | 2 | 3.250 s | -9.03 | -21.05 | 12.02 dB |

## 2. Alignment & Gain Compensation

- **Reference Onset:** `662` samples (13.79 ms)
- **Recreation Onset:** `2` samples (0.04 ms)
- **Latency / Offset Compensation:** `-615` samples (-12.81 ms), onset cross-corr = `0.975`
- **Duration Difference:** `+0.000 s`
- **Perceptual Gain Match Applied to Copy:** `+5.69 dB` (linear `1.9246x`)

## 3. Spectral Analysis (FFT 8192-pt + STFT + Transients)

| Metric | Reference | Recreation | Delta |
|---|---|---|---|
| Fundamental `f0` | 261.66 Hz (C4) | 261.63 Hz (C4) | -0.2 cents |
| Spectral Centroid | 4468.3 Hz | 2399.0 Hz | -2069.3 Hz |
| Spectral Rolloff (85%) | 263.7 Hz | 263.7 Hz | +0.0 Hz |
| Spectral Flatness | 0.0000 | 0.0000 | -- |
| Transient Count / Flux Peak | 0 / 1.50 | 0 / 1.57 | -- |

### Harmonic Distribution (`H1..H8`, dBc relative to `H1`)

| Harmonic | Ref (Hz / dBc) | Rec (Hz / dBc) | Delta (dB) |
|---|---|---|---|
| H1 | 263.7 Hz / 0.00 dBc | 263.7 Hz / 0.00 dBc | +0.00 dB |
| H2 | 521.5 Hz / -36.06 dBc | 503.9 Hz / -96.69 dBc | -60.63 dB |
| H3 | 785.2 Hz / -19.57 dBc | 785.2 Hz / -19.69 dBc | -0.12 dB |
| H4 | 1048.8 Hz / -63.40 dBc | 1031.2 Hz / -95.66 dBc | -32.26 dB |
| H5 | 1306.6 Hz / -24.51 dBc | 1306.6 Hz / -25.86 dBc | -1.35 dB |
| H6 | 1576.2 Hz / -62.24 dBc | 1558.6 Hz / -93.51 dBc | -31.27 dB |
| H7 | 1828.1 Hz / -27.23 dBc | 1834.0 Hz / -30.00 dBc | -2.77 dB |
| H8 | 2103.5 Hz / -64.56 dBc | 2080.1 Hz / -91.01 dBc | -26.44 dB |

## 4. Temporal Analysis & Envelope (ADSR)

| Metric | Reference | Recreation | Delta |
|---|---|---|---|
| Attack (10%-90%) | 5.0 ms | 0.0 ms | -5.0 ms |
| Decay | 225.0 ms | 215.0 ms | -10.0 ms |
| Sustain Plateau | -20.11 dBFS | -20.95 dBFS | -0.84 dB |
| Release | 25.0 ms | 45.0 ms | +20.0 ms |

## 5. Multi-Metric Difference Summary (Volume vs Timbre)

- **Volume / Level Differences (Pre-Gain Match):**
  - Raw RMS Difference: `-5.69 dB`
  - Raw Peak Difference: `-5.75 dB`
  - Raw Waveform RMS Error: `0.08941`
- **Timbral / Spectral Differences (Post-Gain Match):**
  - Log-Spectral Distance (LSD / Spectral RMSE): `10.43 dB`
  - Harmonic Profile Cosine Similarity: `0.9996`
  - STFT Spectrogram Mean Delta: `7.80 dB`
- **Temporal, Phase & Cancellation:**
  - Envelope Correlation: `0.9833`
  - Aligned Waveform Correlation: `0.9589`
  - Mean Coherent Phase Difference: `6.3 deg`
  - Cancellation Residue (Gain-Matched): `-26.20 dBFS` (depth `10.86 dB`, coherent)

## 6. Observations & Recommended Fixes

### Observations
- Level offset detected: Recreation RMS is -5.69 dB vs Reference (gain match applied: +5.69 dB before timbral analysis).
- Timbral difference detected after loudness equalization: LSD = 10.43 dB, Centroid diff = -2069 Hz (Recreation is darker), Harmonic cosine similarity = 1.000.
- Phase-coherent alignment achieved (r = 0.959, cancellation depth = 10.86 dB, residue = -26.20 dBFS).

### Recommended Next Corrections
- Adjust OSC Volume / Master Volume compensation to match reference RMS before A/B listening.
- Recreation lacks upper-frequency energy: raise Filter Cutoff / Filter Env Amount, increase Graintable Shift, or check anti-aliasing rolloff.

## 7. Generated Charts

- ![01_waveform_overlay_residue.png](./01_waveform_overlay_residue.png)
- ![02_spectral_fft_overlay.png](./02_spectral_fft_overlay.png)
- ![03_spectrogram_comparison.png](./03_spectrogram_comparison.png)
- ![04_envelope_adsr_rms.png](./04_envelope_adsr_rms.png)
