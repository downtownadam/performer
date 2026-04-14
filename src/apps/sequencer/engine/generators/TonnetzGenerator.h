#pragma once

#include "Config.h"

#include "Generator.h"

#include "core/math/Math.h"

#include <array>

class TonnetzGenerator : public Generator {
public:
    enum class Param {
        X,
        Y,
        Seed,
        Range,
        Density,
        Last
    };

    struct Params {
        uint8_t x = 127;       // style space X (0-255)
        uint8_t y = 127;       // style space Y (0-255)
        uint16_t seed = 0;     // Markov chain seed (0-1000)
        uint8_t range = 2;     // octave range (1-4)
        uint8_t density = 75;  // gate density percentage (0-100)
    };

    TonnetzGenerator(SequenceBuilder &builder, Params &params);

    Mode mode() const override { return Mode::Tonnetz; }

    int paramCount() const override { return int(Param::Last); }
    const char *paramName(int index) const override;
    void editParam(int index, int value, bool shift) override;
    void printParam(int index, StringBuilder &str) const override;

    void init() override;
    void update() override;

    // accessors
    int x() const { return _params.x; }
    void setX(int x) { _params.x = clamp(x, 0, 255); }

    int y() const { return _params.y; }
    void setY(int y) { _params.y = clamp(y, 0, 255); }

    int seed() const { return _params.seed; }
    void setSeed(int seed) { _params.seed = clamp(seed, 0, 1000); }

    int range() const { return _params.range; }
    void setRange(int range) { _params.range = clamp(range, 1, 4); }

    int density() const { return _params.density; }
    void setDensity(int density) { _params.density = clamp(density, 0, 100); }

    // visualization data
    struct StepData {
        int note;       // note value as scale degree
        bool gate;
        bool slide;
    };

    const std::array<StepData, CONFIG_STEP_COUNT> &stepData() const { return _stepData; }
    int stepCount() const { return _stepCount; }

private:
    // Fast exp approximation for RBF evaluation
    static float fastExp(float x);

    // Evaluate RBF at (px, py), fill _transitionMatrix
    void evaluateRBF(float px, float py);

    // Sample next interval from transition matrix row
    int sampleInterval(int currentIdx, uint32_t randomValue);

    // Convert semitone interval to scale degree interval
    int semitoneToScaleDegree(int semitones, int notesPerOctave);

    Params &_params;
    int _stepCount = 0;
    std::array<StepData, CONFIG_STEP_COUNT> _stepData;

    // Reconstructed transition matrix (25x25), row-stochastic
    static constexpr int NumIntervals = 25;
    static constexpr int IntervalMin = -12;
    float _transitionMatrix[NumIntervals][NumIntervals];
};
