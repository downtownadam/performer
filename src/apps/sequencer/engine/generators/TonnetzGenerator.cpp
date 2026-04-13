#include "TonnetzGenerator.h"
#include "ArpeggioModel.h"

#include "model/Curve.h"

#include "core/utils/Random.h"

#include <cmath>
#include <cstdlib>

TonnetzGenerator::TonnetzGenerator(SequenceBuilder &builder, Params &params) :
    Generator(builder),
    _params(params)
{
    update();
}

const char *TonnetzGenerator::paramName(int index) const {
    switch (Param(index)) {
    case Param::X:          return "X";
    case Param::Y:          return "Y";
    case Param::Seed:       return "Seed";
    case Param::Range:      return "Range";
    case Param::Density:    return "Density";
    case Param::Last:       break;
    }
    return nullptr;
}

void TonnetzGenerator::editParam(int index, int value, bool shift) {
    switch (Param(index)) {
    case Param::X:          setX(x() + value * (shift ? 16 : 1)); break;
    case Param::Y:          setY(y() + value * (shift ? 16 : 1)); break;
    case Param::Seed:       setSeed(seed() + value); break;
    case Param::Range:      setRange(range() + value); break;
    case Param::Density:    setDensity(density() + value * (shift ? 10 : 1)); break;
    case Param::Last:       break;
    }
}

void TonnetzGenerator::printParam(int index, StringBuilder &str) const {
    switch (Param(index)) {
    case Param::X:          str("%d", x()); break;
    case Param::Y:          str("%d", y()); break;
    case Param::Seed:       str("%d", seed()); break;
    case Param::Range:      str("%d oct", range()); break;
    case Param::Density:    str("%d%%", density()); break;
    case Param::Last:       break;
    }
}

void TonnetzGenerator::init() {
    _params = Params();
    update();
}

float TonnetzGenerator::fastExp(float x) {
    // Fast exp approximation using Schraudolph's method
    // Accurate to ~2% for x in [-10, 0], which is our range for RBF
    if (x < -10.f) return 0.f;
    union { float f; int32_t i; } v;
    v.i = (int32_t)(12102203.f * x + 1064866805.f);
    return v.f;
}

void TonnetzGenerator::evaluateRBF(float px, float py) {
    // Compute RBF weights for each node
    float rbfValues[ArpeggioModel::NumNodes];

    for (int n = 0; n < ArpeggioModel::NumNodes; ++n) {
        float dx = px - ArpeggioModel::centers[n][0];
        float dy = py - ArpeggioModel::centers[n][1];
        float dist2 = dx * dx + dy * dy;
        rbfValues[n] = fastExp(-dist2 * ArpeggioModel::InvTwoSigma2);
    }

    // Reconstruct transition matrix: sum of weighted node matrices
    for (int i = 0; i < NumIntervals; ++i) {
        float rowSum = 0.f;
        for (int j = 0; j < NumIntervals; ++j) {
            float val = 0.f;
            int offset = i * NumIntervals + j;
            for (int n = 0; n < ArpeggioModel::NumNodes; ++n) {
                val += rbfValues[n] * ArpeggioModel::weights[n][offset] * ArpeggioModel::WeightScale;
            }
            // Clamp to non-negative (probabilities)
            val = val > 0.f ? val : 0.f;
            _transitionMatrix[i][j] = val;
            rowSum += val;
        }
        // Normalize row to sum to 1
        if (rowSum > 0.f) {
            float invSum = 1.f / rowSum;
            for (int j = 0; j < NumIntervals; ++j) {
                _transitionMatrix[i][j] *= invSum;
            }
        } else {
            // Uniform fallback
            for (int j = 0; j < NumIntervals; ++j) {
                _transitionMatrix[i][j] = 1.f / NumIntervals;
            }
        }
    }
}

int TonnetzGenerator::sampleInterval(int currentIdx, uint32_t randomValue) {
    // Sample from the transition matrix row using the random value
    float threshold = (randomValue & 0xFFFF) / 65536.f;
    float cumulative = 0.f;
    for (int j = 0; j < NumIntervals; ++j) {
        cumulative += _transitionMatrix[currentIdx][j];
        if (cumulative >= threshold) {
            return j;
        }
    }
    return NumIntervals / 2; // fallback: unison
}

int TonnetzGenerator::semitoneToScaleDegree(int semitones, int notesPerOctave) {
    if (notesPerOctave == 12) {
        return semitones; // chromatic: 1:1 mapping
    }
    // Proportional mapping: scale_degrees = round(semitones * npo / 12)
    // Handles sign correctly
    if (semitones >= 0) {
        return (semitones * notesPerOctave + 6) / 12;
    } else {
        return -((-semitones * notesPerOctave + 6) / 12);
    }
}

void TonnetzGenerator::update() {
    Random rng(_params.seed);

    int length = _builder.length();
    _stepCount = length;
    int npo = _builder.notesPerOctave();

    // Evaluate RBF to build transition matrix
    evaluateRBF((float)_params.x, (float)_params.y);

    // Note range in scale degrees
    int maxDegrees = npo * _params.range;
    int noteLow = -maxDegrees / 2;
    int noteHigh = maxDegrees - maxDegrees / 2 - 1;

    // Markov chain: generate interval sequence
    int currentIdx = NumIntervals / 2; // start at unison (index 12)
    int note = 0; // start at root
    int prevNote = 0;

    for (int i = 0; i < length; ++i) {
        if (i > 0) {
            // Build range-aware probability distribution:
            // suppress intervals that would take us out of the allowed range
            float biased[NumIntervals];
            float biasedSum = 0.f;
            for (int j = 0; j < NumIntervals; ++j) {
                int semitones = j + IntervalMin;
                int degrees = semitoneToScaleDegree(semitones, npo);
                int candidate = note + degrees;
                float p = _transitionMatrix[currentIdx][j];
                if (candidate < noteLow || candidate > noteHigh) {
                    p *= 0.02f; // strongly discourage but don't forbid
                }
                biased[j] = p;
                biasedSum += p;
            }

            // Sample from biased distribution
            float threshold = 0.f;
            if (biasedSum > 0.f) {
                threshold = (rng.next() & 0xFFFF) / 65536.f * biasedSum;
            }
            float cumulative = 0.f;
            int nextIdx = NumIntervals / 2; // fallback: unison
            for (int j = 0; j < NumIntervals; ++j) {
                cumulative += biased[j];
                if (cumulative >= threshold) {
                    nextIdx = j;
                    break;
                }
            }

            // Convert semitone interval to scale degrees
            int semitoneInterval = nextIdx + IntervalMin;
            int degreeInterval = semitoneToScaleDegree(semitoneInterval, npo);

            note += degreeInterval;
            note = clamp(note, noteLow, noteHigh);

            currentIdx = nextIdx;
        }

        // Gate based on density
        // Always consume RNG to keep sequence stable
        bool gate = (int)rng.nextRange(100) < _params.density;

        // Slide on small intervals (1-2 scale degrees)
        bool slideOn = false;
        int dist = std::abs(note - prevNote);
        rng.next(); // consume RNG for stability
        if (i > 0 && dist > 0 && dist <= 2) {
            slideOn = true;
        }

        // Assign condition based on metrical position and melodic role
        int condition = 0; // Off (always play)
        if (gate) {
            int pos = (length > 0) ? (i * 32 / length) : i;
            int weight;
            if (pos % 16 == 0) weight = 4;
            else if (pos % 8 == 0) weight = 3;
            else if (pos % 4 == 0) weight = 2;
            else if (pos % 2 == 0) weight = 1;
            else weight = 0;

            // Melodic importance: small intervals and root proximity are more essential
            bool isChordTone = (note % _builder.notesPerOctave() == 0) || // root
                               (std::abs(note) <= 1);                      // near root
            int condRoll = (int)rng.nextRange(100);

            if (weight >= 3 || isChordTone) {
                condition = 0;  // Off: strong beats and chord tones always play
            } else if (weight == 2) {
                // Beats 2/4: mostly play, some variety
                if (condRoll < 20) condition = 3;       // Pre (musical momentum)
                else if (condRoll < 35) condition = 7;  // 1:2
                else condition = 0;
            } else if (weight == 1) {
                // 8th note off-beats: passing tones, more conditional
                if (slideOn) {
                    condition = 0;  // slides should always play for smooth lines
                } else if (condRoll < 25) condition = 3;       // Pre
                else if (condRoll < 50) condition = 7;         // 1:2
                else if (condRoll < 65) condition = 12;        // 1:4
                else if (condRoll < 80) condition = 1;         // Fill
                else condition = 0;
            } else {
                // 16th notes: ornamental, heavily conditional
                if (condRoll < 25) condition = 1;        // Fill
                else if (condRoll < 45) condition = 12;  // 1:4
                else if (condRoll < 60) condition = 3;   // Pre (melodic inertia)
                else if (condRoll < 75) condition = 6;   // !First
                else if (condRoll < 90) condition = 7;   // 1:2
                else condition = 13;                      // 2:4 (stagger with 1:4)
            }
        } else {
            rng.next(); // consume RNG for stability
        }

        // Store visualization data
        _stepData[i].note = note;
        _stepData[i].gate = gate;
        _stepData[i].slide = slideOn;

        // Write to sequence
        if (_builder.isCurveBuilder()) {
            // Curve mode: map melodic contour to CV modulation
            // Note pitch → min/max voltage range, melodic motion → curve shapes
            int noteRange = noteHigh - noteLow;
            int noteNorm = (noteRange > 0) ? ((note - noteLow) * 255 / noteRange) : 127;
            int minVal = clamp(noteNorm - 20, 0, 255);
            int maxVal = clamp(noteNorm + 20, 0, 255);

            // Shape from melodic direction and interval size
            int shape;
            int direction = note - prevNote;
            if (i == 0) {
                shape = Curve::RampUp;
            } else if (slideOn) {
                // Smooth transitions for conjunct motion
                shape = (direction >= 0) ? Curve::SmoothUp : Curve::SmoothDown;
            } else if (dist > 4) {
                // Large leaps: dramatic shapes
                shape = (direction > 0) ? Curve::ExpUp : Curve::ExpDown;
            } else if (dist == 0) {
                // Repeated note: sustained or pulsing
                shape = rng.nextBinary() ? Curve::High : Curve::Bell;
            } else {
                // Normal steps: linear ramps following direction
                shape = (direction > 0) ? Curve::RampUp : Curve::RampDown;
            }

            // Variation: complementary shape for texture
            int varShape;
            if (shape == Curve::RampUp || shape == Curve::ExpUp)
                varShape = Curve::Triangle;
            else if (shape == Curve::RampDown || shape == Curve::ExpDown)
                varShape = Curve::Bell;
            else
                varShape = Curve::RampUp;

            _builder.setShape(i, shape);
            _builder.setShapeVariation(i, varShape);
            _builder.setShapeVariationProbability(i, (dist > 2) ? 4 : 2);
            _builder.setMin(i, gate ? minVal : 0);
            _builder.setMax(i, gate ? maxVal : 0);
            _builder.setCurveGate(i, gate ? 8 : 0);
        } else {
            // Note mode
            _builder.setNote(i, note);
            _builder.setGate(i, gate);
            _builder.setSlide(i, slideOn);
            _builder.setStepLength(i, slideOn ? 5 : 3);
            _builder.setGateProbability(i, 7);
            _builder.setCondition(i, condition);
        }

        prevNote = note;
    }

    // Clear remaining steps
    for (int i = length; i < CONFIG_STEP_COUNT; ++i) {
        _stepData[i] = { 0, false, false };
    }
}
