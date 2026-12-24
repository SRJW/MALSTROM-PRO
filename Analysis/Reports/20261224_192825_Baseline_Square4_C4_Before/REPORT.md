# Reference Audio Laboratory — Comparison Report

- **Test Label:** Baseline_Square4_C4_Before
- **Timestamp (UTC/Local):** 2026-12-24T19:28:25.643Z
- **Parameters / Notes:** Isolated 3.25s C4 Square*4 note BEFORE DSP calibration

## 1. Imported WAV Files (Original Files Unmodified)

| Role | File | Sample Rate | Bit Depth | Channels | Duration | Peak (dBFS) | RMS (dBFS) | Crest Factor |
|---|---|---|---|---|---|---|---|---|
| Reference | `ref_note_c4.wav` | 48000 Hz | 24-bit PCM | 2 | 3.250 s | -3.28 | -15.36 | 12.08 dB |
| Recreation | `pro_note_c4_before.wav` | 48000 Hz | 24-bit PCM | 2 | 3.250 s | -4.53 | -16.45 | 11.92 dB |

## 2. Alignment & Gain Compensation

- **Reference Onset:** `662` samples (13.79 ms)
- **Recreation Onset:** `405` samples (8.44 ms)
- **Latency / Offset Compensation:** `-249` samples (-5.19 ms), onset cross-corr = `0.963`
- **Duration Difference:** `+0.000 s`
- **Perceptual Gain Match Applied to Copy:** `+1.09 dB` (linear `1.1338x`)

## 3. Spectral Analysis (FFT 8192-pt + STFT + Transients)

| Metric | Reference | Recreation | Delta |
|---|---|---|---|
| Fundamental `f0` | 261.66 Hz (C4) | 261.64 Hz (C4) | -0.1 cents |
| Spectral Centroid | 4468.3 Hz | 2886.9 Hz | -1581.3 Hz |
| Spectral Rolloff (85%) | 263.7 Hz | 263.7 Hz | +0.0 Hz |
| Spectral Flatness | 0.0000 | 0.0000 | -- |
| Transient Count / Flux Peak | 0 / 1.50 | 0 / 1.39 | -- |

### Harmonic Distribution (`H1..H8`, dBc relative to `H1`)

| Harmonic | Ref (Hz / dBc) | Rec (Hz / dBc) | Delta (dB) |
|---|---|---|---|
| H1 | 263.7 Hz / 0.00 dBc | 263.7 Hz / 0.00 dBc | +0.00 dB |
| H2 | 521.5 Hz / -36.06 dBc | 521.5 Hz / -36.17 dBc | -0.11 dB |
| H3 | 785.2 Hz / -19.57 dBc | 785.2 Hz / -16.87 dBc | +2.69 dB |
| H4 | 1048.8 Hz / -63.40 dBc | 1048.8 Hz / -63.21 dBc | +0.19 dB |
| H5 | 1306.6 Hz / -24.51 dBc | 1306.6 Hz / -17.36 dBc | +7.15 dB |
| H6 | 1576.2 Hz / -62.24 dBc | 1570.3 Hz / -80.35 dBc | -18.11 dB |
| H7 | 1828.1 Hz / -27.23 dBc | 1834.0 Hz / -19.63 dBc | +7.60 dB |
| H8 | 2103.5 Hz / -64.56 dBc | 2091.8 Hz / -92.62 dBc | -28.05 dB |

## 4. Temporal Analysis & Envelope (ADSR)

| Metric | Reference | Recreation | Delta |
|---|---|---|---|
| Attack (10%-90%) | 5.0 ms | 5.0 ms | +0.0 ms |
| Decay | 225.0 ms | 1290.0 ms | +1065.0 ms |
| Sustain Plateau | -20.11 dBFS | -18.97 dBFS | +1.14 dB |
| Release | 25.0 ms | 5.0 ms | -20.0 ms |

## 5. Multi-Metric Difference Summary (Volume vs Timbre)

- **Volume / Level Differences (Pre-Gain Match):**
  - Raw RMS Difference: `-1.09 dB`
  - Raw Peak Difference: `-1.25 dB`
  - Raw Waveform RMS Error: `0.19173`
- **Timbral / Spectral Differences (Post-Gain Match):**
  - Log-Spectral Distance (LSD / Spectral RMSE): `13.29 dB`
  - Harmonic Profile Cosine Similarity: `0.9885`
  - STFT Spectrogram Mean Delta: `8.91 dB`
- **Temporal, Phase & Cancellation:**
  - Envelope Correlation: `0.0975`
  - Aligned Waveform Correlation: `0.2950`
  - Mean Coherent Phase Difference: `0.9 deg`
  - Cancellation Residue (Gain-Matched): `-13.85 dBFS` (depth `-1.49 dB`, non-coherent/free-phase)

## 6. Observations & Recommended Fixes

### Observations
- Nominal RMS levels match closely (diff -1.09 dB).
- Timbral difference detected after loudness equalization: LSD = 13.29 dB, Centroid diff = -1581 Hz (Recreation is darker), Harmonic cosine similarity = 0.989.
- Envelope mismatch: dAttack=+0.0 ms, dDecay=+1065.0 ms, dSustain=+1.14 dB, dRelease=-20.0 ms (Envelope corr=0.097).
- Waveform cancellation is not diagnostic (r = 0.295, phase diff = 0.9 deg) Ã¢ÂÂ expected when oscillators start with independent/free-running phase or LFO motion; rely on FFT, Harmonic Profile, and Envelope metrics.

### Recommended Next Corrections
- Recreation lacks upper-frequency energy: raise Filter Cutoff / Filter Env Amount, increase Graintable Shift, or check anti-aliasing rolloff.
- Calibrate OSC A/B ADSR curves and Filter Env Attack/Decay times against the plotted envelope overlay.

## 7. Generated Charts

- ![01_waveform_overlay_residue.png](./01_waveform_overlay_residue.png)
- ![02_spectral_fft_overlay.png](./02_spectral_fft_overlay.png)
- ![03_spectrogram_comparison.png](./03_spectrogram_comparison.png)
- ![04_envelope_adsr_rms.png](./04_envelope_adsr_rms.png)
