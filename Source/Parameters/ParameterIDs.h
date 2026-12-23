#pragma once

namespace graintable::params
{

// Osc A
inline constexpr const char* oscAOn      = "oscA_on";
inline constexpr const char* oscATable   = "oscA_table";
inline constexpr const char* oscAIndex   = "oscA_index";
inline constexpr const char* oscAMotion  = "oscA_motion";
inline constexpr const char* oscAShift   = "oscA_shift";
inline constexpr const char* oscAOct     = "oscA_oct";
inline constexpr const char* oscASemi    = "oscA_semi";
inline constexpr const char* oscACent    = "oscA_cent";
inline constexpr const char* oscAVol     = "oscA_vol";
inline constexpr const char* oscAAttack  = "oscA_attack";
inline constexpr const char* oscADecay   = "oscA_decay";
inline constexpr const char* oscASustain = "oscA_sustain";
inline constexpr const char* oscARelease = "oscA_release";

// Osc B
inline constexpr const char* oscBOn      = "oscB_on";
inline constexpr const char* oscBTable   = "oscB_table";
inline constexpr const char* oscBIndex   = "oscB_index";
inline constexpr const char* oscBMotion  = "oscB_motion";
inline constexpr const char* oscBShift   = "oscB_shift";
inline constexpr const char* oscBOct     = "oscB_oct";
inline constexpr const char* oscBSemi    = "oscB_semi";
inline constexpr const char* oscBCent    = "oscB_cent";
inline constexpr const char* oscBVol     = "oscB_vol";
inline constexpr const char* oscBAttack  = "oscB_attack";
inline constexpr const char* oscBDecay   = "oscB_decay";
inline constexpr const char* oscBSustain = "oscB_sustain";
inline constexpr const char* oscBRelease = "oscB_release";

// Mod A
inline constexpr const char* modAOn      = "modA_on";
inline constexpr const char* modACurve   = "modA_curve";
inline constexpr const char* modARate    = "modA_rate";
inline constexpr const char* modASync    = "modA_sync";
inline constexpr const char* modAOneShot = "modA_oneShot";
inline constexpr const char* modATarget  = "modA_target";
inline constexpr const char* modAPitch   = "modA_pitch";
inline constexpr const char* modAIndex   = "modA_index";
inline constexpr const char* modAShift   = "modA_shift";

// Mod B
inline constexpr const char* modBOn      = "modB_on";
inline constexpr const char* modBCurve   = "modB_curve";
inline constexpr const char* modBRate    = "modB_rate";
inline constexpr const char* modBSync    = "modB_sync";
inline constexpr const char* modBOneShot = "modB_oneShot";
inline constexpr const char* modBTarget  = "modB_target";
inline constexpr const char* modBMotion  = "modB_motion";
inline constexpr const char* modBVol     = "modB_vol";
inline constexpr const char* modBFilter  = "modB_filter";
inline constexpr const char* modBModA    = "modB_modA";

// Filter A
inline constexpr const char* fltAOn      = "fltA_on";
inline constexpr const char* fltAMode    = "fltA_mode";
inline constexpr const char* fltAKbd     = "fltA_kbd";
inline constexpr const char* fltAEnv     = "fltA_env";
inline constexpr const char* fltAFreq    = "fltA_freq";
inline constexpr const char* fltARes     = "fltA_res";

// Filter B
inline constexpr const char* fltBOn      = "fltB_on";
inline constexpr const char* fltBMode    = "fltB_mode";
inline constexpr const char* fltBKbd     = "fltB_kbd";
inline constexpr const char* fltBEnv     = "fltB_env";
inline constexpr const char* fltBFreq    = "fltB_freq";
inline constexpr const char* fltBRes     = "fltB_res";

// Filter Envelope
inline constexpr const char* fenvAttack  = "fenv_attack";
inline constexpr const char* fenvDecay   = "fenv_decay";
inline constexpr const char* fenvSustain = "fenv_sustain";
inline constexpr const char* fenvRelease = "fenv_release";
inline constexpr const char* fenvInvert  = "fenv_inv";
inline constexpr const char* fenvAmount  = "fenv_amt";

// Shaper
inline constexpr const char* shaperOn    = "shaper_on";
inline constexpr const char* shaperMode  = "shaper_mode";
inline constexpr const char* shaperAmt   = "shaper_amt";

// Routing
inline constexpr const char* routeOscAToA    = "route_oscAToA";
inline constexpr const char* routeOscAToB    = "route_oscAToB";
inline constexpr const char* routeOscBToA    = "route_oscBToA";
inline constexpr const char* routeOscBToB    = "route_oscBToB";
inline constexpr const char* routeFilterBToA = "route_fltBToA";

// Velocity Matrix
inline constexpr const char* velLvlA     = "vel_lvlA";
inline constexpr const char* velLvlB     = "vel_lvlB";
inline constexpr const char* velFEnv     = "vel_fenv";
inline constexpr const char* velAtk      = "vel_atk";
inline constexpr const char* velShift    = "vel_shift";
inline constexpr const char* velMod      = "vel_mod";
inline constexpr const char* velTarget   = "vel_target";

// Mod Wheel Matrix
inline constexpr const char* mwIndex     = "mw_index";
inline constexpr const char* mwShift     = "mw_shift";
inline constexpr const char* mwFilter    = "mw_filter";
inline constexpr const char* mwMod       = "mw_mod";
inline constexpr const char* mwTarget    = "mw_target";

// Play & Master
inline constexpr const char* playPolyphony = "play_polyphony";
inline constexpr const char* playPorta     = "play_porta";
inline constexpr const char* playLegato    = "play_legato";
inline constexpr const char* playPBRange   = "play_pbRange";
inline constexpr const char* masterVol     = "master_vol";
inline constexpr const char* masterSpread  = "master_spread";

} // namespace graintable::params
