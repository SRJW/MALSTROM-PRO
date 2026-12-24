# Reference Audio Laboratory — Comparison Report

- **Test Label:** Calibrated_Square4_C4_Final
- **Timestamp (UTC/Local):** 2026-12-24T19:38:39.549Z
- **Parameters / Notes:** Final calibrated Square*4 (70.0 gr/s, +/-0.75 drift, 3.10x H1) vs Reason Square*4

## 1. Imported WAV Files (Original Files Unmodified)

| Role | File | Sample Rate | Bit Depth | Channels | Duration | Peak (dBFS) | RMS (dBFS) | Crest Factor |
|---|---|---|---|---|---|---|---|---|
| Reference | `ref_note_c4.wav` | 48000 Hz | 24-bit PCM | 2 | 3.250 s | -3.28 | -15.36 | 12.08 dB |
| Recreation | `pro_note_c4_final.wav` | 48000 Hz | 24-bit PCM | 2 | 3.250 s | -9.02 | -20.55 | 11.53 dB |

## 2. Alignment & Gain Compensation

- **Reference Onset:** `662` samples (13.79 ms)
- **Recreation Onset:** `1` samples (0.02 ms)
- **Latency / Offset Compensation:** `-615` samples (-12.81 ms), onset cross-corr = `0.978`
- **Duration Difference:** `+0.000 s`
- **Perceptual Gain Match Applied to Copy:** `+5.19 dB` (linear `1.8174x`)

## 3. Spectral Analysis (FFT 8192-pt + STFT + Transients)

| Metric | Reference | Recreation | Delta |
|---|---|---|---|
| Fundamental `f0` | 261.66 Hz (C4) | 261.64 Hz (C4) | -0.1 cents |
| Spectral Centroid | 4468.3 Hz | 2366.2 Hz | -2102.1 Hz |
| Spectral Rolloff (85%) | 263.7 Hz | 263.7 Hz | +0.0 Hz |
| Spectral Flatness | 0.0000 | 0.0000 | -- |
| Transient Count / Flux Peak | 0 / 1.50 | 0 / 1.63 | -- |

### Harmonic Distribution (`H1..H8`, dBc relative to `H1`)

| Harmonic | Ref (Hz / dBc) | Rec (Hz / dBc) | Delta (dB) |
|---|---|---|---|
| H1 | 263.7 Hz / 0.00 dBc | 263.7 Hz / 0.00 dBc | +0.00 dB |
| H2 | 521.5 Hz / -36.06 dBc | 503.9 Hz / -96.70 dBc | -60.64 dB |
| H3 | 785.2 Hz / -19.57 dBc | 785.2 Hz / -19.76 dBc | -0.20 dB |
| H4 | 1048.8 Hz / -63.40 dBc | 1031.2 Hz / -97.48 dBc | -34.08 dB |
| H5 | 1306.6 Hz / -24.51 dBc | 1306.6 Hz / -25.68 dBc | -1.17 dB |
| H6 | 1576.2 Hz / -62.24 dBc | 1558.6 Hz / -94.07 dBc | -31.84 dB |
| H7 | 1828.1 Hz / -27.23 dBc | 1834.0 Hz / -29.82 dBc | -2.59 dB |
| H8 | 2103.5 Hz / -64.56 dBc | 2085.9 Hz / -92.21 dBc | -27.65 dB |

## 4. Temporal Analysis & Envelope (ADSR)

| Metric | Reference | Recreation | Delta |
|---|---|---|---|
| Attack (10%-90%) | 5.0 ms | 0.0 ms | -5.0 ms |
| Decay | 225.0 ms | 235.0 ms | +10.0 ms |
| Sustain Plateau | -20.11 dBFS | -21.05 dBFS | -0.94 dB |
| Release | 25.0 ms | 5.0 ms | -20.0 ms |

## 5. Multi-Metric Difference Summary (Volume vs Timbre)

- **Volume / Level Differences (Pre-Gain Match):**
  - Raw RMS Difference: `-5.19 dB`
  - Raw Peak Difference: `-5.74 dB`
  - Raw Waveform RMS Error: `0.08741`
- **Timbral / Spectral Differences (Post-Gain Match):**
  - Log-Spectral Distance (LSD / Spectral RMSE): `10.50 dB`
  - Harmonic Profile Cosine Similarity: `0.9996`
  - STFT Spectrogram Mean Delta: `8.09 dB`
- **Temporal, Phase & Cancellation:**
  - Envelope Correlation: `0.9508`
  - Aligned Waveform Correlation: `0.9463`
  - Mean Coherent Phase Difference: `6.6 deg`
  - Cancellation Residue (Gain-Matched): `-25.03 dBFS` (depth `9.69 dB`, coherent)

## 6. Observations & Recommended Fixes

### Observations
- Level offset detected: Recreation RMS is -5.19 dB vs Reference (gain match applied: +5.19 dB before timbral analysis).
- Timbral difference detected after loudness equalization: LSD = 10.50 dB, Centroid diff = -2102 Hz (Recreation is darker), Harmonic cosine similarity = 1.000.
- Phase-coherent alignment achieved (r = 0.946, cancellation depth = 9.69 dB, residue = -25.03 dBFS).

### Recommended Next Corrections
- Adjust OSC Volume / Master Volume compensation to match reference RMS before A/B listening.
- Recreation lacks upper-frequency energy: raise Filter Cutoff / Filter Env Amount, increase Graintable Shift, or check anti-aliasing rolloff.

## 7. Generated Charts

- ![01_waveform_overlay_residue.png](./01_waveform_overlay_residue.png)
- ![02_spectral_fft_overlay.png](./02_spectral_fft_overlay.png)
- ![03_spectrogram_comparison.png](./03_spectrogram_comparison.png)
- ![04_envelope_adsr_rms.png](./04_envelope_adsr_rms.png)
