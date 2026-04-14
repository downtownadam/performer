#pragma once

#include "Config.h"
#include "Serialize.h"
#include "ModelUtils.h"
#include "Types.h"
#include "Scale.h"
#include "Routing.h"

#include "core/math/Math.h"
#include "core/utils/StringBuilder.h"
#include "core/utils/Random.h"

#include <cstdint>

class ShiftRegisterSequence {
public:
    //----------------------------------------
    // Types
    //----------------------------------------

    static constexpr int MinRegLength = 1;
    static constexpr int MaxRegLength = 64;
    static constexpr int DefaultRegLength = 32;

    static constexpr int MinValueBits = 3;
    static constexpr int MaxValueBits = 8;
    static constexpr int DefaultValueBits = 4;


    //----------------------------------------
    // Properties
    //----------------------------------------

    // trackIndex

    int trackIndex() const { return _trackIndex; }

    // scale

    int scale() const { return _scale.get(isRouted(Routing::Target::Scale)); }
    void setScale(int scale, bool routed = false) {
        int prev = _scale.get(false);
        _scale.set(clamp(scale, -1, Scale::Count - 1), routed);
        if (!routed && _scale.get(false) != prev) {
            resetScaleFilter();
        }
    }

    int indexedScale() const { return scale() + 1; }
    void setIndexedScale(int index) {
        setScale(index - 1);
    }

    void editScale(int value, bool shift) {
        if (!isRouted(Routing::Target::Scale)) {
            setScale(scale() + value);
        }
    }

    void printScale(StringBuilder &str) const {
        printRouted(str, Routing::Target::Scale);
        str(scale() < 0 ? "Default" : Scale::name(scale()));
    }

    const Scale &selectedScale(int defaultScale) const {
        return Scale::get(scale() < 0 ? defaultScale : scale());
    }

    // rootNote

    int rootNote() const { return _rootNote.get(isRouted(Routing::Target::RootNote)); }
    void setRootNote(int rootNote, bool routed = false) {
        int prev = _rootNote.get(false);
        _rootNote.set(clamp(rootNote, -1, 11), routed);
        if (!routed && _rootNote.get(false) != prev) {
            resetScaleFilter();
        }
    }

    int indexedRootNote() const { return rootNote() + 1; }
    void setIndexedRootNote(int index) {
        setRootNote(index - 1);
    }

    void editRootNote(int value, bool shift) {
        if (!isRouted(Routing::Target::RootNote)) {
            setRootNote(rootNote() + value);
        }
    }

    void printRootNote(StringBuilder &str) const {
        printRouted(str, Routing::Target::RootNote);
        if (rootNote() < 0) {
            str("Default");
        } else {
            Types::printNote(str, rootNote());
        }
    }

    int selectedRootNote(int defaultRootNote) const {
        return rootNote() < 0 ? defaultRootNote : rootNote();
    }

    // divisor

    int divisor() const { return _divisor.get(isRouted(Routing::Target::Divisor)); }
    void setDivisor(int divisor, bool routed = false) {
        _divisor.set(ModelUtils::clampDivisor(divisor), routed);
    }

    int indexedDivisor() const { return ModelUtils::divisorToIndex(divisor()); }
    void setIndexedDivisor(int index) {
        int divisor = ModelUtils::indexToDivisor(index);
        if (divisor > 0) {
            setDivisor(divisor);
        }
    }

    void editDivisor(int value, bool shift) {
        if (!isRouted(Routing::Target::Divisor)) {
            setDivisor(ModelUtils::adjustedByDivisor(divisor(), value, shift));
        }
    }

    void printDivisor(StringBuilder &str) const {
        printRouted(str, Routing::Target::Divisor);
        ModelUtils::printDivisor(str, divisor());
    }

    // resetMeasure

    int resetMeasure() const { return _resetMeasure; }
    void setResetMeasure(int resetMeasure) {
        _resetMeasure = clamp(resetMeasure, 0, 128);
    }

    void editResetMeasure(int value, bool shift) {
        setResetMeasure(ModelUtils::adjustedByPowerOfTwo(resetMeasure(), value, shift));
    }

    void printResetMeasure(StringBuilder &str) const {
        if (resetMeasure() == 0) {
            str("off");
        } else {
            str("%d %s", resetMeasure(), resetMeasure() > 1 ? "bars" : "bar");
        }
    }

    // noteRegLength

    int noteRegLength() const { return _noteRegLength; }
    void setNoteRegLength(int length) {
        int oldLength = _noteRegLength;
        _noteRegLength = clamp(length, MinRegLength, MaxRegLength);
        if (_noteRegLength > oldLength) {
            randomizeNewBits(_noteRegSeed, oldLength, _noteRegLength);
        }
    }

    void editNoteRegLength(int value, bool shift) {
        setNoteRegLength(noteRegLength() + value);
    }

    void printNoteRegLength(StringBuilder &str) const {
        str("%d", noteRegLength());
    }

    // gateRegLength

    int gateRegLength() const { return _gateRegLength; }
    void setGateRegLength(int length) {
        int oldLength = _gateRegLength;
        _gateRegLength = clamp(length, MinRegLength, MaxRegLength);
        if (_gateRegLength > oldLength) {
            randomizeNewBits(_gateRegSeed, oldLength, _gateRegLength);
        }
    }

    void editGateRegLength(int value, bool shift) {
        setGateRegLength(gateRegLength() + value);
    }

    void printGateRegLength(StringBuilder &str) const {
        str("%d", gateRegLength());
    }

    // noteValueBits

    int noteValueBits() const { return _noteValueBits; }
    void setNoteValueBits(int bits) {
        _noteValueBits = clamp(bits, MinValueBits, MaxValueBits);
    }

    void editNoteValueBits(int value, bool shift) {
        setNoteValueBits(noteValueBits() + value);
    }

    void printNoteValueBits(StringBuilder &str) const {
        str("%d", noteValueBits());
    }

    // gateValueBits

    int gateValueBits() const { return _gateValueBits; }
    void setGateValueBits(int bits) {
        _gateValueBits = clamp(bits, MinValueBits, MaxValueBits);
    }

    void editGateValueBits(int value, bool shift) {
        setGateValueBits(gateValueBits() + value);
    }

    void printGateValueBits(StringBuilder &str) const {
        str("%d", gateValueBits());
    }

    // noteRegSeed

    uint64_t noteRegSeed() const { return _noteRegSeed; }
    void setNoteRegSeed(uint64_t seed) {
        _noteRegSeed = seed;
    }

    void printNoteRegSeed(StringBuilder &str) const {
        str("%08X", uint32_t(_noteRegSeed & 0xFFFFFFFF));
    }

    // gateRegSeed

    uint64_t gateRegSeed() const { return _gateRegSeed; }
    void setGateRegSeed(uint64_t seed) {
        _gateRegSeed = seed;
    }

    void printGateRegSeed(StringBuilder &str) const {
        str("%08X", uint32_t(_gateRegSeed & 0xFFFFFFFF));
    }

    // chaos

    int chaos() const { return _chaos.get(isRouted(Routing::Target::Chaos)); }
    void setChaos(int chaos, bool routed = false) {
        _chaos.set(clamp(chaos, 0, 100), routed);
    }

    void editChaos(int value, bool shift) {
        if (!isRouted(Routing::Target::Chaos)) {
            setChaos(chaos() + value);
        }
    }

    void printChaos(StringBuilder &str) const {
        printRouted(str, Routing::Target::Chaos);
        str("%d%%", chaos());
    }

    // density

    int density() const { return _density.get(isRouted(Routing::Target::Density)); }
    void setDensity(int density, bool routed = false) {
        _density.set(clamp(density, 0, 100), routed);
    }

    void editDensity(int value, bool shift) {
        if (!isRouted(Routing::Target::Density)) {
            setDensity(density() + value);
        }
    }

    void printDensity(StringBuilder &str) const {
        printRouted(str, Routing::Target::Density);
        str("%d%%", density());
    }

    // scaleFilter

    uint32_t scaleFilter() const { return _scaleFilter; }
    void setScaleFilter(uint32_t filter) {
        _scaleFilter = filter;
    }

    bool scaleFilterEnabled(int degree) const {
        if (degree < 0 || degree >= 32) return true;
        return (_scaleFilter >> degree) & 1;
    }

    void toggleScaleFilter(int degree) {
        if (degree < 0 || degree >= 32) return;
        _scaleFilter ^= (uint32_t(1) << degree);
    }

    void resetScaleFilter() {
        _scaleFilter = 0xFFFFFFFF;
    }

    // octave

    int octave() const { return _octave.get(isRouted(Routing::Target::Octave)); }
    void setOctave(int octave, bool routed = false) {
        _octave.set(clamp(octave, -10, 10), routed);
    }

    void editOctave(int value, bool shift) {
        if (!isRouted(Routing::Target::Octave)) {
            setOctave(octave() + value);
        }
    }

    void printOctave(StringBuilder &str) const {
        printRouted(str, Routing::Target::Octave);
        str("%+d", octave());
    }

    //----------------------------------------
    // Routing
    //----------------------------------------

    inline bool isRouted(Routing::Target target) const { return Routing::isRouted(target, _trackIndex); }
    inline void printRouted(StringBuilder &str, Routing::Target target) const { Routing::printRouted(str, target, _trackIndex); }
    void writeRouted(Routing::Target target, int intValue, float floatValue);

    //----------------------------------------
    // Methods
    //----------------------------------------

    ShiftRegisterSequence() { clear(); }

    void clear();

    void write(VersionedSerializedWriter &writer) const;
    void read(VersionedSerializedReader &reader);

private:
    static void randomizeNewBits(uint64_t &seed, int oldLength, int newLength) {
        Random rng(seed ^ uint64_t(oldLength) * 2654435761u);
        for (int i = oldLength; i < newLength; ++i) {
            if (rng.nextRange(2)) {
                seed |= (uint64_t(1) << i);
            } else {
                seed &= ~(uint64_t(1) << i);
            }
        }
    }

    void setTrackIndex(int trackIndex) { _trackIndex = trackIndex; }

    int8_t _trackIndex = -1;
    Routable<int8_t> _scale;
    Routable<int8_t> _rootNote;
    Routable<uint16_t> _divisor;
    uint8_t _resetMeasure;
    uint8_t _noteRegLength;
    uint8_t _gateRegLength;
    uint8_t _noteValueBits;
    uint8_t _gateValueBits;
    uint64_t _noteRegSeed;
    uint64_t _gateRegSeed;
    Routable<uint8_t> _chaos;
    Routable<uint8_t> _density;
    uint32_t _scaleFilter;
    Routable<int8_t> _octave;

    friend class ShiftRegisterTrack;
};
