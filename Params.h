#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>

namespace SM
{
constexpr int numFx = 8;
constexpr int numSteps = 16;

inline constexpr const char* fxNames[numFx] =
    { "LOOP", "STRETCH", "VARISPEED", "SPREAD", "BLUR", "DISTORT", "COLOR", "SPACE" };

inline constexpr const char* modeNames[numFx][3] = {
    { "GATE", "REVERSE", "PINGPONG" }, { "TAPE", "GRAIN", "FREEZE" },
    { "DOWN", "BRAKE", "WOBBLE" },     { "RANDOM", "WIDE", "CASCADE" },
    { "SMEAR", "WASH", "DENSE" },      { "FOLD", "CLIP", "CRUSH" },
    { "CHORUS", "FLANGE", "VIBRATO" }, { "DELAY", "PING", "VERB" } };

inline constexpr const char* paramNames[numFx][4] = {
    { "SIZE", "RETRIGGER", "DECAY", "SMOOTH" }, { "FACTOR", "GRAIN", "JITTER", "LO-FI" },
    { "SPEED", "TEMPO", "WOBBLE", "PITCH" },    { "BANDS", "TIME", "FEEDBK", "CHAOS" },
    { "AMOUNT", "SIZE", "TILT", "DECAY" },      { "DRIVE", "TONE", "BIAS", "BITS" },
    { "RATE", "DEPTH", "FEEDBK", "WIDTH" },     { "SIZE", "DECAY", "PRE", "DAMP" } };

inline constexpr float paramDefs[numFx][4] = {
    { 0.2f, 3.0f / 7.0f, 0.0f, 0.13f },
    { 1.0f / 3.0f, 1.0f / 3.0f, 0.25f, 0.4f },
    { 1.0f / 3.0f, 0.6f, 0.0f, 0.5f },
    { 0.4f, 0.2424f, 0.35f, 0.5f },
    { 0.6f, 0.388f, 0.5f, 0.2308f },
    { 0.4889f, 0.51f, 0.55f, 0.5833f },
    { 0.523f, 0.5f, 0.2f, 0.7f },
    { 0.6f, 0.12f, 0.065f, 0.58f } };

// 0 = continuo, altrimenti numero di scatti
inline constexpr int paramSteps[numFx][4] = {
    { 5, 7, 0, 0 }, { 0, 0, 0, 0 }, { 0, 5, 0, 0 }, { 10, 0, 0, 0 },
    { 0, 0, 0, 0 }, { 0, 0, 0, 12 }, { 0, 0, 0, 0 }, { 5, 0, 0, 0 } };

inline constexpr float mixDefs[numFx] = { 0.71f, 0.5f, 0.8f, 0.4f, 0.55f, 0.6f, 0.5f, 0.72f };

inline constexpr const char* syncNames[6] = { "1/32", "1/16", "1/8", "1/4", "1/2", "1/1" };
inline constexpr float syncQ[6] = { 0.125f, 0.25f, 0.5f, 1.0f, 2.0f, 4.0f };   // in quarti
inline int syncIdx (float p) { return juce::jlimit (0, 5, (int) std::lround (p * 5.0f)); }

inline juce::String pid (int fx, const juce::String& what)
{
    return "fx" + juce::String (fx) + "_" + what;
}

inline juce::String pct (float v) { return juce::String ((int) std::lround (v * 100.0f)) + "%"; }
inline juce::String signedInt (int v) { return (v > 0 ? "+" : "") + juce::String (v); }

inline juce::String paramText (int fx, int i, float v)
{
    using juce::String;
    switch (fx)
    {
        case 0: if (i == 0) return syncNames[syncIdx (v)];
                if (i == 1) return String (1 + (int) std::lround (v * 7.0f));
                return pct (v);
        case 1: if (i == 0) return String (1.0f + 3.0f * v, 1) + "x";
                if (i == 1) return String ((int) std::lround (20.0f + 180.0f * v)) + " ms";
                return pct (v);
        case 2: if (i == 0) return String (0.25f + 0.75f * v, 2) + "x";
                if (i == 1) return syncNames[syncIdx (v)];
                if (i == 2) return pct (v);
                return String ((int) std::lround ((v - 0.5f) * 2400.0f)) + " ct";
        case 3: if (i == 0) return String (2 + (int) std::lround (v * 10.0f));
                if (i == 1) return String ((int) std::lround (10.0f + 990.0f * v)) + " ms";
                return pct (v);
        case 4: if (i == 0) return pct (v);
                if (i == 1) return String ((int) std::lround (20.0f + 980.0f * v)) + " ms";
                if (i == 2) return signedInt ((int) std::lround ((v - 0.5f) * 200.0f));
                return String (0.2f + 7.8f * v, 1) + " s";
        case 5: if (i == 0) return String (36.0f * v, 1) + " dB";
                if (i == 1) return pct (v);
                if (i == 2) return signedInt ((int) std::lround ((v - 0.5f) * 200.0f));
                return String (4 + (int) std::lround (12.0f * v));
        case 6: if (i == 0) return String (0.05f * std::pow (200.0f, v), 2) + " Hz";
                return pct (v);
        case 7: if (i == 0) return syncNames[syncIdx (v)];
                if (i == 2) return String ((int) std::lround (200.0f * v)) + " ms";
                return pct (v);
        default: break;
    }
    return {};
}
} // namespace SM
