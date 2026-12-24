# Reference Audio Laboratory — Comparison Report

- **Test Label:** ReasonMalstrom_vs_MalstromPro_Videos
- **Timestamp (UTC/Local):** 2026-12-24T19:23:43.987Z
- **Parameters / Notes:** Audio extracted PCM 24-bit 48kHz from REFERENCIA MALSTROM ORIGINAL.mp4 (9.65s) vs MALSTROM PRO .mp4 (7.03s)

## 1. Imported WAV Files (Original Files Unmodified)

| Role | File | Sample Rate | Bit Depth | Channels | Duration | Peak (dBFS) | RMS (dBFS) | Crest Factor |
|---|---|---|---|---|---|---|---|---|
| Reference | `referencia_malstrom_original.wav` | 48000 Hz | 24-bit PCM | 2 | 9.600 s | -3.28 | -20.06 | 16.79 dB |
| Recreation | `malstrom_pro.wav` | 48000 Hz | 24-bit PCM | 2 | 6.997 s | -4.53 | -19.48 | 14.95 dB |

## 2. Alignment & Gain Compensation

- **Reference Onset:** `260822` samples (5433.79 ms)
- **Recreation Onset:** `96405` samples (2008.44 ms)
- **Latency / Offset Compensation:** `-164409` samples (-3425.19 ms), onset cross-corr = `0.963`
- **Duration Difference:** `-2.603 s`
- **Perceptual Gain Match Applied to Copy:** `+0.79 dB` (linear `1.0952x`)

## 3. Spectral Analysis (FFT 8192-pt + STFT + Transients)

| Metric | Reference | Recreation | Delta |
|---|---|---|---|
| Fundamental `f0` | 261.60 Hz (C4) | 261.63 Hz (C4) | +0.1 cents |
| Spectral Centroid | 4453.2 Hz | 2893.9 Hz | -1559.3 Hz |
| Spectral Rolloff (85%) | 263.7 Hz | 269.5 Hz | +5.9 Hz |
| Spectral Flatness | 0.0000 | 0.0000 | -- |
| Transient Count / Flux Peak | 0 / 1.50 | 0 / 1.34 | -- |

### Harmonic Distribution (`H1..H8`, dBc relative to `H1`)

| Harmonic | Ref (Hz / dBc) | Rec (Hz / dBc) | Delta (dB) |
|---|---|---|---|
| H1 | 263.7 Hz / 0.00 dBc | 263.7 Hz / 0.00 dBc | +0.00 dB |
| H2 | 521.5 Hz / -36.06 dBc | 521.5 Hz / -36.23 dBc | -0.17 dB |
| H3 | 785.2 Hz / -19.56 dBc | 785.2 Hz / -13.77 dBc | +5.79 dB |
| H4 | 1048.8 Hz / -63.40 dBc | 1048.8 Hz / -63.50 dBc | -0.10 dB |
| H5 | 1306.6 Hz / -24.29 dBc | 1306.6 Hz / -17.33 dBc | +6.95 dB |
| H6 | 1576.2 Hz / -62.23 dBc | 1570.3 Hz / -80.46 dBc | -18.24 dB |
| H7 | 1828.1 Hz / -27.19 dBc | 1834.0 Hz / -19.66 dBc | +7.52 dB |
| H8 | 2103.5 Hz / -64.57 dBc | 2091.8 Hz / -92.87 dBc | -28.31 dB |

## 4. Temporal Analysis & Envelope (ADSR)

| Metric | Reference | Recreation | Delta |
|---|---|---|---|
| Attack (10%-90%) | 5.0 ms | 5.0 ms | +0.0 ms |
| Decay | 225.0 ms | 1495.0 ms | +1270.0 ms |
| Sustain Plateau | -20.11 dBFS | -23.40 dBFS | -3.29 dB |
| Release | 25.0 ms | 110.0 ms | +85.0 ms |

## 5. Multi-Metric Difference Summary (Volume vs Timbre)

- **Volume / Level Differences (Pre-Gain Match):**
  - Raw RMS Difference: `+0.58 dB`
  - Raw Peak Difference: `-1.25 dB`
  - Raw Waveform RMS Error: `0.17268`
- **Timbral / Spectral Differences (Post-Gain Match):**
  - Log-Spectral Distance (LSD / Spectral RMSE): `13.02 dB`
  - Harmonic Profile Cosine Similarity: `0.9837`
  - STFT Spectrogram Mean Delta: `8.66 dB`
- **Temporal, Phase & Cancellation:**
  - Envelope Correlation: `0.3205`
  - Aligned Waveform Correlation: `0.2850`
  - Mean Coherent Phase Difference: `0.9 deg`
  - Cancellation Residue (Gain-Matched): `-14.89 dBFS` (depth `-1.55 dB`, non-coherent/free-phase)

## 6. Observations & Recommended Fixes

### Observations
- Nominal RMS levels match closely (diff +0.58 dB).
- Timbral difference detected after loudness equalization: LSD = 13.02 dB, Centroid diff = -1559 Hz (Recreation is darker), Harmonic cosine similarity = 0.984.
- Envelope mismatch: dAttack=+0.0 ms, dDecay=+1270.0 ms, dSustain=-3.29 dB, dRelease=+85.0 ms (Envelope corr=0.320).
- Waveform cancellation is not diagnostic (r = 0.285, phase diff = 0.9 deg) Ã¢ÂÂ expected when oscillators start with independent/free-running phase or LFO motion; rely on FFT, Harmonic Profile, and Envelope metrics.

### Recommended Next Corrections
- Recreation lacks upper-frequency energy: raise Filter Cutoff / Filter Env Amount, increase Graintable Shift, or check anti-aliasing rolloff.
- Calibrate OSC A/B ADSR curves and Filter Env Attack/Decay times against the plotted envelope overlay.

## 7. Generated Charts

- ![01_waveform_overlay_residue.png](./01_waveform_overlay_residue.png)
- ![02_spectral_fft_overlay.png](./02_spectral_fft_overlay.png)
- ![03_spectrogram_comparison.png](./03_spectrogram_comparison.png)
- ![04_envelope_adsr_rms.png](./04_envelope_adsr_rms.png)
