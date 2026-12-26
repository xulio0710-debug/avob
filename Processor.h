#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>

// Lookahead limiter with hold and two-stage release (sample peak, not true peak).
// Hold and the slow stage keep the gain still during bass cycles, which lowers distortion.
struct Limiter {
    static constexpr int N = 4096;
    float dl[2][N]{}, mv[N]{}, box[N]{}; int64_t mi[N]{}, n = 0; int head = 0, tail = 0, L = 64, W = 128;
    double sum = 0; float env = 1, slow = 1, rel = 0, sAtk = 0, sRel = 0;
    void prepare (double sr) {
        L = juce::jlimit (1, N / 4, (int) std::round (sr * 0.003));
        W = juce::jlimit (L, N - 2, L + (int) std::round (sr * 0.010));
        auto coef = [sr] (double sec) { return 1.f - (float) std::exp (-1.0 / (sec * sr)); };
        rel = coef (0.06); sAtk = coef (0.02); sRel = coef (0.4);
        for (auto& c : dl) std::fill (c, c + N, 0.f);
        std::fill (box, box + N, 1.f); sum = L; env = slow = 1; n = 0; head = tail = 0;
    }
    float process (float& l, float& r, float ceiling, bool on) {
        const float pk = juce::jmax (std::abs (l), std::abs (r));
        const float t = (on && pk > ceiling) ? ceiling / pk : 1.f;
        while (head != tail && mv[(tail + N - 1) % N] >= t) tail = (tail + N - 1) % N;
        mv[tail] = t; mi[tail] = n; tail = (tail + 1) % N;
        while (mi[head] < n - W) head = (head + 1) % N;
        env = juce::jmin (mv[head], env + (1.f - env) * rel);
        slow += (env < slow ? sAtk : sRel) * (env - slow);
        const float e = juce::jmin (env, slow);
        const int p = (int) (n % L); sum += e - box[p]; box[p] = e;
        const int w = (int) (n % N), rd = (int) ((n + N - L) % N);
        dl[0][w] = l; dl[1][w] = r;
        const float g = juce::jmin (1.f, (float) (sum / L));
        l = juce::jlimit (-ceiling, ceiling, dl[0][rd] * (on ? g : 1.f)); r = juce::jlimit (-ceiling, ceiling, dl[1][rd] * (on ? g : 1.f));
        if (! on) { l = dl[0][rd] * g; r = dl[1][rd] * g; }
        ++n; return g;
    }
};

class AbovProcessor : public juce::AudioProcessor {
public:
    AbovProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "ABOV"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> inPk{0}, inRms{0}, outPk{0}, outRms{0}, gr[3]{};
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    struct Raw { std::atomic<float> *amount, *mode, *bypass, *scExt, *inputGain, *outputGain, *drive, *ceiling, *band[3]; } raw {};
    void chunk (float* l, float* r, const float* sl, const float* sr, int n);
    double fs = 48000; int latency = 0;
    juce::SmoothedValue<float> amount, mode, inG, outG, drive, byp;
    juce::dsp::IIR::Filter<float> eq[3][2];
    float lp[2][2]{}, split[2][2]{}, env[3]{}, sideLp = 0, satLp[2]{}, dc[2]{}, dcIn[2]{};
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> cleanDelay{4096}, dryDelay{4096};
    Limiter limiter;
};
