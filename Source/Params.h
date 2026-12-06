#pragma once

#include <utility>
#include <vector>

// Every knob in Mix King is described once here. The processor builds its
// parameters from this table and the editor builds its knobs + hover help from it.

namespace mk
{
struct ParamDef
{
    const char* id;
    const char* name;   // short label under the knob
    const char* group;  // panel it lives in
    float lo, hi, def, step, skew;
    const char* unit;   // appended to the value text (include leading space if wanted)
    int decimals;
    const char* help;   // shown in the hover overlay
};

inline const std::vector<ParamDef>& paramDefs()
{
    static const std::vector<ParamDef> defs = {
        // ------------------------------------------------------------ MASTER
        { "in_gain", "Input", "MASTER", -24.f, 24.f, 0.f, 0.1f, 1.f, " dB", 1,
          "Input trim. Sets how hard your vocal hits the whole chain (compressor, distortion, crusher). Aim for your loudest vocal peaks to arrive around -12 to -6 dB." },
        { "mix", "Dry/Wet", "MASTER", 0.f, 100.f, 100.f, 1.f, 1.f, "%", 0,
          "Blends your untouched original vocal (0%) with the fully processed vocal (100%). Pull it back for subtler, parallel-style processing." },
        { "width", "Width", "MASTER", 0.f, 200.f, 100.f, 1.f, 1.f, "%", 0,
          "Stereo width of the final sound. 100% = unchanged, 0% = mono, above 100% = wider. Keep lead vocals near 100% so they stay centered and punchy." },
        { "ceiling", "Ceiling", "MASTER", -12.f, 0.f, -1.f, 0.1f, 1.f, " dB", 1,
          "Safety limiter. Nothing gets louder than this level, so your vocal can never clip. -1 dB is a safe choice for streaming and exports." },
        { "out_gain", "Output", "MASTER", -24.f, 12.f, 0.f, 0.1f, 1.f, " dB", 1,
          "Final volume after all processing, going into the limiter. Use it to match loudness when comparing processed vs. original, or push it up for a louder, limited vocal." },

        // ---------------------------------------------------------- CLEAN-UP
        { "hpf", "Low Cut", "CLEAN-UP", 20.f, 400.f, 80.f, 1.f, 0.35f, " Hz", 0,
          "High-pass filter (24 dB/oct). Removes rumble, plosives and mic-stand thump below this frequency. 70 to 100 Hz suits most vocals; go higher for thin, lo-fi sounds. 20 Hz = off." },
        { "eq_mud", "Low-Mid", "CLEAN-UP", -12.f, 6.f, 0.f, 0.1f, 1.f, " dB", 1,
          "Cuts or boosts the 300 Hz 'boxy / muddy' zone. A few dB of cut (-2 to -4) clears room buildup and helps the vocal sit clean in a mix." },
        { "ds_freq", "De-Ess Hz", "CLEAN-UP", 4000.f, 10000.f, 6500.f, 10.f, 1.f, " Hz", 0,
          "Where the harsh 'S' and 'T' sounds live. Lower it for lispy or darker voices, raise it for brighter or airier voices." },
        { "ds_amt", "De-Ess", "CLEAN-UP", 0.f, 100.f, 30.f, 1.f, 1.f, "%", 0,
          "Automatically tames sharp 'S' and 'SH' sounds. 0% = off. Start around 30 to 50%. Too much makes the singer sound like they have a lisp." },

        // -------------------------------------------------------- COMPRESSOR
        { "comp_thr", "Threshold", "COMPRESSOR", -60.f, 0.f, -18.f, 0.1f, 1.f, " dB", 1,
          "Level where compression starts. Lower = more of the performance gets compressed. Aim for 3 to 6 dB of gain reduction on the loudest parts (watch the GR meter)." },
        { "comp_ratio", "Ratio", "COMPRESSOR", 1.f, 20.f, 3.5f, 0.1f, 0.5f, ":1", 1,
          "How hard signals over the threshold are squashed. 2:1 is gentle, 4:1 is typical vocal control, 8:1 and up is heavy, limiter-style squashing." },
        { "comp_att", "Attack", "COMPRESSOR", 0.1f, 100.f, 10.f, 0.1f, 0.4f, " ms", 1,
          "How fast compression kicks in. Slower (20 to 30 ms) lets the punch of each word through; faster (1 to 5 ms) clamps peaks and sounds more aggressive." },
        { "comp_rel", "Release", "COMPRESSOR", 10.f, 1000.f, 120.f, 1.f, 0.4f, " ms", 0,
          "How fast the compressor lets go. Short = lively and pumping, long = smooth and steady. 80 to 200 ms works for most vocals." },
        { "comp_makeup", "Makeup", "COMPRESSOR", 0.f, 24.f, 3.f, 0.1f, 1.f, " dB", 1,
          "Adds gain back after compression so the vocal isn't quieter. Raise it until the compressed vocal feels as loud as it did before." },
        { "comp_mix", "Comp Mix", "COMPRESSOR", 0.f, 100.f, 100.f, 1.f, 1.f, "%", 0,
          "Parallel (New York) compression. Blends the uncompressed and compressed signal. 40 to 70% with heavy settings keeps natural dynamics but adds density." },

        // ---------------------------------------------------------- TONE EQ
        { "eq_bass", "Bass", "TONE EQ", -12.f, 12.f, 0.f, 0.1f, 1.f, " dB", 1,
          "Low shelf at 120 Hz. Boost for warmth and body, cut to thin out a boomy vocal." },
        { "eq_pres", "Presence", "TONE EQ", -12.f, 12.f, 0.f, 0.1f, 1.f, " dB", 1,
          "Bell boost at 3.5 kHz, where vocals gain clarity and forwardness. +2 to +4 dB helps the vocal cut through a busy mix." },
        { "eq_treb", "Treble", "TONE EQ", -12.f, 12.f, 0.f, 0.1f, 1.f, " dB", 1,
          "High shelf at 8 kHz. Boost for brightness and crispness, cut to smooth out harshness." },
        { "eq_air", "Air", "TONE EQ", 0.f, 12.f, 0.f, 0.1f, 1.f, " dB", 1,
          "Very high shelf at 14 kHz that adds the open, breathy sheen heard on polished pop vocals. A little goes a long way." },

        // ----------------------------------------------------------- DISTORT
        { "dist_drive", "Drive", "DISTORT", 0.f, 100.f, 0.f, 1.f, 1.f, "%", 0,
          "Saturation / distortion amount. Low settings (5 to 15%) add warmth and harmonics so the vocal sounds fuller; high settings give gritty, aggressive tone. 0% = off." },
        { "dist_tone", "Tone", "DISTORT", 1000.f, 20000.f, 12000.f, 1.f, 0.3f, " Hz", 0,
          "Low-pass filter after the distortion. Lower it to tame fizzy, harsh distortion; raise it for a brighter bite." },
        { "dist_mix", "Dist Mix", "DISTORT", 0.f, 100.f, 100.f, 1.f, 1.f, "%", 0,
          "Blend of distorted and clean signal. Try 20 to 40% for parallel saturation that adds grit without losing clarity." },

        // ------------------------------------------------------------ CRUSH
        { "crush_bits", "Bit Depth", "CRUSH", 1.f, 24.f, 24.f, 1.f, 1.f, " bit", 0,
          "Bit crusher resolution. 24 = clean. Lower values add gritty digital grain: about 12 = vintage sampler, 8 = lo-fi, 4 = destroyed." },
        { "crush_rate", "Samp Rate", "CRUSH", 1000.f, 48000.f, 48000.f, 1.f, 0.4f, " Hz", 0,
          "Sample rate reducer. 48000 = off. Lower values add aliasing, crunch and metallic robotic tones, like old samplers and telephones." },
        { "crush_mix", "Crush Mix", "CRUSH", 0.f, 100.f, 100.f, 1.f, 1.f, "%", 0,
          "Blend of crushed and clean signal. Blend in 20 to 50% for texture without losing the clarity of the vocal." },

        // ------------------------------------------------------------ DELAY
        { "dly_time", "Time", "DELAY", 1.f, 1000.f, 280.f, 1.f, 0.5f, " ms", 0,
          "Echo time. Slapback is 60 to 120 ms, rhythmic echoes are 200 to 500 ms. To match your song tempo: 60000 divided by BPM = quarter-note length in ms." },
        { "dly_fb", "Feedback", "DELAY", 0.f, 92.f, 30.f, 1.f, 1.f, "%", 0,
          "How many repeats you hear. Low = one or two echoes, high = long trailing repeats. Above 80% the echoes build up and swell." },
        { "dly_tone", "Dly Tone", "DELAY", 500.f, 16000.f, 5000.f, 1.f, 0.3f, " Hz", 0,
          "Low-pass filter on the echoes. Darker echoes (2 to 4 kHz) sit behind the vocal instead of competing with it." },
        { "dly_spread", "Spread", "DELAY", 0.f, 100.f, 30.f, 1.f, 1.f, "%", 0,
          "Offsets the right echo time from the left to create a wide stereo echo. 0% = same time on both sides." },
        { "dly_mix", "Dly Mix", "DELAY", 0.f, 100.f, 0.f, 1.f, 1.f, "%", 0,
          "Echo level added on top of your vocal. 0% = off. 8 to 20% is typical for a supportive echo. The echoes also feed the reverb." },

        // ----------------------------------------------------------- REVERB
        { "rev_pre", "Pre-Delay", "REVERB", 0.f, 200.f, 20.f, 1.f, 1.f, " ms", 0,
          "Gap before the reverb starts. 20 to 60 ms keeps the vocal clear and upfront while the reverb blooms behind it." },
        { "rev_size", "Size", "REVERB", 0.f, 100.f, 40.f, 1.f, 1.f, "%", 0,
          "Room size and decay length. Small = tight room or plate, large = hall or cathedral wash." },
        { "rev_damp", "Damping", "REVERB", 0.f, 100.f, 50.f, 1.f, 1.f, "%", 0,
          "Darkens the reverb tail by absorbing highs, like soft furnishings. Higher = warmer and less hissy." },
        { "rev_width", "Rev Width", "REVERB", 0.f, 100.f, 100.f, 1.f, 1.f, "%", 0,
          "Stereo spread of the reverb. 100% = full and wide, 0% = mono reverb." },
        { "rev_mix", "Rev Mix", "REVERB", 0.f, 100.f, 0.f, 1.f, 1.f, "%", 0,
          "Reverb level added to your vocal. 0% = off. 10 to 25% gives a polished sense of space without washing out the vocal." },
    };
    return defs;
}

// ---------------------------------------------------------------- presets
struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values; // overrides on top of defaults
};

inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> list = {
        { "Init (Clean Start)", {} },

        { "Modern Pop Vocal",
          { { "hpf", 90.f }, { "eq_mud", -2.5f }, { "ds_amt", 50.f },
            { "comp_thr", -20.f }, { "comp_ratio", 4.f }, { "comp_att", 8.f }, { "comp_rel", 90.f }, { "comp_makeup", 4.f },
            { "eq_pres", 2.5f }, { "eq_treb", 1.5f }, { "eq_air", 3.f },
            { "dist_drive", 8.f }, { "dist_mix", 60.f },
            { "dly_time", 250.f }, { "dly_fb", 25.f }, { "dly_mix", 8.f },
            { "rev_pre", 30.f }, { "rev_size", 45.f }, { "rev_mix", 14.f } } },

        { "Rap Vocal (Upfront)",
          { { "hpf", 100.f }, { "eq_mud", -3.f }, { "ds_amt", 55.f },
            { "comp_thr", -22.f }, { "comp_ratio", 5.f }, { "comp_att", 4.f }, { "comp_rel", 70.f }, { "comp_makeup", 5.f },
            { "eq_bass", 1.5f }, { "eq_pres", 3.f }, { "eq_treb", 2.f }, { "eq_air", 2.f },
            { "dist_drive", 14.f }, { "dist_mix", 50.f },
            { "dly_time", 190.f }, { "dly_fb", 30.f }, { "dly_mix", 10.f },
            { "rev_pre", 15.f }, { "rev_size", 25.f }, { "rev_mix", 8.f } } },

        { "Rock / Gritty",
          { { "hpf", 110.f }, { "eq_mud", -2.f },
            { "comp_thr", -18.f }, { "comp_ratio", 6.f }, { "comp_att", 3.f }, { "comp_rel", 60.f }, { "comp_makeup", 5.f },
            { "eq_pres", 3.5f }, { "eq_treb", 1.f },
            { "dist_drive", 35.f }, { "dist_tone", 9000.f }, { "dist_mix", 45.f },
            { "rev_size", 35.f }, { "rev_mix", 10.f } } },

        { "Airy Ballad",
          { { "hpf", 70.f },
            { "comp_thr", -16.f }, { "comp_ratio", 2.5f }, { "comp_att", 18.f }, { "comp_rel", 160.f }, { "comp_makeup", 3.f },
            { "eq_bass", 1.f }, { "eq_treb", 2.f }, { "eq_air", 5.f }, { "ds_amt", 40.f },
            { "dly_time", 380.f }, { "dly_fb", 35.f }, { "dly_mix", 12.f },
            { "rev_pre", 40.f }, { "rev_size", 70.f }, { "rev_damp", 40.f }, { "rev_mix", 28.f } } },

        { "Lo-Fi Crush",
          { { "hpf", 150.f }, { "eq_treb", -3.f },
            { "comp_thr", -20.f }, { "comp_ratio", 4.f },
            { "crush_bits", 8.f }, { "crush_rate", 12000.f }, { "crush_mix", 70.f },
            { "dist_drive", 20.f }, { "dist_mix", 60.f },
            { "rev_size", 30.f }, { "rev_mix", 15.f } } },

        { "Telephone / Radio",
          { { "hpf", 380.f }, { "eq_bass", -12.f }, { "eq_treb", -6.f },
            { "comp_thr", -26.f }, { "comp_ratio", 8.f }, { "comp_makeup", 8.f },
            { "crush_bits", 12.f }, { "crush_rate", 8000.f },
            { "dist_drive", 30.f }, { "dist_tone", 4500.f }, { "dist_mix", 70.f } } },
    };
    return list;
}
} // namespace mk
