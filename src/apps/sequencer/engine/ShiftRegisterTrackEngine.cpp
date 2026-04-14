#include "ShiftRegisterTrackEngine.h"

#include "Engine.h"
#include "Groove.h"
#include "Slide.h"

#include "core/Debug.h"
#include "core/utils/Random.h"
#include "core/math/Math.h"

#include "model/Scale.h"

static Random rng;

void ShiftRegisterTrackEngine::reset() {
    _freeRelativeTick = 0;
    _stepCount = 0;
    _activity = false;
    _gateOutput = false;
    _cvOutput = 0.f;
    _cvOutputTarget = 0.f;
    _slideActive = false;
    _gateQueue.clear();
    _cvQueue.clear();

    changePattern();

    // load seeds
    _noteRegister = _sequence->noteRegSeed();
    _gateRegister = _sequence->gateRegSeed();
}

void ShiftRegisterTrackEngine::restart() {
    _freeRelativeTick = 0;
    _stepCount = 0;
}

TrackEngine::TickResult ShiftRegisterTrackEngine::tick(uint32_t tick) {
    ASSERT(_sequence != nullptr, "invalid sequence");
    const auto &sequence = *_sequence;
    const auto *linkData = _linkedTrackEngine ? _linkedTrackEngine->linkData() : nullptr;

    if (linkData) {
        _linkData = *linkData;
        if (linkData->relativeTick % linkData->divisor == 0) {
            triggerStep(tick, linkData->divisor);
        }
    } else {
        uint32_t divisor = sequence.divisor() * (CONFIG_PPQN / CONFIG_SEQUENCE_PPQN);
        uint32_t resetDivisor = sequence.resetMeasure() * _engine.measureDivisor();
        uint32_t relativeTick = resetDivisor == 0 ? tick : tick % resetDivisor;

        // handle reset measure
        if (relativeTick == 0) {
            reset();
        }

        relativeTick = _freeRelativeTick;
        if (++_freeRelativeTick >= divisor) {
            _freeRelativeTick = 0;
        }
        if (relativeTick == 0) {
            triggerStep(tick, divisor);
        }

        _linkData.divisor = divisor;
        _linkData.relativeTick = relativeTick;
        _linkData.sequenceState = nullptr;
    }

    auto &midiOutputEngine = _engine.midiOutputEngine();

    TickResult result = TickResult::NoUpdate;

    while (!_gateQueue.empty() && tick >= _gateQueue.front().tick) {
        result |= TickResult::GateUpdate;
        _activity = _gateQueue.front().gate;
        _gateOutput = (!mute() || fill()) && _activity;
        midiOutputEngine.sendGate(_track.trackIndex(), _gateOutput);
        _gateQueue.pop();
    }

    while (!_cvQueue.empty() && tick >= _cvQueue.front().tick) {
        if (!mute()) {
            result |= TickResult::CvUpdate;
            _cvOutputTarget = _cvQueue.front().cv;
            _slideActive = true;
            midiOutputEngine.sendCv(_track.trackIndex(), _cvOutputTarget);
        }
        _cvQueue.pop();
    }

    return result;
}

void ShiftRegisterTrackEngine::update(float dt) {
    if (_slideActive && _shiftRegisterTrack.slideTime() > 0) {
        _cvOutput = Slide::applySlide(_cvOutput, _cvOutputTarget, _shiftRegisterTrack.slideTime(), dt);
    } else {
        _cvOutput = _cvOutputTarget;
    }
}

void ShiftRegisterTrackEngine::changePattern() {
    _sequence = &_shiftRegisterTrack.sequence(pattern());
}

void ShiftRegisterTrackEngine::shiftRegister(uint64_t &reg, int length) {
    // Turing Machine style: MSB falls off, wraps to LSB with chaos% chance of randomization
    uint64_t mask = (length >= 64) ? ~uint64_t(0) : ((uint64_t(1) << length) - 1);
    int chaos = _sequence->chaos();

    // get the bit that's about to fall off (MSB of the active register)
    uint64_t outgoingBit = (reg >> (length - 1)) & 1;

    // shift left
    reg = (reg << 1) & mask;

    // determine new LSB
    uint64_t newBit;
    // chaos² / 20000 gives exponential curve: 0% at 0, ~0.005% at 1, 50% at 100
    uint32_t chaosThreshold = uint32_t(chaos) * uint32_t(chaos);
    if (chaos > 0 && rng.nextRange(20000) < chaosThreshold) {
        // chaos: random bit
        newBit = rng.nextRange(2);
    } else {
        // deterministic: wrap the outgoing bit
        newBit = outgoingBit;
    }

    reg |= newBit;
}

float ShiftRegisterTrackEngine::computeNoteCV() const {
    const auto &sequence = *_sequence;
    const auto &scale = sequence.selectedScale(_model.project().scale());
    int rootNote = sequence.selectedRootNote(_model.project().rootNote());
    int notesPerOctave = std::max(1, scale.notesPerOctave());

    // read top N bits for note value
    int valueBits = sequence.noteValueBits();
    int regLength = sequence.noteRegLength();
    uint32_t value;
    if (regLength >= valueBits) {
        value = uint32_t((_noteRegister >> (regLength - valueBits)) & ((1 << valueBits) - 1));
    } else {
        value = uint32_t(_noteRegister & ((1 << regLength) - 1));
    }

    // value IS the note index — value bits directly controls the range
    int note = int(value);

    // extract octave and degree within octave
    int degreeInOctave = note % notesPerOctave;
    int noteOctave = note / notesPerOctave;

    // find closest enabled note in the scale filter
    uint32_t filter = sequence.scaleFilter();
    int scaleDegree = degreeInOctave;

    if (!((filter >> degreeInOctave) & 1)) {
        // target note is disabled — search outward for closest enabled
        bool found = false;
        for (int offset = 1; offset <= notesPerOctave / 2 + 1; ++offset) {
            int below = (degreeInOctave - offset + notesPerOctave) % notesPerOctave;
            if ((filter >> below) & 1) {
                scaleDegree = below;
                found = true;
                break;
            }
            int above = (degreeInOctave + offset) % notesPerOctave;
            if ((filter >> above) & 1) {
                scaleDegree = above;
                found = true;
                break;
            }
        }
        if (!found) {
            scaleDegree = degreeInOctave;
        }
    }

    // reconstruct the note with octave preserved
    int note_final = scaleDegree + noteOctave * notesPerOctave + sequence.octave() * notesPerOctave;

    return scale.noteToVolts(note_final) + (scale.isChromatic() ? rootNote : 0) * (1.f / 12.f);
}

bool ShiftRegisterTrackEngine::computeGate() const {
    const auto &sequence = *_sequence;

    // read top N bits for gate value
    int valueBits = sequence.gateValueBits();
    int regLength = sequence.gateRegLength();
    uint32_t value;
    if (regLength >= valueBits) {
        value = uint32_t((_gateRegister >> (regLength - valueBits)) & ((1 << valueBits) - 1));
    } else {
        value = uint32_t(_gateRegister & ((1 << regLength) - 1));
    }

    uint32_t maxRange = (1 << valueBits) - 1;
    int density = sequence.density();

    // density 0% -> threshold = maxRange -> never fires
    // density 100% -> threshold = 0 -> always fires
    uint32_t threshold = maxRange - (uint32_t(density) * maxRange / 100);

    return value >= threshold;
}

void ShiftRegisterTrackEngine::triggerStep(uint32_t tick, uint32_t divisor) {
    ++_stepCount;

    // shift both registers
    shiftRegister(_noteRegister, _sequence->noteRegLength());
    shiftRegister(_gateRegister, _sequence->gateRegLength());

    // compute outputs
    bool gate = computeGate();
    float cv = computeNoteCV();

    // gate: 50% duty cycle
    uint32_t gateLength = divisor / 2;

    if (gate) {
        _gateQueue.pushReplace({ Groove::applySwing(tick, swing()), true });
        _gateQueue.pushReplace({ Groove::applySwing(tick + gateLength, swing()), false });
        // sample-and-hold: only update CV when gate is active
        _cvQueue.push({ Groove::applySwing(tick, swing()), cv });
    }
}
