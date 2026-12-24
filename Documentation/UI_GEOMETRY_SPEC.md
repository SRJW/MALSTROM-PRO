# UI_GEOMETRY_SPEC — Pixel-Exact Geometric Specification (1400 × 520)

> **Master Visual Reference:** Original Reason Studios Malström front panel (`700 × 259 px`, aspect ratio `2.7027 : 1`), scaled cleanly `2×` to internal reference canvas **`1400 × 520 px`**.
> **Coordinate Rule:** Every panel, control, display, knob, slider, LED, button, and separator uses explicit normalized `[nx, ny, nw, nh]` coordinates (`nx = x / 1400.0`, `ny = y / 520.0`, `nw = w / 1400.0`, `nh = h / 520.0`) derived directly from pixel measurement of the reference image—zero automatic reflow layouts that shift hardware positions.

---

## 1. Canvas, Aspect Ratio & Architecture

| Property | Value |
|---|---|
| Reference Master Image | `700 × 259 px` (`2.7027 : 1`) |
| Internal Design Resolution | **`1400 × 520 px`** (`W = 1400`, `H = 520`, ratio `2.6923 : 1`) |
| Left Rack Ear + Tape | `x = 0..42` (`nw = 0.0300`), cream tape `MALSTROM 1` at `[0.0057, 0.2731, 0.0157, 0.4385]` |
| Right Rack Ear | `x = 1336..1400` (`[0.9543, 0.0000, 0.0457, 1.0000]`) |
| Top / Bottom Dark Bezel | Top `y = 0..6` (`nh = 0.0115`), Bottom `y = 502..520` (`nh = 0.0346`) |
| Active Inner Faceplate | `x = 42..1336`, `y = 6..502` (`1294 × 496 px`) |

---

## 2. Custom JUCE Component Architecture

Each visual primitive maps 1:1 to a dedicated custom JUCE class under `Source/UI/CustomComponents/`:

1. **`CustomPanel`**: Textured metallic plate / recessed forest-green well / diagonal figure-8 filter pod / slanted Shaper->FilterA funnel / vertical title strip (`18–20 px`) / forest-green separator ribs.
2. **`CustomKnob`**: Compact machined hardware rotary dial with pale radial arc, 11 crisp dots, drop shadow, metallic collar, colored cap (`Cream`, `Yellow`, `Teal`, `Dark`), and machined pointer; wired via `AudioProcessorValueTreeState::SliderAttachment` and placed by exact center `(cx, cy)` and diameter `d`.
3. **`CustomSlider`**: Vertical narrow faders (`ADSR`, `vol`, `Filter Env`), diagonally-hatched horizontal `index` trough, and 3D cylindrical knurled `PB`/`MOD` wheels.
4. **`CustomDisplay`**: Dark CRT scanlined LCDs (`Preset LCD`, `Polyphony`, `Range`, `Mod A/B CRT`, `Osc A/B Wave LCD`) with integrated stacked `▲/▼` or popup selector menu.
5. **`CustomButton`**: Recessed hardware pill/capsule buttons (`1-shot`, `sync`, `legato`, `env`, `kbd`, `inv`, `mode`, `Preset Prev/Next`, `Folder Load`, `Disk Save`, routing square switches, and module power LEDs).
6. **`CustomLED`**: Circular & vertical segmented LEDs (`note on`, Filter/Shaper mode indicators, 12-segment vertical stereo meter).
7. **`CustomEnvelope`**: Forest-green recessed 4-fader ADSR block (`OSC A ADSR`, `OSC B ADSR`, `FILTER ENV ADSR`) keeping fixed fader spacing and `A D S R` bottom silkscreen labels.
8. **`CustomSelector`**: Vertical 3-way `A - B` rocker switches (`Velocity`, `Mod Wheel`, `Mod A`, `Mod B`) and stacked `mode` LED option lists (`Shaper`, `Filter A`, `Filter B`).

---

## 3. Top-Level Regions (`1400 × 520` & Normalized `[nx, ny, nw, nh]`)

| Region ID | Pixel Bounds `(x, y, w, h)` | Normalized `[nx, ny, nw, nh]` | Notes |
|---|---|---|---|
| `panel_header` | `(54, 6, 358, 150)` | `[0.0386, 0.0115, 0.2557, 0.2885]` | Moss-green header plaque, Gothic `Malström` logo, preset bar (`y=6..156`) |
| `panel_play` | `(54, 156, 358, 346)` | `[0.0386, 0.3000, 0.2557, 0.6654]` | `polyphony`, `portamento`, `range`, `PB/MOD`, `legato`, `note on`, `VELOCITY`, `MOD WHEEL` |
| `panel_mod_a` | `(412, 6, 324, 146)` | `[0.2943, 0.0115, 0.2314, 0.2808]` | Bottom `y=152` |
| `panel_mod_b` | `(736, 6, 356, 146)` | `[0.5257, 0.0115, 0.2543, 0.2808]` | Bottom `y=152` |
| `panel_filter_env` | `(1092, 6, 244, 184)` | `[0.7800, 0.0115, 0.1743, 0.3538]` | Extends `38 px` lower than `MOD A/B` (`y=190`) |
| `panel_osc_a` | `(412, 152, 464, 174)` | `[0.2943, 0.2923, 0.3314, 0.3346]` | Wave LCD, Motion, Index, Shift/Oct/Semi/Cent, ADSR, Vol |
| `panel_osc_b` | `(412, 326, 464, 176)` | `[0.2943, 0.6269, 0.3314, 0.3385]` | Wave LCD, Motion, Index, Shift/Oct/Semi/Cent, ADSR, Vol |
| `panel_routing` | `(876, 152, 48, 350)` | `[0.6257, 0.2923, 0.0343, 0.6731]` | Olive routing column (`A->SHP`, `A->FB`, `B->FB`) |
| `panel_shaper` | `(924, 152, 150, 184)` | `[0.6600, 0.2923, 0.1071, 0.3538]` | `sine..noise`, `mode`, `amt`, slanted pipe into `FILTER A` |
| `panel_filter_a` | `(1092, 190, 244, 172)` | `[0.7800, 0.3654, 0.1743, 0.3308]` | Below `FILTER ENV`; bottom `y=362` |
| `panel_filter_b` | `(924, 336, 264, 166)` | `[0.6600, 0.6462, 0.1886, 0.3192]` | Below `SHAPER`; top-right chamfer `(1164,336)->(1188,362)`; upward arrow `FB->SHP` at `(1006, 324)` |
| `panel_output` | `(1188, 362, 148, 140)` | `[0.8486, 0.6962, 0.1057, 0.2692]` | Below `FILTER A`; darker slate-olive plate, stereo LED bar, `spread` (dark), `volume` (yellow) |

---

## 4. Detailed Component Coordinates (`1400 × 520` & Normalized `[nx, ny, nw, nh]`)

### 4.1 Header & Preset Section (`panel_header`)
| Component | Type | DSP Param | Pixels `(x, y, w, h)` | Normalized `[nx, ny, nw, nh]` |
|---|---|---|---|---|
| `logo_malstrom` | `CustomPanel` | — | `(96, 26, 304, 54)` | `[0.0686, 0.0500, 0.2171, 0.1038]` |
| `disp_preset` | `CustomDisplay` | Preset Menu | `(99, 110, 188, 26)` | `[0.0707, 0.2115, 0.1343, 0.0500]` |
| `btn_preset_step` | `CustomButton` | Prev / Next | `(291, 110, 24, 26)` | `[0.2079, 0.2115, 0.0171, 0.0500]` |
| `btn_preset_load` | `CustomButton` | Load `.gtpreset` | `(320, 110, 28, 26)` | `[0.2286, 0.2115, 0.0200, 0.0500]` |
| `btn_preset_save` | `CustomButton` | Save `.gtpreset` | `(354, 110, 28, 26)` | `[0.2529, 0.2115, 0.0200, 0.0500]` |

### 4.2 Left Play / Velocity / Mod Wheel (`panel_play`)
| Component | Type | DSP Param | Pixels `(x, y, w, h)` | Normalized `[nx, ny, nw, nh]` |
|---|---|---|---|---|
| `disp_polyphony` | `CustomDisplay` | `play_polyphony` | `(88, 170, 72, 36)` | `[0.0629, 0.3269, 0.0514, 0.0692]` |
| `knob_portamento` | `CustomKnob` | `play_porta` | `(98, 233, 50, 52)` | `[0.0700, 0.4481, 0.0357, 0.1000]` |
| `disp_pb_range` | `CustomDisplay` | `play_pbRange` | `(88, 306, 72, 36)` | `[0.0629, 0.5885, 0.0514, 0.0692]` |
| `wheel_pitch_bend` | `CustomSlider` | MIDI Pitch Bend | `(105, 368, 24, 122)` | `[0.0750, 0.7077, 0.0171, 0.2346]` |
| `wheel_mod` | `CustomSlider` | MIDI CC1 | `(152, 368, 24, 122)` | `[0.1086, 0.7077, 0.0171, 0.2346]` |
| `btn_legato` | `CustomButton` | `play_legato` | `(206, 162, 84, 24)` | `[0.1471, 0.3115, 0.0600, 0.0462]` |
| `led_note_on` | `CustomLED` | Telemetry NoteOn | `(302, 162, 80, 24)` | `[0.2157, 0.3115, 0.0571, 0.0462]` |
| `knob_vel_lvlA` | `CustomKnob` | `vel_lvlA` | `(215, 216, 44, 48)` | `[0.1536, 0.4154, 0.0314, 0.0923]` |
| `knob_vel_lvlB` | `CustomKnob` | `vel_lvlB` | `(263, 216, 44, 48)` | `[0.1879, 0.4154, 0.0314, 0.0923]` |
| `knob_vel_fenv` | `CustomKnob` | `vel_fenv` | `(311, 216, 44, 48)` | `[0.2221, 0.4154, 0.0314, 0.0923]` |
| `knob_vel_atk` | `CustomKnob` | `vel_atk` | `(215, 284, 44, 48)` | `[0.1536, 0.5462, 0.0314, 0.0923]` |
| `knob_vel_shift` | `CustomKnob` | `vel_shift` | `(263, 284, 44, 48)` | `[0.1879, 0.5462, 0.0314, 0.0923]` |
| `knob_vel_mod` | `CustomKnob` | `vel_mod` | `(311, 284, 44, 48)` | `[0.2221, 0.5462, 0.0314, 0.0923]` |
| `sel_vel_target` | `CustomSelector` | `vel_target` | `(368, 294, 34, 52)` | `[0.2629, 0.5654, 0.0243, 0.1000]` |
| `knob_mw_index` | `CustomKnob` | `mw_index` | `(215, 361, 44, 48)` | `[0.1536, 0.6942, 0.0314, 0.0923]` |
| `knob_mw_shift` | `CustomKnob` | `mw_shift` | `(215, 422, 44, 48)` | `[0.1536, 0.8115, 0.0314, 0.0923]` |
| `knob_mw_filter` | `CustomKnob` | `mw_filter` | `(263, 422, 44, 48)` | `[0.1879, 0.8115, 0.0314, 0.0923]` |
| `knob_mw_mod` | `CustomKnob` | `mw_mod` | `(311, 422, 44, 48)` | `[0.2221, 0.8115, 0.0314, 0.0923]` |
| `sel_mw_target` | `CustomSelector` | `mw_target` | `(368, 412, 34, 52)` | `[0.2629, 0.7923, 0.0243, 0.1000]` |

### 4.3 Top Modulators (`MOD A` & `MOD B`)
| Component | Type | DSP Param | Pixels `(x, y, w, h)` | Normalized `[nx, ny, nw, nh]` |
|---|---|---|---|---|
| `disp_modA_curve` | `CustomDisplay` | `modA_curve` | `(438, 18, 102, 58)` | `[0.3129, 0.0346, 0.0729, 0.1115]` |
| `btn_modA_1shot` | `CustomButton` | `modA_oneShot` | `(548, 40, 48, 36)` | `[0.3914, 0.0769, 0.0343, 0.0692]` |
| `btn_modA_sync` | `CustomButton` | `modA_sync` | `(604, 40, 46, 36)` | `[0.4314, 0.0769, 0.0329, 0.0692]` |
| `sel_modA_target` | `CustomSelector` | `modA_target` | `(692, 24, 34, 54)` | `[0.4943, 0.0462, 0.0243, 0.1038]` |
| `knob_modA_rate` | `CustomKnob` | `modA_rate` | `(452, 97, 50, 52)` | `[0.3229, 0.1865, 0.0357, 0.1000]` |
| `knob_modA_pitch` | `CustomKnob` | `modA_pitch` | `(512, 101, 44, 48)` | `[0.3657, 0.1942, 0.0314, 0.0923]` |
| `knob_modA_index` | `CustomKnob` | `modA_index` | `(562, 101, 44, 48)` | `[0.4014, 0.1942, 0.0314, 0.0923]` |
| `knob_modA_shift` | `CustomKnob` | `modA_shift` | `(612, 101, 44, 48)` | `[0.4371, 0.1942, 0.0314, 0.0923]` |
| `disp_modB_curve` | `CustomDisplay` | `modB_curve` | `(762, 18, 102, 58)` | `[0.5443, 0.0346, 0.0729, 0.1115]` |
| `btn_modB_1shot` | `CustomButton` | `modB_oneShot` | `(882, 40, 48, 36)` | `[0.6300, 0.0769, 0.0343, 0.0692]` |
| `btn_modB_sync` | `CustomButton` | `modB_sync` | `(944, 40, 46, 36)` | `[0.6743, 0.0769, 0.0329, 0.0692]` |
| `sel_modB_target` | `CustomSelector` | `modB_target` | `(1048, 24, 34, 54)` | `[0.7486, 0.0462, 0.0243, 0.1038]` |
| `knob_modB_rate` | `CustomKnob` | `modB_rate` | `(775, 97, 50, 52)` | `[0.5536, 0.1865, 0.0357, 0.1000]` |
| `knob_modB_motion` | `CustomKnob` | `modB_motion` | `(838, 101, 44, 48)` | `[0.5986, 0.1942, 0.0314, 0.0923]` |
| `knob_modB_vol` | `CustomKnob` | `modB_vol` | `(886, 101, 44, 48)` | `[0.6329, 0.1942, 0.0314, 0.0923]` |
| `knob_modB_filter` | `CustomKnob` | `modB_filter` | `(936, 101, 44, 48)` | `[0.6686, 0.1942, 0.0314, 0.0923]` |
| `knob_modB_modA` | `CustomKnob` | `modB_modA` | `(984, 101, 44, 48)` | `[0.7029, 0.1942, 0.0314, 0.0923]` |

### 4.4 Central Oscillators (`OSC A` & `OSC B`)
(`OSC B` uses exact `+174 px` Y offset = `+0.3346` normalized Y)

| Component | Type | DSP Param | `OSC A` Pixels `(x, y, w, h)` | Normalized `[nx, ny, nw, nh]` |
|---|---|---|---|---|
| `disp_oscA_table` | `CustomDisplay` | `oscA_table` | `(440, 162, 224, 32)` | `[0.3143, 0.3115, 0.1600, 0.0615]` |
| `knob_oscA_motion` | `CustomKnob` | `oscA_motion` | `(448, 200, 52, 54)` | `[0.3200, 0.3846, 0.0371, 0.1038]` |
| `slider_oscA_index` | `CustomSlider` | `oscA_index` | `(518, 212, 150, 38)` | `[0.3700, 0.4077, 0.1071, 0.0731]` |
| `knob_oscA_shift` | `CustomKnob` | `oscA_shift` | `(448, 266, 48, 54)` | `[0.3200, 0.5115, 0.0343, 0.1038]` |
| `knob_oscA_oct` | `CustomKnob` | `oscA_oct` | `(508, 266, 46, 54)` | `[0.3629, 0.5115, 0.0329, 0.1038]` |
| `knob_oscA_semi` | `CustomKnob` | `oscA_semi` | `(562, 266, 46, 54)` | `[0.4014, 0.5115, 0.0329, 0.1038]` |
| `knob_oscA_cent` | `CustomKnob` | `oscA_cent` | `(616, 266, 46, 54)` | `[0.4400, 0.5115, 0.0329, 0.1038]` |
| `env_oscA_adsr` | `CustomEnvelope` | `oscA_attack..release` | `(682, 158, 124, 160)` | `[0.4871, 0.3038, 0.0886, 0.3077]` |
| `slider_oscA_vol` | `CustomSlider` | `oscA_vol` | `(832, 172, 32, 140)` | `[0.5943, 0.3308, 0.0229, 0.2692]` |

### 4.5 `FILTER ENV`, `SHAPER`, `FILTER A`, `FILTER B`, `OUTPUT` & `ROUTING`
| Component | Type | DSP Param | Pixels `(x, y, w, h)` | Normalized `[nx, ny, nw, nh]` |
|---|---|---|---|---|
| `env_fenv_adsr` | `CustomEnvelope` | `fenv_attack..release` | `(1126, 12, 134, 170)` | `[0.8043, 0.0231, 0.0957, 0.3269]` |
| `btn_fenv_inv` | `CustomButton` | `fenv_inv` | `(1274, 62, 46, 36)` | `[0.9100, 0.1192, 0.0329, 0.0692]` |
| `knob_fenv_amt` | `CustomKnob` | `fenv_amt` | `(1274, 116, 48, 56)` | `[0.9100, 0.2231, 0.0343, 0.1077]` |
| `btn_route_AToA` | `CustomButton` | `route_oscAToA` | `(884, 232, 20, 20)` | `[0.6314, 0.4462, 0.0143, 0.0385]` |
| `btn_route_AToB` | `CustomButton` | `route_oscAToB` | `(884, 384, 20, 20)` | `[0.6314, 0.7385, 0.0143, 0.0385]` |
| `btn_route_BToB` | `CustomButton` | `route_oscBToB` | `(884, 424, 20, 20)` | `[0.6314, 0.8154, 0.0143, 0.0385]` |
| `btn_route_FBToA` | `CustomButton` | `route_fltBToA` | `(1006, 324, 20, 20)` | `[0.7186, 0.6231, 0.0143, 0.0385]` |
| `sel_shaper_mode` | `CustomSelector` | `shaper_mode` | `(952, 172, 62, 138)` | `[0.6800, 0.3308, 0.0443, 0.2654]` |
| `knob_shaper_amt` | `CustomKnob` | `shaper_amt` | `(1010, 254, 48, 56)` | `[0.7214, 0.4885, 0.0343, 0.1077]` |
| `sel_fltA_mode` | `CustomSelector` | `fltA_mode` | `(1118, 208, 60, 138)` | `[0.7986, 0.4000, 0.0429, 0.2654]` |
| `btn_fltA_env` | `CustomButton` | `fltA_env` | `(1204, 222, 44, 36)` | `[0.8600, 0.4269, 0.0314, 0.0692]` |
| `btn_fltA_kbd` | `CustomButton` | `fltA_kbd` | `(1254, 222, 44, 36)` | `[0.8957, 0.4269, 0.0314, 0.0692]` |
| `knob_fltA_res` | `CustomKnob` | `fltA_res` | `(1202, 294, 48, 54)` | `[0.8586, 0.5654, 0.0343, 0.1038]` |
| `knob_fltA_freq` | `CustomKnob` | `fltA_freq` | `(1252, 278, 66, 72)` | `[0.8943, 0.5346, 0.0471, 0.1385]` |
| `sel_fltB_mode` | `CustomSelector` | `fltB_mode` | `(950, 366, 60, 128)` | `[0.6786, 0.7038, 0.0429, 0.2462]` |
| `btn_fltB_env` | `CustomButton` | `fltB_env` | `(1034, 360, 44, 36)` | `[0.7386, 0.6923, 0.0314, 0.0692]` |
| `btn_fltB_kbd` | `CustomButton` | `fltB_kbd` | `(1086, 360, 44, 36)` | `[0.7757, 0.6923, 0.0314, 0.0692]` |
| `knob_fltB_res` | `CustomKnob` | `fltB_res` | `(1046, 432, 48, 54)` | `[0.7471, 0.8308, 0.0343, 0.1038]` |
| `knob_fltB_freq` | `CustomKnob` | `fltB_freq` | `(1096, 412, 68, 74)` | `[0.7829, 0.7923, 0.0486, 0.1423]` |
| `led_output_meter` | `CustomLED` | Peak L / R | `(1200, 428, 17, 57)` | `[0.8571, 0.8231, 0.0121, 0.1096]` |
| `knob_master_spread` | `CustomKnob` | `master_spread` | `(1240, 384, 50, 52)` | `[0.8857, 0.7385, 0.0357, 0.1000]` |
| `knob_master_vol` | `CustomKnob` | `master_vol` | `(1237, 436, 56, 60)` | `[0.8836, 0.8385, 0.0400, 0.1154]` |

---

## 5. Mandatory Visual Comparison Verification

Run `Scripts/compare_ui.py` after every UI build:
1. Captures headless `1400 × 520` render (`./Builds/Linux/GraintablePluginTests --render-ui <out.png>`).
2. Resizes reference master (`700 × 259`) to `1400 × 520` bicubic.
3. Outputs:
   - `overlay_50.png` (50% alpha blend)
   - `diff_map.png` (amplified pixel-wise difference heatmap)
   - Metrics: global Normalized Cross-Correlation (`NCC`), Mean Absolute Error (`MAE`), Edge/Structure Overlap, plus a `6 × 3` regional difference breakdown highlighting exact quadrants requiring adjustment.
