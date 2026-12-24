# Reference Audio Laboratory — Comparison Report

- **Test Label:** Calibrated_Square4_C4_After
- **Timestamp (UTC/Local):** 2026-12-24T19:30:46.446Z
- **Parameters / Notes:** Isolated 3.25s Reason Square*4 vs calibrated GraintableSynthProcessor Square*4

## 1. Imported WAV Files (Original Files Unmodified)

| Role | File | Sample Rate | Bit Depth | Channels | Duration | Peak (dBFS) | RMS (dBFS) | Crest Factor |
|---|---|---|---|---|---|---|---|---|
| Reference | `ref_note_c4.wav` | 48000 Hz | 24-bit PCM | 2 | 3.250 s | -3.28 | -15.36 | 12.08 dB |
| Recreation | `pro_note_c4_after.wav` | 48000 Hz | 24-bit PCM | 2 | 3.250 s | -9.00 | -17.15 | 8.15 dB |

## 2. Alignment & Gain Compensation

- **Reference Onset:** `662` samples (13.79 ms)
- **Recreation Onset:** `2` samples (0.04 ms)
- **Latency / Offset Compensation:** `-615` samples (-12.81 ms), onset cross-corr = `0.964`
- **Duration Difference:** `+0.000 s`
- **Perceptual Gain Match Applied to Copy:** `+1.79 dB` (linear `1.2292x`)

## 3. Spectral Analysis (FFT 8192-pt + STFT + Transients)

| Metric | Reference | Recreation | Delta |
|---|---|---|---|
| Fundamental `f0` | 261.66 Hz (C4) | 261.63 Hz (C4) | -0.2 cents |
| Spectral Centroid | 4468.3 Hz | 3468.0 Hz | -1000.3 Hz |
| Spectral Rolloff (85%) | 263.7 Hz | 269.5 Hz | +5.9 Hz |
| Spectral Flatness | 0.0000 | 0.0000 | -- |
| Transient Count / Flux Peak | 0 / 1.50 | 5 / 1.06 | -- |

### Harmonic Distribution (`H1..H8`, dBc relative to `H1`)

| Harmonic | Ref (Hz / dBc) | Rec (Hz / dBc) | Delta (dB) |
|---|---|---|---|
| H1 | 263.7 Hz / 0.00 dBc | 263.7 Hz / 0.00 dBc | +0.00 dB |
| H2 | 521.5 Hz / -36.06 dBc | 503.9 Hz / -86.50 dBc | -50.44 dB |
| H3 | 785.2 Hz / -19.57 dBc | 785.2 Hz / -12.45 dBc | +7.12 dB |
| H4 | 1048.8 Hz / -63.40 dBc | 1031.2 Hz / -92.36 dBc | -28.96 dB |
| H5 | 1306.6 Hz / -24.51 dBc | 1306.6 Hz / -18.31 dBc | +6.20 dB |
| H6 | 1576.2 Hz / -62.24 dBc | 1552.7 Hz / -85.98 dBc | -23.75 dB |
| H7 | 1828.1 Hz / -27.23 dBc | 1834.0 Hz / -22.18 dBc | +5.06 dB |
| H8 | 2103.5 Hz / -64.56 dBc | 2074.2 Hz / -83.77 dBc | -19.20 dB |

## 4. Temporal Analysis & Envelope (ADSR)

| Metric | Reference | Recreation | Delta |
|---|---|---|---|
| Attack (10%-90%) | 5.0 ms | 0.0 ms | -5.0 ms |
| Decay | 225.0 ms | 145.0 ms | -80.0 ms |
| Sustain Plateau | -20.11 dBFS | -15.17 dBFS | +4.94 dB |
| Release | 25.0 ms | 105.0 ms | +80.0 ms |

## 5. Multi-Metric Difference Summary (Volume vs Timbre)

- **Volume / Level Differences (Pre-Gain Match):**
  - Raw RMS Difference: `-1.79 dB`
  - Raw Peak Difference: `-5.72 dB`
  - Raw Waveform RMS Error: `0.09739`
- **Timbral / Spectral Differences (Post-Gain Match):**
  - Log-Spectral Distance (LSD / Spectral RMSE): `9.92 dB`
  - Harmonic Profile Cosine Similarity: `0.9891`
  - STFT Spectrogram Mean Delta: `7.44 dB`
- **Temporal, Phase & Cancellation:**
  - Envelope Correlation: `0.7053`
  - Aligned Waveform Correlation: `0.8220`
  - Mean Coherent Phase Difference: `5.9 deg`
  - Cancellation Residue (Gain-Matched): `-19.83 dBFS` (depth `4.48 dB`, coherent)

## 6. Observations & Recommended Fixes

### Observations
- Level offset detected: Recreation RMS is -1.79 dB vs Reference (gain match applied: +1.79 dB before timbral analysis).
- Timbral difference detected after loudness equalization: LSD = 9.92 dB, Centroid diff = -1000 Hz (Recreation is darker), Harmonic cosine similarity = 0.989.
- Envelope mismatch: dAttack=-5.0 ms, dDecay=-80.0 ms, dSustain=+4.94 dB, dRelease=+80.0 ms (Envelope corr=0.705).
- Phase-coherent alignment achieved (r = 0.822, cancellation depth = 4.48 dB, residue = -19.83 dBFS).

### Recommended Next Corrections
- Adjust OSC Volume / Master Volume compensation to match reference RMS before A/B listening.
- Recreation lacks upper-frequency energy: raise Filter Cutoff / Filter Env Amount, increase Graintable Shift, or check anti-aliasing rolloff.
- Calibrate OSC A/B ADSR curves and Filter Env Attack/Decay times against the plotted envelope overlay.

## 7. Generated Charts

- ![01_waveform_overlay_residue.png](./01_waveform_overlay_residue.png)
- ![02_spectral_fft_overlay.png](./02_spectral_fft_overlay.png)
- ![03_spectrogram_comparison.png](./03_spectrogram_comparison.png)
- ![04_envelope_adsr_rms.png](./04_envelope_adsr_rms.png)
