#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace matriarch {

enum class ParamKind : uint8_t {
  Cc14,       // 14-bit continuous CC (MSB 1..31, LSB = MSB + 32)
  CcSwitch,   // 7-bit switch (0..63 = Off, 64..127 = On)
  CcEnum3,    // 7-bit 3-way selector (0..42, 43..84, 85..127)
  CcEnum4,    // 7-bit 4-way selector (0..31, 32..63, 64..95, 96..127)
  SysExEnum,  // Global Setting SysEx integer/enum (0..maxVal)
  SysExRange, // Global Setting SysEx continuous integer (minVal..maxVal)
  UtilSetting,// Plugin-local setting (MIDI channel, 14-bit mode, etc.)
  UtilTrigger // Momentary action trigger (Sync All CCs, Sync Globals)
};

enum ParamId : uint32_t {
  // --- Page 1: Oscillators & Voices (MIDI CCs) ---
  P_PARAPHONY_MODE = 0,   // CC 94: 0=Mono(1V), 1=Duo(2V), 2=Quad(4V)
  P_OSC1_OCTAVE,          // CC 74: 0=16', 1=8', 2=4', 3=2'
  P_OSC2_OCTAVE,          // CC 75: 0=16', 1=8', 2=4', 3=2'
  P_OSC3_OCTAVE,          // CC 76: 0=16', 1=8', 2=4', 3=2'
  P_OSC4_OCTAVE,          // CC 77: 0=16', 1=8', 2=4', 3=2'
  P_OSC2_FREQ,            // CC 16 / LSB 48 (14-bit, center 8192 = 0 st)
  P_OSC3_FREQ,            // CC 17 / LSB 49 (14-bit, center 8192 = 0 st)
  P_OSC4_FREQ,            // CC 18 / LSB 50 (14-bit, center 8192 = 0 st)

  // --- Page 2: Osc Sync & Tuning (CCs + SysEx) ---
  P_HARD_SYNC_ENABLE,     // CC 80: Off/On
  P_OSC2_HARD_SYNC,       // CC 81: Off/On
  P_OSC3_HARD_SYNC,       // CC 82: Off/On
  P_OSC4_HARD_SYNC,       // CC 83: Off/On
  P_PARAPHONIC_UNISON,    // SysEx 56: Off/On
  P_PITCH_VARIANCE,       // SysEx 58: 0..400 (+/- 0.0..40.0 cents)
  P_KB_OCTAVE_TRANSPOSE,  // SysEx 38: 0..4 (-2..+2 oct)
  P_PITCH_BEND_RANGE,     // SysEx 37: 0..12 semitones

  // --- Page 3: Performance & Glide (MIDI CCs) ---
  P_MOD_WHEEL,            // CC 1 / LSB 33 (14-bit)
  P_MOD_RATE,             // CC 3 / LSB 35 (14-bit)
  P_GLIDE_ON,             // CC 65: Off/On
  P_GLIDE_TIME,           // CC 5 / LSB 37 (14-bit)
  P_GLIDE_TYPE,           // CC 85: 0=LCR, 1=LCT, 2=EXP
  P_GATED_GLIDE,          // CC 86: Off/On
  P_LEGATO_GLIDE,         // CC 87: Off/On
  P_MULTI_TRIG,           // CC 95: Off/On

  // --- Page 4: Stereo Analog Delay & Noise (CCs + SysEx) ---
  P_DELAY_TIME,           // CC 12 / LSB 44 (14-bit)
  P_DELAY_SPACING,        // CC 13 / LSB 45 (14-bit)
  P_DELAY_PING_PONG,      // CC 88: Off/On
  P_DELAY_SYNC,           // CC 89: Off/On
  P_DELAY_BRIGHTNESS,     // SysEx 52: 0=Dark, 1=Bright
  P_DELAY_CV_SYNC_BEND,   // SysEx 53: Off/On
  P_NOISE_FILTER_CUTOFF,  // CC 9 / LSB 41 (14-bit)
  P_MOD_SQUARE_POLARITY,  // CC 90: 0=Unipolar, 1=Bipolar

  // --- Page 5: Arp & Sequencer (MIDI CCs) ---
  P_ARP_PLAY,             // CC 73: Off/On
  P_ARP_HOLD,             // CC 69: Off/On
  P_ARP_MODE,             // CC 91: 0=Arp, 1=Seq, 2=Rec
  P_ARP_PATTERN,          // CC 92: 0=Order, 1=FW/BW, 2=Random
  P_ARP_RANGE,            // CC 93: 0=1 Oct, 1=2 Oct, 2=3 Oct
  P_ARP_RATE,             // CC 8 / LSB 40 (14-bit)
  P_ARP_SWING,            // CC 14 / LSB 46 (14-bit, center 8192 = 50%)
  P_ARP_GATE_LENGTH,      // CC 15 / LSB 47 (14-bit)

  // --- Page 6: Voice & Expression (SysEx + CC 64) ---
  P_NOTE_PRIORITY,        // SysEx 3: 0=Low, 1=High, 2=Last
  P_ROUND_ROBIN_MODE,     // SysEx 67: 0=Off, 1=First-Note Reset, 2=On
  P_RESTORE_STOLEN,       // SysEx 68: Off/On
  P_UPDATE_UNISON_OFF,    // SysEx 69: Off/On
  P_MIDI_VEL_CURVE,       // SysEx 75: 0=Base, 1=Linear, 2=Stretched, 3=Compressed
  P_SUSTAIN_PEDAL,        // CC 64: Off/On
  P_ARP_RANDOM_REPEATS,   // SysEx 72: 0=No Repeats, 1=Allow Repeats
  P_ARP_FWBW_REPEATS,     // SysEx 22: 0=No End Repeats, 1=Repeat End Notes

  // --- Page 7: Osc Ranges, Tuning & Clock (SysEx) ---
  P_OSC2_FREQ_RANGE,      // SysEx 43: 0..24 semitones (default 7)
  P_OSC3_FREQ_RANGE,      // SysEx 44: 0..24 semitones (default 7)
  P_OSC4_FREQ_RANGE,      // SysEx 45: 0..24 semitones (default 7)
  P_TUNING_SCALE,         // SysEx 1: 0..31 (0=12-TET)
  P_FOLLOW_MIDI_CLOCK,    // SysEx 32: Off/On
  P_FOLLOW_MIDI_START,    // SysEx 33: Off/On
  P_SEND_MIDI_CLOCK,      // SysEx 30: 0=Off, 1=When Playing
  P_CLOCK_IN_PPQN,        // SysEx 35: 0..13 (1..48 PPQN, default 3 = 4 PPQN)

  // --- Page 8: Utility & MIDI Setup ---
  P_MIDI_CHANNEL,         // Util: 1..16 (default 1)
  P_USE_14BIT_CC,         // Util: 0=7-bit, 1=14-bit (default 1)
  P_ENABLE_SYSEX,         // Util: 0=Off, 1=On (default 1)
  P_SYNC_ALL_CCS,         // Trigger: Send all 35 CCs now
  P_SYNC_ALL_SYSEX,       // Trigger: Send all Global SysEx settings now
  P_LOCAL_CTRL_KEYS,      // SysEx 16: Off/On (default 1)
  P_LOCAL_CTRL_PANEL,     // SysEx 18: Off/On (default 1)
  P_SYSEX_UNIT_ID,        // Util: 0..15 or 16=Broadcast(0x7F) (default 16)

  P_COUNT
};

struct ParamDesc {
  uint32_t id;
  const char *name;
  const char *module;
  ParamKind kind;
  uint8_t ccOrSysExId;
  double minVal;
  double maxVal;
  double defaultVal;
  bool stepped;
  bool modulatable;
};

static constexpr std::array<ParamDesc, P_COUNT> kParams = {{
  // Page 1: Oscillators & Voices
  {P_PARAPHONY_MODE,      "Paraphony Mode",        "1. Oscillators & Voices", ParamKind::CcEnum3,  94, 0.0, 2.0, 2.0, true,  false},
  {P_OSC1_OCTAVE,         "Osc 1 Octave",          "1. Oscillators & Voices", ParamKind::CcEnum4,  74, 0.0, 3.0, 1.0, true,  false},
  {P_OSC2_OCTAVE,         "Osc 2 Octave",          "1. Oscillators & Voices", ParamKind::CcEnum4,  75, 0.0, 3.0, 1.0, true,  false},
  {P_OSC3_OCTAVE,         "Osc 3 Octave",          "1. Oscillators & Voices", ParamKind::CcEnum4,  76, 0.0, 3.0, 1.0, true,  false},
  {P_OSC4_OCTAVE,         "Osc 4 Octave",          "1. Oscillators & Voices", ParamKind::CcEnum4,  77, 0.0, 3.0, 1.0, true,  false},
  {P_OSC2_FREQ,           "Osc 2 Frequency",       "1. Oscillators & Voices", ParamKind::Cc14,     16, 0.0, 1.0, 0.5, false, true},
  {P_OSC3_FREQ,           "Osc 3 Frequency",       "1. Oscillators & Voices", ParamKind::Cc14,     17, 0.0, 1.0, 0.5, false, true},
  {P_OSC4_FREQ,           "Osc 4 Frequency",       "1. Oscillators & Voices", ParamKind::Cc14,     18, 0.0, 1.0, 0.5, false, true},

  // Page 2: Osc Sync & Tuning
  {P_HARD_SYNC_ENABLE,    "Hard Sync Enable",      "2. Osc Sync & Tuning",    ParamKind::CcSwitch, 80, 0.0, 1.0, 0.0, true,  false},
  {P_OSC2_HARD_SYNC,      "Osc 2 Hard Sync",       "2. Osc Sync & Tuning",    ParamKind::CcSwitch, 81, 0.0, 1.0, 0.0, true,  false},
  {P_OSC3_HARD_SYNC,      "Osc 3 Hard Sync",       "2. Osc Sync & Tuning",    ParamKind::CcSwitch, 82, 0.0, 1.0, 0.0, true,  false},
  {P_OSC4_HARD_SYNC,      "Osc 4 Hard Sync",       "2. Osc Sync & Tuning",    ParamKind::CcSwitch, 83, 0.0, 1.0, 0.0, true,  false},
  {P_PARAPHONIC_UNISON,   "Paraphonic Unison",     "2. Osc Sync & Tuning",    ParamKind::SysExEnum,56, 0.0, 1.0, 0.0, true,  false},
  {P_PITCH_VARIANCE,      "Pitch Variance",        "2. Osc Sync & Tuning",    ParamKind::SysExRange,58,0.0, 400.0,0.0,true,  false},
  {P_KB_OCTAVE_TRANSPOSE, "KB Octave Transpose",   "2. Osc Sync & Tuning",    ParamKind::SysExEnum,38, 0.0, 4.0, 2.0, true,  false},
  {P_PITCH_BEND_RANGE,    "Pitch Bend Range",      "2. Osc Sync & Tuning",    ParamKind::SysExRange,37,0.0, 12.0,2.0, true,  false},

  // Page 3: Performance & Glide
  {P_MOD_WHEEL,           "Mod Wheel",             "3. Performance & Glide",  ParamKind::Cc14,      1, 0.0, 1.0, 0.0, false, true},
  {P_MOD_RATE,            "Modulation Rate",       "3. Performance & Glide",  ParamKind::Cc14,      3, 0.0, 1.0, 0.5, false, true},
  {P_GLIDE_ON,            "Glide On/Off",          "3. Performance & Glide",  ParamKind::CcSwitch, 65, 0.0, 1.0, 0.0, true,  false},
  {P_GLIDE_TIME,          "Glide Time",            "3. Performance & Glide",  ParamKind::Cc14,      5, 0.0, 1.0, 0.0, false, true},
  {P_GLIDE_TYPE,          "Glide Type",            "3. Performance & Glide",  ParamKind::CcEnum3,  85, 0.0, 2.0, 0.0, true,  false},
  {P_GATED_GLIDE,         "Gated Glide",           "3. Performance & Glide",  ParamKind::CcSwitch, 86, 0.0, 1.0, 1.0, true,  false},
  {P_LEGATO_GLIDE,        "Legato Glide",          "3. Performance & Glide",  ParamKind::CcSwitch, 87, 0.0, 1.0, 0.0, true,  false},
  {P_MULTI_TRIG,          "Multi Trig",            "3. Performance & Glide",  ParamKind::CcSwitch, 95, 0.0, 1.0, 0.0, true,  false},

  // Page 4: Stereo Analog Delay & Noise
  {P_DELAY_TIME,          "Delay Time",            "4. Stereo Analog Delay",  ParamKind::Cc14,     12, 0.0, 1.0, 0.5, false, true},
  {P_DELAY_SPACING,       "Delay Spacing",         "4. Stereo Analog Delay",  ParamKind::Cc14,     13, 0.0, 1.0, 0.5, false, true},
  {P_DELAY_PING_PONG,     "Delay Ping Pong",       "4. Stereo Analog Delay",  ParamKind::CcSwitch, 88, 0.0, 1.0, 0.0, true,  false},
  {P_DELAY_SYNC,          "Delay Sync",            "4. Stereo Analog Delay",  ParamKind::CcSwitch, 89, 0.0, 1.0, 0.0, true,  false},
  {P_DELAY_BRIGHTNESS,    "Delay Brightness",      "4. Stereo Analog Delay",  ParamKind::SysExEnum,52, 0.0, 1.0, 1.0, true,  false},
  {P_DELAY_CV_SYNC_BEND,  "Delay CV Sync-Bend",    "4. Stereo Analog Delay",  ParamKind::SysExEnum,53, 0.0, 1.0, 0.0, true,  false},
  {P_NOISE_FILTER_CUTOFF, "Noise Filter Cutoff",   "4. Stereo Analog Delay",  ParamKind::Cc14,      9, 0.0, 1.0, 1.0, false, true},
  {P_MOD_SQUARE_POLARITY, "Mod Square Polarity",   "4. Stereo Analog Delay",  ParamKind::CcSwitch, 90, 0.0, 1.0, 1.0, true,  false},

  // Page 5: Arp & Sequencer
  {P_ARP_PLAY,            "Arp/Seq Play",          "5. Arp & Sequencer",      ParamKind::CcSwitch, 73, 0.0, 1.0, 0.0, true,  false},
  {P_ARP_HOLD,            "Arp/Seq Hold (Latch)",  "5. Arp & Sequencer",      ParamKind::CcSwitch, 69, 0.0, 1.0, 0.0, true,  false},
  {P_ARP_MODE,            "Arp Mode",              "5. Arp & Sequencer",      ParamKind::CcEnum3,  91, 0.0, 2.0, 0.0, true,  false},
  {P_ARP_PATTERN,         "Arp Pattern",           "5. Arp & Sequencer",      ParamKind::CcEnum3,  92, 0.0, 2.0, 0.0, true,  false},
  {P_ARP_RANGE,           "Arp Range",             "5. Arp & Sequencer",      ParamKind::CcEnum3,  93, 0.0, 2.0, 0.0, true,  false},
  {P_ARP_RATE,            "Arp/Seq Rate",          "5. Arp & Sequencer",      ParamKind::Cc14,      8, 0.0, 1.0, 0.5, false, true},
  {P_ARP_SWING,           "Arp/Seq Swing",         "5. Arp & Sequencer",      ParamKind::Cc14,     14, 0.0, 1.0, 0.5, false, true},
  {P_ARP_GATE_LENGTH,     "Arp/Seq Gate Length",   "5. Arp & Sequencer",      ParamKind::Cc14,     15, 0.0, 1.0, 0.5, false, true},

  // Page 6: Voice & Expression (SysEx + Sustain)
  {P_NOTE_PRIORITY,       "Note Priority",         "6. Voice & Expression",   ParamKind::SysExEnum, 3, 0.0, 2.0, 2.0, true,  false},
  {P_ROUND_ROBIN_MODE,    "Round-Robin Mode",      "6. Voice & Expression",   ParamKind::SysExEnum,67, 0.0, 2.0, 1.0, true,  false},
  {P_RESTORE_STOLEN,      "Restore Stolen Voices", "6. Voice & Expression",   ParamKind::SysExEnum,68, 0.0, 1.0, 0.0, true,  false},
  {P_UPDATE_UNISON_OFF,   "Update Unison Note-Off","6. Voice & Expression",   ParamKind::SysExEnum,69, 0.0, 1.0, 0.0, true,  false},
  {P_MIDI_VEL_CURVE,      "MIDI Velocity Curve",   "6. Voice & Expression",   ParamKind::SysExEnum,75, 0.0, 3.0, 0.0, true,  false},
  {P_SUSTAIN_PEDAL,       "Sustain Pedal",         "6. Voice & Expression",   ParamKind::CcSwitch, 64, 0.0, 1.0, 0.0, true,  false},
  {P_ARP_RANDOM_REPEATS,  "Arp Random Repeats",    "6. Voice & Expression",   ParamKind::SysExEnum,72, 0.0, 1.0, 1.0, true,  false},
  {P_ARP_FWBW_REPEATS,    "Arp FW/BW End Repeats", "6. Voice & Expression",   ParamKind::SysExEnum,22, 0.0, 1.0, 1.0, true,  false},

  // Page 7: Osc Ranges, Tuning & Clock (SysEx)
  {P_OSC2_FREQ_RANGE,     "Osc 2 Freq Range",      "7. Osc Range & Clock",    ParamKind::SysExRange,43,0.0, 24.0,7.0, true,  false},
  {P_OSC3_FREQ_RANGE,     "Osc 3 Freq Range",      "7. Osc Range & Clock",    ParamKind::SysExRange,44,0.0, 24.0,7.0, true,  false},
  {P_OSC4_FREQ_RANGE,     "Osc 4 Freq Range",      "7. Osc Range & Clock",    ParamKind::SysExRange,45,0.0, 24.0,7.0, true,  false},
  {P_TUNING_SCALE,        "Tuning Scale",          "7. Osc Range & Clock",    ParamKind::SysExRange, 1,0.0, 31.0,0.0, true,  false},
  {P_FOLLOW_MIDI_CLOCK,   "Follow MIDI Clock",     "7. Osc Range & Clock",    ParamKind::SysExEnum,32, 0.0, 1.0, 1.0, true,  false},
  {P_FOLLOW_MIDI_START,   "Follow MIDI Start/Stop","7. Osc Range & Clock",    ParamKind::SysExEnum,33, 0.0, 1.0, 1.0, true,  false},
  {P_SEND_MIDI_CLOCK,     "Send MIDI Clock",       "7. Osc Range & Clock",    ParamKind::SysExEnum,30, 0.0, 1.0, 0.0, true,  false},
  {P_CLOCK_IN_PPQN,       "Clock In PPQN",         "7. Osc Range & Clock",    ParamKind::SysExEnum,35, 0.0, 13.0,3.0, true,  false},

  // Page 8: Utility & MIDI Setup
  {P_MIDI_CHANNEL,        "MIDI Channel",          "8. Utility & MIDI Setup", ParamKind::UtilSetting,0, 1.0, 16.0,1.0, true, false},
  {P_USE_14BIT_CC,        "14-bit CC Mode",        "8. Utility & MIDI Setup", ParamKind::UtilSetting,0, 0.0, 1.0, 1.0, true, false},
  {P_ENABLE_SYSEX,        "Send SysEx Globals",    "8. Utility & MIDI Setup", ParamKind::UtilSetting,0, 0.0, 1.0, 1.0, true, false},
  {P_SYNC_ALL_CCS,        "Sync All CCs Now",      "8. Utility & MIDI Setup", ParamKind::UtilTrigger,0, 0.0, 1.0, 0.0, true, false},
  {P_SYNC_ALL_SYSEX,      "Sync Globals (SysEx)",  "8. Utility & MIDI Setup", ParamKind::UtilTrigger,0, 0.0, 1.0, 0.0, true, false},
  {P_LOCAL_CTRL_KEYS,     "Local Control: Keys",   "8. Utility & MIDI Setup", ParamKind::SysExEnum,16, 0.0, 1.0, 1.0, true,  false},
  {P_LOCAL_CTRL_PANEL,    "Local Control: Panel",  "8. Utility & MIDI Setup", ParamKind::SysExEnum,18, 0.0, 1.0, 1.0, true,  false},
  {P_SYSEX_UNIT_ID,       "SysEx Unit ID",         "8. Utility & MIDI Setup", ParamKind::UtilSetting,0, 0.0, 16.0,16.0,true, false},
}};

struct RemotePageDesc {
  uint32_t pageId;
  const char *sectionName;
  const char *pageName;
  std::array<uint32_t, 8> paramIds;
};

static constexpr std::array<RemotePageDesc, 8> kRemotePages = {{
  {0, "Matriarch", "1. Osc & Voices",   {P_PARAPHONY_MODE, P_OSC1_OCTAVE, P_OSC2_OCTAVE, P_OSC3_OCTAVE, P_OSC4_OCTAVE, P_OSC2_FREQ, P_OSC3_FREQ, P_OSC4_FREQ}},
  {1, "Matriarch", "2. Sync & Tuning",  {P_HARD_SYNC_ENABLE, P_OSC2_HARD_SYNC, P_OSC3_HARD_SYNC, P_OSC4_HARD_SYNC, P_PARAPHONIC_UNISON, P_PITCH_VARIANCE, P_KB_OCTAVE_TRANSPOSE, P_PITCH_BEND_RANGE}},
  {2, "Matriarch", "3. Perf & Glide",   {P_MOD_WHEEL, P_MOD_RATE, P_GLIDE_ON, P_GLIDE_TIME, P_GLIDE_TYPE, P_GATED_GLIDE, P_LEGATO_GLIDE, P_MULTI_TRIG}},
  {3, "Matriarch", "4. Stereo Delay",   {P_DELAY_TIME, P_DELAY_SPACING, P_DELAY_PING_PONG, P_DELAY_SYNC, P_DELAY_BRIGHTNESS, P_DELAY_CV_SYNC_BEND, P_NOISE_FILTER_CUTOFF, P_MOD_SQUARE_POLARITY}},
  {4, "Matriarch", "5. Arp & Seq",      {P_ARP_PLAY, P_ARP_HOLD, P_ARP_MODE, P_ARP_PATTERN, P_ARP_RANGE, P_ARP_RATE, P_ARP_SWING, P_ARP_GATE_LENGTH}},
  {5, "Matriarch", "6. Voice & Expr",   {P_NOTE_PRIORITY, P_ROUND_ROBIN_MODE, P_RESTORE_STOLEN, P_UPDATE_UNISON_OFF, P_MIDI_VEL_CURVE, P_SUSTAIN_PEDAL, P_ARP_RANDOM_REPEATS, P_ARP_FWBW_REPEATS}},
  {6, "Matriarch", "7. Range & Clock",  {P_OSC2_FREQ_RANGE, P_OSC3_FREQ_RANGE, P_OSC4_FREQ_RANGE, P_TUNING_SCALE, P_FOLLOW_MIDI_CLOCK, P_FOLLOW_MIDI_START, P_SEND_MIDI_CLOCK, P_CLOCK_IN_PPQN}},
  {7, "Matriarch", "8. MIDI & Sync",    {P_MIDI_CHANNEL, P_USE_14BIT_CC, P_ENABLE_SYSEX, P_SYNC_ALL_CCS, P_SYNC_ALL_SYSEX, P_LOCAL_CTRL_KEYS, P_LOCAL_CTRL_PANEL, P_SYSEX_UNIT_ID}},
}};

inline double clampParam(const ParamDesc &d, double v) {
  if (v < d.minVal) v = d.minVal;
  if (v > d.maxVal) v = d.maxVal;
  if (d.stepped) v = std::round(v);
  return v;
}

inline uint16_t quantizePayload(const ParamDesc &d, double v, bool use14Bit) {
  v = clampParam(d, v);
  switch (d.kind) {
    case ParamKind::Cc14: {
      if (use14Bit) {
        long q = std::lround(v * 16383.0);
        if (q < 0) q = 0;
        if (q > 16383) q = 16383;
        return static_cast<uint16_t>(q);
      } else {
        long q = std::lround(v * 127.0);
        if (q < 0) q = 0;
        if (q > 127) q = 127;
        return static_cast<uint16_t>(q);
      }
    }
    case ParamKind::CcSwitch:
      return (v >= 0.5) ? 127 : 0;
    case ParamKind::CcEnum3: {
      int idx = static_cast<int>(std::lround(v));
      if (idx <= 0) return 0;
      if (idx == 1) return 64;
      return 127;
    }
    case ParamKind::CcEnum4: {
      int idx = static_cast<int>(std::lround(v));
      if (idx <= 0) return 16;
      if (idx == 1) return 48;
      if (idx == 2) return 80;
      return 112;
    }
    case ParamKind::SysExEnum:
    case ParamKind::SysExRange: {
      long q = std::lround(v);
      if (q < 0) q = 0;
      if (q > 16383) q = 16383;
      return static_cast<uint16_t>(q);
    }
    case ParamKind::UtilSetting:
    case ParamKind::UtilTrigger:
      return static_cast<uint16_t>(std::lround(v));
  }
  return 0;
}

inline std::array<uint8_t, 3> encodeCc7(uint8_t channel0, uint8_t cc, uint8_t val7) {
  return {
    static_cast<uint8_t>(0xB0u | (channel0 & 0x0Fu)),
    static_cast<uint8_t>(cc & 0x7Fu),
    static_cast<uint8_t>(val7 & 0x7Fu)
  };
}

inline std::pair<std::array<uint8_t, 3>, std::array<uint8_t, 3>>
encodeCc14(uint8_t channel0, uint8_t ccMsb, uint16_t val14) {
  uint8_t msb = static_cast<uint8_t>((val14 >> 7) & 0x7Fu);
  uint8_t lsb = static_cast<uint8_t>(val14 & 0x7Fu);
  return {
    encodeCc7(channel0, ccMsb, msb),
    encodeCc7(channel0, static_cast<uint8_t>(ccMsb + 32u), lsb)
  };
}

// Verified Moog Matriarch v1.2.3+ Global Settings SysEx write message (17 bytes):
// F0 04 17 23 <param_id> <msb> <lsb> 00 00 00 00 00 00 00 00 <unit_id> F7
inline std::array<uint8_t, 17> encodeGlobalSysEx(uint8_t paramId, uint16_t val14, uint8_t unitIdByte) {
  uint8_t msb = static_cast<uint8_t>((val14 >> 7) & 0x7Fu);
  uint8_t lsb = static_cast<uint8_t>(val14 & 0x7Fu);
  uint8_t uid = (unitIdByte <= 15u) ? unitIdByte : 0x7Fu;
  return {
    0xF0, 0x04, 0x17, 0x23,
    static_cast<uint8_t>(paramId & 0x7Fu),
    msb, lsb,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    uid,
    0xF7
  };
}

inline bool isCcParam(ParamKind k) {
  return k == ParamKind::Cc14 || k == ParamKind::CcSwitch ||
         k == ParamKind::CcEnum3 || k == ParamKind::CcEnum4;
}

inline bool isSysExParam(ParamKind k) {
  return k == ParamKind::SysExEnum || k == ParamKind::SysExRange;
}

inline bool formatParamValue(uint32_t id, double val, char *buf, uint32_t size) {
  if (id >= P_COUNT || !buf || size == 0) return false;
  const auto &d = kParams[id];
  val = clampParam(d, val);
  int iv = static_cast<int>(std::lround(val));

  static constexpr const char *kOctaves[] = {"16'", "8'", "4'", "2'"};
  static constexpr const char *kPpqn[] = {
    "1 PPQN", "2 PPQN", "3 PPQN", "4 PPQN", "5 PPQN", "6 PPQN", "7 PPQN",
    "8 PPQN", "9 PPQN", "10 PPQN", "11 PPQN", "12 PPQN", "24 PPQN", "48 PPQN"
  };

  switch (id) {
    case P_PARAPHONY_MODE: {
      static constexpr const char *kModes[] = {"1 Voice (Mono)", "2 Voices (Duo)", "4 Voices (Quad)"};
      std::snprintf(buf, size, "%s", kModes[iv < 0 ? 0 : (iv > 2 ? 2 : iv)]);
      return true;
    }
    case P_OSC1_OCTAVE:
    case P_OSC2_OCTAVE:
    case P_OSC3_OCTAVE:
    case P_OSC4_OCTAVE:
      std::snprintf(buf, size, "%s", kOctaves[iv < 0 ? 0 : (iv > 3 ? 3 : iv)]);
      return true;
    case P_OSC2_FREQ:
    case P_OSC3_FREQ:
    case P_OSC4_FREQ: {
      double st = (val - 0.5) * 14.0;
      std::snprintf(buf, size, "%+.2f st", st);
      return true;
    }
    case P_GLIDE_TYPE: {
      static constexpr const char *kGlide[] = {"LCR (Rate)", "LCT (Time)", "EXP"};
      std::snprintf(buf, size, "%s", kGlide[iv < 0 ? 0 : (iv > 2 ? 2 : iv)]);
      return true;
    }
    case P_DELAY_BRIGHTNESS:
      std::snprintf(buf, size, "%s", iv ? "Bright" : "Dark");
      return true;
    case P_MOD_SQUARE_POLARITY:
      std::snprintf(buf, size, "%s", iv ? "Bipolar" : "Unipolar");
      return true;
    case P_ARP_MODE: {
      static constexpr const char *kArp[] = {"Arp", "Seq", "Rec"};
      std::snprintf(buf, size, "%s", kArp[iv < 0 ? 0 : (iv > 2 ? 2 : iv)]);
      return true;
    }
    case P_ARP_PATTERN: {
      static constexpr const char *kPat[] = {"Order", "FW/BW", "Random"};
      std::snprintf(buf, size, "%s", kPat[iv < 0 ? 0 : (iv > 2 ? 2 : iv)]);
      return true;
    }
    case P_ARP_RANGE: {
      static constexpr const char *kRng[] = {"1 Oct / Bank 1", "2 Oct / Bank 2", "3 Oct / Bank 3"};
      std::snprintf(buf, size, "%s", kRng[iv < 0 ? 0 : (iv > 2 ? 2 : iv)]);
      return true;
    }
    case P_ARP_SWING: {
      double pct = 22.0 + val * (78.0 - 22.0);
      std::snprintf(buf, size, "%.1f%%", pct);
      return true;
    }
    case P_NOTE_PRIORITY: {
      static constexpr const char *kNp[] = {"Low Note", "High Note", "Last Note"};
      std::snprintf(buf, size, "%s", kNp[iv < 0 ? 0 : (iv > 2 ? 2 : iv)]);
      return true;
    }
    case P_ROUND_ROBIN_MODE: {
      static constexpr const char *kRr[] = {"Off", "First-Note Reset", "On"};
      std::snprintf(buf, size, "%s", kRr[iv < 0 ? 0 : (iv > 2 ? 2 : iv)]);
      return true;
    }
    case P_MIDI_VEL_CURVE: {
      static constexpr const char *kVc[] = {"Base", "Linear", "Stretched", "Compressed"};
      std::snprintf(buf, size, "%s", kVc[iv < 0 ? 0 : (iv > 3 ? 3 : iv)]);
      return true;
    }
    case P_KB_OCTAVE_TRANSPOSE:
      std::snprintf(buf, size, "%+d Oct", iv - 2);
      return true;
    case P_PITCH_BEND_RANGE:
    case P_OSC2_FREQ_RANGE:
    case P_OSC3_FREQ_RANGE:
    case P_OSC4_FREQ_RANGE:
      std::snprintf(buf, size, "%d st", iv);
      return true;
    case P_PITCH_VARIANCE:
      std::snprintf(buf, size, "+/- %.1f cents", iv * 0.1);
      return true;
    case P_TUNING_SCALE:
      if (iv == 0) std::snprintf(buf, size, "0 (12-TET)");
      else std::snprintf(buf, size, "Scale %d", iv);
      return true;
    case P_SEND_MIDI_CLOCK:
      std::snprintf(buf, size, "%s", iv ? "When Playing" : "Off");
      return true;
    case P_CLOCK_IN_PPQN:
      std::snprintf(buf, size, "%s", kPpqn[iv < 0 ? 0 : (iv > 13 ? 13 : iv)]);
      return true;
    case P_MIDI_CHANNEL:
      std::snprintf(buf, size, "Ch %d", iv);
      return true;
    case P_USE_14BIT_CC:
      std::snprintf(buf, size, "%s", iv ? "14-bit (Hi-Res)" : "7-bit");
      return true;
    case P_SYSEX_UNIT_ID:
      if (iv >= 16) std::snprintf(buf, size, "Broadcast (0x7F)");
      else std::snprintf(buf, size, "Unit %d", iv);
      return true;
    case P_SYNC_ALL_CCS:
    case P_SYNC_ALL_SYSEX:
      std::snprintf(buf, size, "%s", iv ? "Sending..." : "Idle (Click=Send)");
      return true;
    default:
      if (d.kind == ParamKind::Cc14) {
        std::snprintf(buf, size, "%.1f%%", val * 100.0);
      } else if (d.maxVal == 1.0 && d.stepped) {
        std::snprintf(buf, size, "%s", iv ? "On" : "Off");
      } else {
        std::snprintf(buf, size, "%d", iv);
      }
      return true;
  }
}

} // namespace matriarch
