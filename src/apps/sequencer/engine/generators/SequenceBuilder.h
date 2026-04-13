#pragma once

#include "model/NoteSequence.h"
#include "model/CurveSequence.h"

class SequenceBuilder {
public:
    virtual void revert() = 0;

    // original sequence

    virtual int originalLength() const = 0;
    virtual float originalValue(int index) const = 0;

    // edit sequence

    virtual int length() const = 0;
    virtual void setLength(int length) = 0;

    virtual float value(int index) const = 0;
    virtual void setValue(int index, float value) = 0;

    virtual void clearSteps() = 0;
    virtual void copyStep(int fromIndex, int toIndex) = 0;

    virtual void clearLayer() = 0;

    // Direct step property access for multi-layer generators (e.g. TB-303)
    virtual void setGate(int index, bool gate) {}
    virtual void setSlide(int index, bool slide) {}
    virtual void setNote(int index, int note) {}
    virtual void setStepLength(int index, int length) {}
    virtual void setGateProbability(int index, int prob) {}
    virtual void setCondition(int index, int condition) {}

    // Curve step property access for CV modulation generators
    virtual void setShape(int index, int shape) {}
    virtual void setShapeVariation(int index, int shape) {}
    virtual void setShapeVariationProbability(int index, int prob) {}
    virtual void setMin(int index, int min) {}
    virtual void setMax(int index, int max) {}
    virtual void setCurveGate(int index, int gate) {}

    // Scale info for scale-aware generators
    virtual int notesPerOctave() const { return 12; }

    // Builder type detection
    virtual bool isCurveBuilder() const { return false; }
};

template<typename T>
class SequenceBuilderImpl : public SequenceBuilder {
public:
    SequenceBuilderImpl(T &sequence, typename T::Layer layer) :
        _edit(sequence),
        _original(sequence),
        _layer(layer),
        _range(T::layerRange(layer)),
        _default(T::layerDefaultValue(layer))
    {}

    void revert() override {
        _edit = _original;
    }

    int originalLength() const override {
        return _original.lastStep() - _original.firstStep() + 1;
    }

    float originalValue(int index) const override {
        int layerValue = _original.step(_original.firstStep() + index).layerValue(_layer);
        return float(layerValue - _range.min) / (_range.max - _range.min);
    }

    int length() const override {
        return _edit.lastStep() - _edit.firstStep() + 1;
    }

    void setLength(int length) override {
        _edit.setFirstStep(0);
        _edit.setLastStep(length - 1);
    }

    float value(int index) const override {
        int layerValue = _edit.step(_edit.firstStep() + index).layerValue(_layer);
        return float(layerValue - _range.min) / (_range.max - _range.min);
    }

    void setValue(int index, float value) override {
        int layerValue = std::round(value * (_range.max - _range.min) + _range.min);
        _edit.step(_edit.firstStep() + index).setLayerValue(_layer, layerValue);
    }

    void clearSteps() override {
        _edit.clearSteps();
    }

    void copyStep(int fromIndex, int toIndex) override {
        _edit.step(_edit.firstStep() + toIndex) = _original.step(_original.firstStep() + fromIndex);
    }

    void clearLayer() override {
        for (auto &step : _edit.steps()) {
            step.setLayerValue(_layer, _default);
        }
    }

protected:
    T &_edit;
    T _original;
    typename T::Layer _layer;
    Types::LayerRange _range;
    int _default;;
};

class NoteSequenceBuilder : public SequenceBuilderImpl<NoteSequence> {
public:
    using SequenceBuilderImpl<NoteSequence>::SequenceBuilderImpl;

    void setGate(int index, bool gate) override {
        _edit.step(_edit.firstStep() + index).setGate(gate);
    }

    void setSlide(int index, bool slide) override {
        _edit.step(_edit.firstStep() + index).setSlide(slide);
    }

    void setNote(int index, int note) override {
        _edit.step(_edit.firstStep() + index).setNote(note);
    }

    void setStepLength(int index, int length) override {
        _edit.step(_edit.firstStep() + index).setLength(length);
    }

    void setGateProbability(int index, int prob) override {
        _edit.step(_edit.firstStep() + index).setGateProbability(prob);
    }

    void setCondition(int index, int condition) override {
        _edit.step(_edit.firstStep() + index).setCondition(Types::Condition(condition));
    }

    int notesPerOctave() const override {
        int scaleIndex = _edit.scale();
        if (scaleIndex >= 0) {
            return Scale::get(scaleIndex).notesPerOctave();
        }
        return 12; // default chromatic
    }
};

class CurveSequenceBuilder : public SequenceBuilderImpl<CurveSequence> {
public:
    using SequenceBuilderImpl<CurveSequence>::SequenceBuilderImpl;

    bool isCurveBuilder() const override { return true; }

    void setShape(int index, int shape) override {
        _edit.step(_edit.firstStep() + index).setShape(shape);
    }

    void setShapeVariation(int index, int shape) override {
        _edit.step(_edit.firstStep() + index).setShapeVariation(shape);
    }

    void setShapeVariationProbability(int index, int prob) override {
        _edit.step(_edit.firstStep() + index).setShapeVariationProbability(prob);
    }

    void setMin(int index, int min) override {
        _edit.step(_edit.firstStep() + index).setMin(min);
    }

    void setMax(int index, int max) override {
        _edit.step(_edit.firstStep() + index).setMax(max);
    }

    void setCurveGate(int index, int gate) override {
        _edit.step(_edit.firstStep() + index).setGate(gate);
    }
};
