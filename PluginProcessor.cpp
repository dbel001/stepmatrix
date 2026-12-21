#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
constexpr float kTwoPi = 6.28318530718f;
const char* const E = "................";

struct Preset
{
    const char* name;
    const char* rows[8];   // LOOP, STRETCH, VARISPEED, SPREAD, BLUR, DISTORT, COLOR, SPACE
    std::vector<std::pair<juce::String, float>> params;
};

const std::vector<Preset>& presets()
{
    static const std::vector<Preset> list = {
        { "INIT", { E, E, E, E, E, E, E, E }, {} },

        { "STUTTER GATE",
          { "x..x..x.x..x..x.", E, E, E, E, "....x.......x...", E, E },
          { { "fx0_p1", 4.0f / 7.0f }, { "fx0_p2", 0.3f } } },

        { "TAPE DRAG",
          { E, "..xx......xx....", "x.......x.......", E, E, E, E, "........x......." },
          { { "fx2_mode", 0.5f }, { "fx2_p1", 0.6f }, { "fx1_p0", 0.5f } } },

        { "SMEAR ROOM",
          { E, E, E, "x.......x.......", "xxxx....xxxx....", E, E, "....xxxx....xxxx" },
          { { "fx4_p3", 0.5f }, { "fx7_mode", 1.0f }, { "fx7_p1", 0.5f } } },

        { "BROKEN FOLD",
          { "x.......x.......", E, E, E, E, "..xx..xx..xx..xx", "xxxxxxxx........", E },
          { { "fx5_p0", 0.7f }, { "fx5_p3", 0.4f } } },

        { "WIDE DREAM",
          { E, E, E, "xxxxxxxxxxxxxxxx", E, E, "x...x...x...x...", "....x.......x..." },
          { { "fx6_p1", 0.8f }, { "fx3_p1", 0.4f }, { "fx7_p1", 0.4f } } },

        { "CRUSH DELAY",
          { E, "x.x.x.x.x.x.x.x.", E, E, E, E, E, ".x..x..x.x..x..x" },
          { { "fx1_p3", 0.8f }, { "fx7_mode", 0.0f }, { "fx7_p0", 0.4f }, { "fx7_p1", 0.4f } } },

        { "FREEZE BLOOM",
          { E, "x...............", E, E, "xxxx............", E, E, "........xxxxxxxx" },
          { { "fx1_mode", 1.0f }, { "fx1_mix", 0.9f }, { "fx7_mode", 1.0f } } }
    };
    return list;
}
} // namespace

//==============================================================================
StepMatrixProcessor::StepMatrixProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    for (auto& c : grid) c.store (false);
    for (auto& w : waveHist) w.store (0.0f);

    for (int fx = 0; fx < numRows; ++fx)
    {
        pOn[fx]   = apvts.getRawParameterValue (SM::pid (fx, "on"));
        pMode[fx] = apvts.getRawParameterValue (SM::pid (fx, "mode"));
        pMix[fx]  = apvts.getRawParameterValue (SM::pid (fx, "mix"));
        for (int i = 0; i < 4; ++i)
            pP[fx][i] = apvts.getRawParameterValue (SM::pid (fx, "p" + juce::String (i)));
    }
    pIn    = apvts.getRawParameterValue ("in");
    pOut   = apvts.getRawParameterValue ("out");
    pLen   = apvts.getRawParameterValue ("length");
    pPower = apvts.getRawParameterValue ("power");
}

juce::AudioProcessorValueTreeState::ParameterLayout StepMatrixProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    for (int fx = 0; fx < SM::numFx; ++fx)
    {
        const String nm = SM::fxNames[fx];

        layout.add (std::make_unique<AudioParameterBool> (ParameterID { SM::pid (fx, "on"), 1 }, nm + " On", true));

        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { SM::pid (fx, "mode"), 1 }, nm + " Mode",
            StringArray { SM::modeNames[fx][0], SM::modeNames[fx][1], SM::modeNames[fx][2] }, 0));

        for (int i = 0; i < 4; ++i)
        {
            const float interval = SM::paramSteps[fx][i] > 0 ? 1.0f / (float) SM::paramSteps[fx][i] : 0.0f;
            layout.add (std::make_unique<AudioParameterFloat> (
                ParameterID { SM::pid (fx, "p" + String (i)), 1 },
                nm + " " + SM::paramNames[fx][i],
                NormalisableRange<float> (0.0f, 1.0f, interval),
                SM::paramDefs[fx][i],
                AudioParameterFloatAttributes().withStringFromValueFunction (
                    [fx, i] (float v, int) { return SM::paramText (fx, i, v); })));
        }

        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { SM::pid (fx, "mix"), 1 }, nm + " Mix",
            NormalisableRange<float> (0.0f, 1.0f, 0.0f), SM::mixDefs[fx],
            AudioParameterFloatAttributes().withStringFromValueFunction (
                [] (float v, int) { return SM::pct (v); })));
    }

    auto dbText = [] (float v, int) { return String (v, 1) + " dB"; };
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "in", 1 }, "Input",
        NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (dbText)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "out", 1 }, "Output",
        NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (dbText)));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "length", 1 }, "Pattern Length",
        StringArray { "1/2 BAR", "1 BAR", "2 BARS", "4 BARS" }, 1));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "power", 1 }, "Power", true));
    return layout;
}

bool StepMatrixProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

//==============================================================================
void StepMatrixProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    ring[0].init ((long long) (sr * 8.0));
    ring[1].init ((long long) (sr * 8.0));

    juce::dsp::ProcessSpec spec { sr, 512u, 1u };
    for (auto& b : bands)
    {
        b.filt.prepare (spec);
        b.filt.setType (juce::dsp::StateVariableTPTFilterType::bandpass);
        b.filt.setResonance (3.0f);
        b.filt.reset();
        b.dl.init ((int) (sr * 2.2));
        b.cur = 100.0f; b.tgt = 100.0f;
    }
    lastBands = 0;

    for (int c = 0; c < 2; ++c)
    {
        for (auto& a : blur[c].ap) a.init ((int) (sr * 0.6));
        blur[c].fbd.init ((int) (sr * 1.3));
        blur[c].lp = 0.0f;
        col[c].init ((int) (sr * 0.05));
        sp[c].pre.init ((int) (sr * 0.25));
        sp[c].dl.init ((int) (sr * 4.2));
        sp[c].lp = 0.0f;
        dcS[c] = 0.0f; dLp[c] = 0.0f; lfHold[c] = 0.0f; lfCount[c] = 0;
    }

    reverb.setSampleRate (sr);
    reverb.reset();
    for (auto& g : grains) g.on = false;
    for (int e = 0; e < numRows; ++e) actSm[e] = 0.0f;
    blurSizeS = 0.0f;
    lastStep = -1;
    sampleCounter = 0;
    srShown.store (sr);
}

//==============================================================================
void StepMatrixProcessor::captureLoop (const FxP& f)
{
    const long long maxL = ring[0].size / 2;
    const long long want = (long long) ((double) SM::syncQ[SM::syncIdx (f.p[0])] * spq);
    loopLen = (int) juce::jlimit<long long> (32, maxL, want);
    loopStart = curNow - loopLen + 1;
    loopCounter = 0;
    repGain = 1.0f;
}

void StepMatrixProcessor::effectStepStart (const FxP* fp)
{
    // loop
    captureLoop (fp[0]);
    const int n = 1 + (int) std::lround (fp[0].p[1] * 7.0f);
    retrigTimer = 0.0;
    retrigInterval = std::max (32.0, stepLen / (double) n);

    // stretch
    stretchOffset = 0.0;
    grainTimer = 0.0;
    for (auto& g : grains) g.on = false;
    const int gl = std::max (64, (int) ((20.0f + 180.0f * fp[1].p[1]) * 0.001f * (float) sr));
    freezeIdx = curNow - 2LL * gl;

    // varispeed
    varOffset = 0.0;
    varT = 0.0;

    // spread: nuovi valori casuali ad ogni step
    for (int b = 0; b < maxBands; ++b) { rnd1[b] = rng.nextFloat(); rnd2[b] = rng.nextFloat(); }
}

//------------------------------------------------------------------------------ LOOP
void StepMatrixProcessor::doLoop (const FxP& f, float act, float* s)
{
    retrigTimer += 1.0;
    if (retrigTimer >= retrigInterval) { retrigTimer -= retrigInterval; captureLoop (f); }
    if (act < 0.001f) return;

    const int k = loopCounter % loopLen;
    if (k == 0 && loopCounter > 0) repGain *= (1.0f - f.p[2] * 0.7f);

    int kk = k;
    if (f.mode == 1) kk = loopLen - 1 - k;
    else if (f.mode == 2)
    {
        const int ph = loopCounter % (2 * loopLen);
        kk = ph < loopLen ? ph : 2 * loopLen - 1 - ph;
    }

    float fade = 1.0f;
    if (f.mode != 2)
    {
        const float fn = std::max (2.0f, f.p[3] * (float) loopLen * 0.5f);
        fade = std::min (1.0f, std::min (((float) k + 1.0f) / fn, ((float) (loopLen - k)) / fn));
    }

    const float amt = f.mix * act;
    for (int c = 0; c < 2; ++c)
    {
        const float w = ring[c].at (loopStart + kk) * repGain * fade;
        s[c] += (w - s[c]) * amt;
    }
    ++loopCounter;
}

//------------------------------------------------------------------------------ STRETCH
void StepMatrixProcessor::doStretch (const FxP& f, float act, float* s)
{
    if (ctl) lfBits = 16.0f - 12.0f * f.p[3];

    if (act < 0.001f)
    {
        for (auto& g : grains) g.on = false;
        return;
    }

    const float factor = 1.0f + 3.0f * f.p[0];
    const int gl = std::max (64, (int) ((20.0f + 180.0f * f.p[1]) * 0.001f * (float) sr));
    const double maxOff = (double) ring[0].size - (double) gl * 4.0 - 16.0;
    float w[2] = { 0.0f, 0.0f };

    if (f.mode == 0)   // TAPE: rallenta e abbassa il pitch
    {
        stretchOffset = std::min (stretchOffset + (1.0 - 1.0 / (double) factor), maxOff);
        for (int c = 0; c < 2; ++c) w[c] = ring[c].atF ((double) curNow - stretchOffset);
    }
    else               // GRAIN / FREEZE: granulare, pitch invariato
    {
        if (f.mode == 1) stretchOffset = std::min (stretchOffset + (1.0 - 1.0 / (double) factor), maxOff);

        grainTimer -= 1.0;
        if (grainTimer <= 0.0)
        {
            grainTimer += (double) gl * 0.5;
            for (auto& g : grains)
                if (! g.on)
                {
                    g.on = true; g.age = 0; g.len = gl;
                    const double j = (double) rng.nextFloat() * (double) f.p[2] * (double) gl;
                    g.pos = (f.mode == 1) ? (double) curNow - stretchOffset - j
                                          : (double) freezeIdx + j;
                    break;
                }
        }

        for (auto& g : grains)
        {
            if (! g.on) continue;
            const float win = 0.5f - 0.5f * std::cos (kTwoPi * (float) g.age / (float) g.len);
            for (int c = 0; c < 2; ++c) w[c] += ring[c].atF (g.pos + (double) g.age) * win;
            if (++g.age >= g.len) g.on = false;
        }
    }

    const float amt = f.mix * act;
    for (int c = 0; c < 2; ++c)
    {
        float x = w[c];
        if (f.p[3] > 0.01f)   // LO-FI: riduce campioni e bit
        {
            const int hold = 1 + (int) (f.p[3] * 7.0f);
            if (++lfCount[c] >= hold) { lfCount[c] = 0; lfHold[c] = x; }
            x = lfHold[c];
            const float q = std::pow (2.0f, lfBits - 1.0f);
            x = std::round (x * q) / q;
        }
        s[c] += (x - s[c]) * amt;
    }
}

//------------------------------------------------------------------------------ VARISPEED
void StepMatrixProcessor::doVari (const FxP& f, float act, float* s)
{
    if (ctl) varPitch = std::pow (2.0f, (f.p[3] - 0.5f) * 2.0f);

    const float target = 0.25f + 0.75f * f.p[0];
    const double rampLen = std::max (1.0, (double) SM::syncQ[SM::syncIdx (f.p[1])] * spq);
    const float prog = (float) std::min (1.0, varT / rampLen);

    float r;
    if (f.mode == 0)      r = 1.0f + (target - 1.0f) * prog;   // DOWN: scende alla velocita' scelta
    else if (f.mode == 1) r = 1.0f - prog;                      // BRAKE: tape stop
    else                  r = target;                           // WOBBLE: velocita' fissa + oscillazione

    wobblePhase += 6.0 * (double) kTwoPi / sr;
    if (wobblePhase > (double) kTwoPi) wobblePhase -= (double) kTwoPi;
    r *= 1.0f + f.p[2] * 0.15f * (float) std::sin (wobblePhase);
    r *= varPitch;
    r = std::max (0.0f, r);

    varOffset = juce::jlimit (0.0, (double) ring[0].size - 16.0, varOffset + (1.0 - (double) r));
    varT += 1.0;

    if (act < 0.001f) return;
    const float amt = f.mix * act;
    for (int c = 0; c < 2; ++c)
    {
        const float w = ring[c].atF ((double) curNow - varOffset);
        s[c] += (w - s[c]) * amt;
    }
}

//------------------------------------------------------------------------------ SPREAD
void StepMatrixProcessor::updateSpread (const FxP& f)
{
    const int nb = 2 + (int) std::lround (f.p[0] * 10.0f);
    if (nb != lastBands)
    {
        for (int b = 0; b < nb; ++b)
        {
            const double fc = 120.0 * std::pow (8000.0 / 120.0, (double) b / (double) (nb - 1));
            bands[(size_t) b].filt.setCutoffFrequency ((float) fc);
        }
        lastBands = nb;
    }

    const float time = (10.0f + 990.0f * f.p[1]) * 0.001f * (float) sr;
    const float chaos = f.p[3];

    for (int b = 0; b < nb; ++b)
    {
        auto& B = bands[(size_t) b];
        float pan, d;
        if (f.mode == 0)        // RANDOM
        {
            d = time * (1.0f + chaos * (rnd1[b] * 2.0f - 1.0f) * 0.9f);
            pan = 0.5f + (rnd2[b] - 0.5f) * (0.5f + 0.5f * chaos);
        }
        else if (f.mode == 1)   // WIDE
        {
            d = time * ((b % 2) ? 1.0f : 0.5f) * (1.0f + chaos * (rnd1[b] - 0.5f));
            pan = (b % 2) ? 0.9f : 0.1f;
        }
        else                    // CASCADE
        {
            d = time * (float) (b + 1) / (float) nb * (1.0f + chaos * (rnd1[b] - 0.5f));
            pan = (float) b / (float) (nb - 1);
        }
        B.tgt = std::max (d, 8.0f);
        B.gl = std::cos (pan * 1.5707963f);
        B.gr = std::sin (pan * 1.5707963f);
    }
}

void StepMatrixProcessor::doSpread (const FxP& f, float act, float* s)
{
    if (ctl) updateSpread (f);
    const int nb = lastBands;
    if (nb <= 0) return;

    const float mono = 0.5f * (s[0] + s[1]) * act;
    const float fb = f.p[2] * 0.85f;
    float wl = 0.0f, wr = 0.0f;

    for (int b = 0; b < nb; ++b)
    {
        auto& B = bands[(size_t) b];
        B.cur += (B.tgt - B.cur) * 0.0008f;
        const float bp = B.filt.processSample (0, mono);
        const float d = B.dl.read (B.cur);
        B.dl.push (bp + d * fb);
        wl += d * B.gl;
        wr += d * B.gr;
    }

    const float sc = 1.6f / std::sqrt ((float) nb);
    s[0] = s[0] * (1.0f - f.mix * act) + wl * sc * f.mix;
    s[1] = s[1] * (1.0f - f.mix * act) + wr * sc * f.mix;
}

//------------------------------------------------------------------------------ BLUR
void StepMatrixProcessor::doBlur (const FxP& f, float act, float* s)
{
    if (ctl)
    {
        const float sizeMs = 20.0f + 980.0f * f.p[1];
        blurSizeT = sizeMs * 0.001f * (float) sr;
        const float tilt = (f.p[2] - 0.5f) * 2.0f;
        const float dec = 0.2f + 7.8f * f.p[3];
        blurFb = std::min (0.93f, std::pow (0.001f, sizeMs * 0.001f / dec));
        float g = 0.25f + 0.5f * f.p[0];
        if (f.mode == 1) g += 0.15f;
        if (f.mode == 2) g += 0.25f;
        blurG = std::min (g, 0.85f);
        blurK = juce::jlimit (0.03f, 0.99f, 0.4f + tilt * 0.37f);
    }
    blurSizeS += (blurSizeT - blurSizeS) * 0.0005f;

    static const float apM[4] = { 0.11f, 0.19f, 0.29f, 0.41f };
    for (int c = 0; c < 2; ++c)
    {
        auto& B = blur[c];
        float u = s[c] * act;
        for (int k = 0; k < 4; ++k)
        {
            const float len = std::max (1.0f, blurSizeS * apM[k] * (c ? 1.13f : 1.0f));
            const float d = B.ap[k].read (len);
            const float v = u + blurG * d;
            B.ap[k].push (v);
            u = d - blurG * v;
        }
        const float d = B.fbd.read (std::max (1.0f, blurSizeS * (c ? 1.07f : 1.0f)));
        B.lp += blurK * (d - B.lp);
        const float y = u + blurFb * B.lp;
        B.fbd.push (y);
        s[c] = s[c] * (1.0f - f.mix * act) + y * 0.8f * f.mix;
    }
}

//------------------------------------------------------------------------------ DISTORT
void StepMatrixProcessor::doDistort (const FxP& f, float act, float* s)
{
    if (ctl)
    {
        dGain = std::pow (10.0f, f.p[0] * 36.0f / 20.0f);
        dBias = (f.p[2] - 0.5f) * 0.8f;
        const float fc = 500.0f * std::pow (32.0f, f.p[1]);
        dK = 1.0f - std::exp (-kTwoPi * fc / (float) sr);
        dBits = 4 + (int) std::lround (12.0f * f.p[3]);
        dQ = std::pow (2.0f, (float) dBits - 1.0f);
    }
    if (act < 0.001f) return;

    const float amt = f.mix * act;
    for (int c = 0; c < 2; ++c)
    {
        float x = s[c] * dGain + dBias;
        if (f.mode == 0)      x = std::sin (x);
        else if (f.mode == 1) x = std::tanh (x);
        else                  x = juce::jlimit (-1.0f, 1.0f, x);

        dcS[c] += 0.002f * (x - dcS[c]);
        x -= dcS[c];
        if (dBits < 16) x = std::round (x * dQ) / dQ;
        dLp[c] += dK * (x - dLp[c]);
        x = dLp[c] * 0.7f;
        s[c] += (x - s[c]) * amt;
    }
}

//------------------------------------------------------------------------------ COLOR
void StepMatrixProcessor::doColor (const FxP& f, float act, float* s)
{
    if (ctl) colRate = 0.05f * std::pow (200.0f, f.p[0]);
    colPhase += (double) kTwoPi * (double) colRate / sr;
    if (colPhase > (double) kTwoPi) colPhase -= (double) kTwoPi;

    float base, range, fbk;
    if (f.mode == 0)      { base = 14.0f; range = 10.0f; fbk = f.p[2] * 0.5f; }   // CHORUS
    else if (f.mode == 1) { base = 3.5f;  range = 3.0f;  fbk = f.p[2] * 0.85f; }  // FLANGE
    else                  { base = 5.0f;  range = 4.0f;  fbk = 0.0f; }             // VIBRATO

    const float amt = f.mix * act;
    for (int c = 0; c < 2; ++c)
    {
        const float lfo = std::sin ((float) colPhase + (c ? f.p[3] * 3.14159f : 0.0f));
        const float dMs = base + f.p[1] * range * lfo;
        const float d = col[c].read (dMs * 0.001f * (float) sr);
        col[c].push (s[c] + d * fbk);
        if (act > 0.001f) s[c] += (d - s[c]) * amt;
    }
}

//------------------------------------------------------------------------------ SPACE
void StepMatrixProcessor::doSpace (const FxP& f, float act, float* s)
{
    if (ctl)
    {
        spPre = std::max (1.0f, f.p[2] * 0.2f * (float) sr);
        spTime = std::min ((float) SM::syncQ[SM::syncIdx (f.p[0])] * (float) spq, (float) (sr * 4.0));
        spFb = f.p[1] * 0.92f;
        spDk = 1.0f - f.p[3] * 0.9f;
        if (f.mode == 2)
        {
            juce::Reverb::Parameters rp;
            rp.roomSize = 0.5f + 0.48f * f.p[1];
            rp.damping = f.p[3];
            rp.wetLevel = 0.4f;
            rp.dryLevel = 0.0f;
            rp.width = 1.0f;
            reverb.setParameters (rp);
        }
    }

    float in[2], w[2];
    for (int c = 0; c < 2; ++c)
    {
        sp[c].pre.push (s[c] * act);
        in[c] = sp[c].pre.read (spPre);
    }

    if (f.mode == 2)   // VERB
    {
        float rl = in[0], rr = in[1];
        reverb.processStereo (&rl, &rr, 1);
        w[0] = rl; w[1] = rr;
    }
    else if (f.mode == 0)   // DELAY stereo
    {
        for (int c = 0; c < 2; ++c)
        {
            const float d = sp[c].dl.read (spTime);
            sp[c].lp += spDk * (d - sp[c].lp);
            sp[c].dl.push (in[c] + spFb * sp[c].lp);
            w[c] = d;
        }
    }
    else   // PING-PONG
    {
        const float dL = sp[0].dl.read (spTime);
        const float dR = sp[1].dl.read (spTime);
        sp[0].lp += spDk * (dL - sp[0].lp);
        sp[1].lp += spDk * (dR - sp[1].lp);
        sp[0].dl.push (0.5f * (in[0] + in[1]) + spFb * sp[1].lp);
        sp[1].dl.push (spFb * sp[0].lp);
        w[0] = dL; w[1] = dR;
    }

    for (int c = 0; c < 2; ++c)
        s[c] = s[c] * (1.0f - f.mix * act) + w[c] * f.mix;
}

//==============================================================================
void StepMatrixProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || ring[0].b.empty()) return;
    if (pPower->load() < 0.5f) return;

    double bpm = 120.0, ppq = 0.0;
    bool playing = false;
    int num = 4, den = 4;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto p = pos->getPpqPosition()) ppq = *p;
            playing = pos->getIsPlaying();
            if (auto ts = pos->getTimeSignature()) { num = ts->numerator; den = ts->denominator; }
        }
    if (bpm < 1.0) bpm = 120.0;
    if (num < 1 || den < 1) { num = 4; den = 4; }
    if (! playing) ppq = freePpq;

    static const double lenMul[4] = { 0.5, 1.0, 2.0, 4.0 };
    const int lenIdx = juce::jlimit (0, 3, (int) std::lround (pLen->load()));
    const double barQ = num * 4.0 / den;
    const double patternQ = barQ * lenMul[lenIdx];
    const double qPerSample = bpm / 60.0 / sr;
    const double stepQ = patternQ / numSteps;
    stepLen = stepQ / qPerSample;
    spq = 1.0 / qPerSample;
    bpmShown.store (bpm);

    FxP fp[numRows];
    for (int e = 0; e < numRows; ++e)
    {
        fp[e].en   = pOn[e]->load() > 0.5f;
        fp[e].mode = juce::jlimit (0, 2, (int) std::lround (pMode[e]->load()));
        fp[e].mix  = pMix[e]->load();
        for (int i = 0; i < 4; ++i) fp[e].p[i] = pP[e][i]->load();
    }

    const float inG  = juce::Decibels::decibelsToGain (pIn->load());
    const float outG = juce::Decibels::decibelsToGain (pOut->load());
    const float actCoef = 1.0f - std::exp (-1.0f / (0.004f * (float) sr));
    const int waveEvery = std::max (1, (int) (sr / 40.0));

    float* ch[2] = { buffer.getWritePointer (0), buffer.getWritePointer (1) };

    for (int i = 0; i < n; ++i)
    {
        ctl = ((sampleCounter++ & 31u) == 0u);

        const float in[2] = { ch[0][i] * inG, ch[1][i] * inG };
        ring[0].push (in[0]);
        ring[1].push (in[1]);
        curNow = ring[0].T - 1;

        double q = std::fmod (ppq + (double) i * qPerSample, patternQ);
        if (q < 0.0) q += patternQ;
        const int step = juce::jlimit (0, numSteps - 1, (int) (q / stepQ));

        if (step != lastStep)
        {
            lastStep = step;
            currentStep.store (step);
            for (int e = 0; e < numRows; ++e) stepOn[e] = getCell (e, step);
            effectStepStart (fp);
        }

        for (int e = 0; e < numRows; ++e)
        {
            const float target = (fp[e].en && stepOn[e]) ? 1.0f : 0.0f;
            actSm[e] += (target - actSm[e]) * actCoef;
        }

        float s[2] = { in[0], in[1] };
        doLoop    (fp[0], actSm[0], s);
        doStretch (fp[1], actSm[1], s);
        doVari    (fp[2], actSm[2], s);
        doSpread  (fp[3], actSm[3], s);
        doBlur    (fp[4], actSm[4], s);
        doDistort (fp[5], actSm[5], s);
        doColor   (fp[6], actSm[6], s);
        doSpace   (fp[7], actSm[7], s);

        for (int c = 0; c < 2; ++c)
        {
            float y = s[c] * outG;
            const float a = std::fabs (y);
            if (a > 0.9f) y = (y < 0.0f ? -1.0f : 1.0f) * (0.9f + 0.1f * std::tanh ((a - 0.9f) / 0.1f));
            ch[c][i] = y;
            wavePeak = std::max (wavePeak, std::fabs (y));
        }

        levelLocal = std::max (std::max (std::fabs (ch[0][i]), std::fabs (ch[1][i])), levelLocal * 0.9997f);

        if (++waveCount >= waveEvery)
        {
            waveCount = 0;
            const int w = waveW.load();
            waveHist[(size_t) w].store (wavePeak);
            waveW.store ((w + 1) % 128);
            wavePeak = 0.0f;
        }
    }

    outLevel.store (levelLocal);
    double endQ = std::fmod (ppq + (double) n * qPerSample, patternQ);
    if (endQ < 0.0) endQ += patternQ;
    patternPos.store ((float) (endQ / patternQ));
    if (! playing) freePpq += (double) n * qPerSample;
}

//==============================================================================
void StepMatrixProcessor::randomize()
{
    juce::Random r;
    for (auto& c : grid) c.store (r.nextFloat() < 0.18f);
}

void StepMatrixProcessor::clearGrid()
{
    for (auto& c : grid) c.store (false);
}

int StepMatrixProcessor::getNumPresets() { return (int) presets().size(); }
const char* StepMatrixProcessor::getPresetName (int i)
{
    return presets()[(size_t) juce::jlimit (0, getNumPresets() - 1, i)].name;
}

void StepMatrixProcessor::loadPreset (int idx)
{
    const auto& list = presets();
    idx = juce::jlimit (0, (int) list.size() - 1, idx);
    const auto& pr = list[(size_t) idx];

    for (int r = 0; r < numRows; ++r)
        for (int s = 0; s < numSteps; ++s)
            setCell (r, s, pr.rows[r][s] == 'x');

    auto setNorm = [this] (const juce::String& id, float v)
    {
        if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (v);
    };
    auto setDefault = [this] (const juce::String& id)
    {
        if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->getDefaultValue());
    };

    for (int fx = 0; fx < numRows; ++fx)
    {
        setNorm (SM::pid (fx, "on"), 1.0f);
        setDefault (SM::pid (fx, "mode"));
        setDefault (SM::pid (fx, "mix"));
        for (int i = 0; i < 4; ++i) setDefault (SM::pid (fx, "p" + juce::String (i)));
    }
    for (auto& kv : pr.params) setNorm (kv.first, kv.second);

    presetIndex.store (idx);
}

//==============================================================================
void StepMatrixProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    juce::String s;
    for (auto& c : grid) s << (c.load() ? "1" : "0");
    state.setProperty ("grid", s, nullptr);
    state.setProperty ("preset", presetIndex.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void StepMatrixProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto vt = juce::ValueTree::fromXml (*xml);
        if (! vt.isValid()) return;
        const auto s = vt.getProperty ("grid").toString();
        for (int i = 0; i < juce::jmin ((int) grid.size(), s.length()); ++i)
            grid[(size_t) i].store (s[i] == '1');
        presetIndex.store ((int) vt.getProperty ("preset", 0));
        apvts.replaceState (vt);
    }
}

juce::AudioProcessorEditor* StepMatrixProcessor::createEditor()
{
    return new StepMatrixEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new StepMatrixProcessor();
}
