#include "PluginProcessor.h"
#include "PluginEditor.h"

using juce::Decibels;

//==============================================================================
MixKingProcessor::MixKingProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MIXKING", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout MixKingProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (const auto& d : mk::paramDefs())
    {
        const juce::String unit (d.unit);
        const int dec = d.decimals;

        auto attrs = juce::AudioParameterFloatAttributes()
                         .withLabel (unit.trim())
                         .withStringFromValueFunction ([unit, dec] (float v, int) { return juce::String (v, dec) + unit; })
                         .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); });

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { d.id, 1 },
            d.name,
            juce::NormalisableRange<float> (d.lo, d.hi, d.step, d.skew),
            d.def,
            attrs));
    }

    return layout;
}

bool MixKingProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();

    if (in != out)
        return false;

    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void MixKingProcessor::applyPreset (int index)
{
    const auto& list = mk::presets();
    if (index < 0 || index >= (int) list.size())
        return;

    for (const auto& d : mk::paramDefs())
        if (auto* p = apvts.getParameter (d.id))
            p->setValueNotifyingHost (p->convertTo0to1 (d.def));

    for (const auto& kv : list[(size_t) index].values)
        if (auto* p = apvts.getParameter (kv.first))
            p->setValueNotifyingHost (p->convertTo0to1 (kv.second));
}

//==============================================================================
void MixKingProcessor::prepareToPlay (double sr, int maxBlock)
{
    sampleRate = sr;

    delayLine.prepare ((int) (sr * 1.6) + 8);
    preDelay.prepare ((int) (sr * 0.25) + 8);

    const int bs = juce::jmax (1, maxBlock);
    work.setSize (2, bs);
    dry.setSize (2, bs);
    wet.setSize (2, bs);

    auto P = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    inSm.reset (sr, 0.03);
    outSm.reset (sr, 0.03);
    mixSm.reset (sr, 0.03);
    dlySm.reset (sr, 0.08);
    inSm.setCurrentAndTargetValue (Decibels::decibelsToGain (P ("in_gain")));
    outSm.setCurrentAndTargetValue (Decibels::decibelsToGain (P ("out_gain")));
    mixSm.setCurrentAndTargetValue (P ("mix") * 0.01f);
    dlySm.setCurrentAndTargetValue (P ("dly_time") * 0.001f * (float) sr);

    reverb.setSampleRate (sr);
    reverb.reset();

    for (auto* b : { &hpfA, &hpfB, &eqMud, &eqBass, &eqPres, &eqTreb, &eqAir, &dsHP, &distLP, &dlyLP, &revHP })
        b->reset();

    grState = 0.0f;
    dsHEnv = dsFEnv = 0.0f;
    limGain = 1.0f;
    crushPhase = holdL = holdR = 0.0f;
}

//==============================================================================
void MixKingProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    const int nCh = buffer.getNumChannels();

    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, n);

    if (n == 0 || nCh == 0)
        return;

    work.setSize (2, n, false, false, true);
    dry.setSize (2, n, false, false, true);
    wet.setSize (2, n, false, false, true);

    work.copyFrom (0, 0, buffer, 0, 0, n);
    work.copyFrom (1, 0, buffer, nCh > 1 ? 1 : 0, 0, n);
    dry.makeCopyOf (work, true);

    //-------------------------------------------------------- read parameters
    auto P = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    const float sr = (float) sampleRate;

    inSm.setTargetValue (Decibels::decibelsToGain (P ("in_gain")));
    outSm.setTargetValue (Decibels::decibelsToGain (P ("out_gain")));
    mixSm.setTargetValue (P ("mix") * 0.01f);
    const float width = P ("width") * 0.01f;
    const float ceilLin = Decibels::decibelsToGain (P ("ceiling"));
    const float limRel = std::exp (-1.0f / (0.08f * sr));

    // clean-up
    const float hpfHz = P ("hpf");
    const bool hpfOn = hpfHz > 21.0f;
    if (hpfOn)
    {
        hpfA.highpass (sr, hpfHz, 0.5412);
        hpfB.highpass (sr, hpfHz, 1.3066);
    }

    const float mudDb = P ("eq_mud");
    const bool mudOn = std::abs (mudDb) > 0.05f;
    if (mudOn)
        eqMud.peak (sr, 300.0, 0.9, mudDb);

    const float dsFreq = P ("ds_freq");
    const float dsAmt = P ("ds_amt") * 0.01f;
    const bool dsOn = dsAmt > 0.001f;
    if (dsOn)
        dsHP.highpass (sr, dsFreq, 0.7071);
    const float dsAtk = std::exp (-1.0f / (0.0003f * sr));
    const float dsRel = std::exp (-1.0f / (0.025f * sr));
    const float dsThrDb = -9.0f;

    // compressor
    const float cThr = P ("comp_thr");
    const float cRatio = P ("comp_ratio");
    const float cMake = P ("comp_makeup");
    const float cMix = P ("comp_mix") * 0.01f;
    const float cAtt = std::exp (-1.0f / (P ("comp_att") * 0.001f * sr));
    const float cRel = std::exp (-1.0f / (P ("comp_rel") * 0.001f * sr));
    const float knee = 6.0f;
    float minGr = 0.0f;

    // tone eq
    const float bassDb = P ("eq_bass"), presDb = P ("eq_pres"), trebDb = P ("eq_treb"), airDb = P ("eq_air");
    const bool bassOn = std::abs (bassDb) > 0.05f;
    const bool presOn = std::abs (presDb) > 0.05f;
    const bool trebOn = std::abs (trebDb) > 0.05f;
    const bool airOn = airDb > 0.05f;
    if (bassOn) eqBass.lowShelf (sr, 120.0, bassDb);
    if (presOn) eqPres.peak (sr, 3500.0, 0.8, presDb);
    if (trebOn) eqTreb.highShelf (sr, 8000.0, trebDb);
    if (airOn) eqAir.highShelf (sr, 14000.0, airDb);

    // distortion
    const float drive01 = P ("dist_drive") * 0.01f;
    const bool driveOn = drive01 > 0.001f;
    const float dMix = P ("dist_mix") * 0.01f;
    const float dK = 1.0f + drive01 * 24.0f;
    const float dComp = 1.0f / std::sqrt (dK);
    if (driveOn)
        distLP.lowpass (sr, P ("dist_tone"), 0.7071);

    // crush
    const float bits = P ("crush_bits");
    const float rate = P ("crush_rate");
    const float crMix = P ("crush_mix") * 0.01f;
    const bool bitsOn = bits < 23.5f;
    const bool rateOn = rate < sr * 0.98f;
    const bool crushOn = bitsOn || rateOn;
    const float crLevels = std::exp2 (bits - 1.0f);
    const float crInc = rate / sr;

    // delay
    dlySm.setTargetValue (P ("dly_time") * 0.001f * sr);
    const float dFb = P ("dly_fb") * 0.01f;
    const float dSpread = P ("dly_spread") * 0.01f;
    const float dMixD = P ("dly_mix") * 0.01f;
    dlyLP.lowpass (sr, P ("dly_tone"), 0.7071);

    // reverb
    const float pdSamples = P ("rev_pre") * 0.001f * sr;
    const float revMix = P ("rev_mix") * 0.01f;
    revHP.highpass (sr, 250.0, 0.7071);
    {
        juce::Reverb::Parameters rp;
        rp.roomSize = 0.25f + 0.74f * (P ("rev_size") * 0.01f);
        rp.damping = P ("rev_damp") * 0.01f;
        rp.wetLevel = 0.33f;
        rp.dryLevel = 0.0f;
        rp.width = P ("rev_width") * 0.01f;
        rp.freezeMode = 0.0f;
        reverb.setParameters (rp);
    }

    //-------------------------------------------------------- pass 1: channel strip + sends
    float* L = work.getWritePointer (0);
    float* R = work.getWritePointer (1);
    float* wL = wet.getWritePointer (0);
    float* wR = wet.getWritePointer (1);

    for (int i = 0; i < n; ++i)
    {
        float l = L[i], r = R[i];

        const float ig = inSm.getNextValue();
        l *= ig;
        r *= ig;

        // low cut (4th order)
        if (hpfOn)
        {
            l = hpfB.process (0, hpfA.process (0, l));
            r = hpfB.process (1, hpfA.process (1, r));
        }

        // low-mid (mud) control
        if (mudOn)
        {
            l = eqMud.process (0, l);
            r = eqMud.process (1, r);
        }

        // compressor (stereo linked, soft knee, parallel mix)
        {
            const float det = std::max (std::abs (l), std::abs (r));
            const float lvl = Decibels::gainToDecibels (det, -100.0f);
            const float over = lvl - cThr;
            float grTarget = 0.0f;

            if (2.0f * over > -knee)
            {
                if (2.0f * std::abs (over) <= knee)
                {
                    const float x = over + knee * 0.5f;
                    grTarget = (1.0f / cRatio - 1.0f) * x * x / (2.0f * knee);
                }
                else
                {
                    grTarget = (1.0f / cRatio - 1.0f) * over;
                }
            }

            const float coef = grTarget < grState ? cAtt : cRel;
            grState = coef * grState + (1.0f - coef) * grTarget;
            minGr = std::min (minGr, grState);

            const float g = Decibels::decibelsToGain (grState + cMake);
            const float k = 1.0f + (g - 1.0f) * cMix;
            l *= k;
            r *= k;
        }

        // de-esser (level-independent: compares highs to full-band level)
        if (dsOn)
        {
            const float hl = dsHP.process (0, l);
            const float hr = dsHP.process (1, r);
            const float hdet = std::max (std::abs (hl), std::abs (hr));
            const float fdet = std::max (std::abs (l), std::abs (r));

            dsHEnv = hdet > dsHEnv ? dsAtk * dsHEnv + (1.0f - dsAtk) * hdet
                                   : dsRel * dsHEnv + (1.0f - dsRel) * hdet;
            dsFEnv = fdet > dsFEnv ? dsAtk * dsFEnv + (1.0f - dsAtk) * fdet
                                   : dsRel * dsFEnv + (1.0f - dsRel) * fdet;

            float red = 0.0f;
            if (dsFEnv > 1.0e-4f)
            {
                const float ratioDb = Decibels::gainToDecibels (dsHEnv, -100.0f)
                                      - Decibels::gainToDecibels (dsFEnv, -100.0f);
                const float ov = ratioDb - dsThrDb;
                if (ov > 0.0f)
                    red = std::min (12.0f, ov * dsAmt * 1.5f);
            }

            const float cut = 1.0f - Decibels::decibelsToGain (-red);
            l -= hl * cut;
            r -= hr * cut;
        }

        // tone EQ
        if (bassOn) { l = eqBass.process (0, l); r = eqBass.process (1, r); }
        if (presOn) { l = eqPres.process (0, l); r = eqPres.process (1, r); }
        if (trebOn) { l = eqTreb.process (0, l); r = eqTreb.process (1, r); }
        if (airOn)  { l = eqAir.process (0, l);  r = eqAir.process (1, r); }

        // distortion (tanh saturation, tone filter, parallel mix)
        if (driveOn)
        {
            float dl = std::tanh (dK * l) * dComp;
            float dr = std::tanh (dK * r) * dComp;
            dl = distLP.process (0, dl);
            dr = distLP.process (1, dr);
            l += (dl - l) * dMix;
            r += (dr - r) * dMix;
        }

        // bit crusher + sample rate reducer
        if (crushOn)
        {
            float cl = l, cr = r;

            if (rateOn)
            {
                crushPhase += crInc;
                if (crushPhase >= 1.0f)
                {
                    crushPhase -= 1.0f;
                    holdL = l;
                    holdR = r;
                }
                cl = holdL;
                cr = holdR;
            }

            if (bitsOn)
            {
                cl = std::round (cl * crLevels) / crLevels;
                cr = std::round (cr * crLevels) / crLevels;
            }

            l += (cl - l) * crMix;
            r += (cr - r) * crMix;
        }

        // stereo delay (send-style, filtered feedback)
        {
            const float tL = dlySm.getNextValue();
            const float tR = tL * (1.0f + 0.5f * dSpread);
            const float dl = dlyLP.process (0, delayLine.read (0, tL));
            const float dr = dlyLP.process (1, delayLine.read (1, tR));
            delayLine.write (l + dl * dFb, r + dr * dFb);
            delayLine.advance();
            l += dl * dMixD;
            r += dr * dMixD;
        }

        // reverb send: pre-delay, then low cut so the reverb stays clean
        {
            float rl = l, rr = r;
            preDelay.write (l, r);
            if (pdSamples >= 1.0f)
            {
                rl = preDelay.read (0, pdSamples);
                rr = preDelay.read (1, pdSamples);
            }
            preDelay.advance();
            wL[i] = revHP.process (0, rl);
            wR[i] = revHP.process (1, rr);
        }

        L[i] = l;
        R[i] = r;
    }

    reverb.processStereo (wL, wR, n);

    //-------------------------------------------------------- pass 2: reverb return, width, dry/wet, output, limiter
    const float* dL = dry.getReadPointer (0);
    const float* dR = dry.getReadPointer (1);
    float peak = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        float l = L[i] + wL[i] * revMix;
        float r = R[i] + wR[i] * revMix;

        const float m = 0.5f * (l + r);
        const float s = 0.5f * (l - r) * width;
        l = m + s;
        r = m - s;

        const float mx = mixSm.getNextValue();
        l = dL[i] + (l - dL[i]) * mx;
        r = dR[i] + (r - dR[i]) * mx;

        const float og = outSm.getNextValue();
        l *= og;
        r *= og;

        // zero-latency safety limiter
        const float pk = std::max (std::abs (l), std::abs (r));
        const float need = pk > ceilLin ? ceilLin / pk : 1.0f;
        limGain = std::min (need, limRel * limGain + (1.0f - limRel));
        l = juce::jlimit (-ceilLin, ceilLin, l * limGain);
        r = juce::jlimit (-ceilLin, ceilLin, r * limGain);

        peak = std::max (peak, std::max (std::abs (l), std::abs (r)));
        L[i] = l;
        R[i] = r;
    }

    buffer.copyFrom (0, 0, work, 0, 0, n);
    if (nCh > 1)
        buffer.copyFrom (1, 0, work, 1, 0, n);

    grMeter.store (minGr);
    outPeak.store (peak);
}

//==============================================================================
juce::AudioProcessorEditor* MixKingProcessor::createEditor()
{
    return new MixKingEditor (*this);
}

void MixKingProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void MixKingProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MixKingProcessor();
}
