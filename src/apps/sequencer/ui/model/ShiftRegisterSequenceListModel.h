#pragma once

#include "Config.h"

#include "RoutableListModel.h"

#include "model/ShiftRegisterSequence.h"

class ShiftRegisterSequenceListModel : public RoutableListModel {
public:
    enum Item {
        Divisor,
        ResetMeasure,
        Scale,
        RootNote,
        Octave,
        Last
    };

    ShiftRegisterSequenceListModel()
    {}

    void setSequence(ShiftRegisterSequence *sequence) {
        _sequence = sequence;
    }

    virtual int rows() const override {
        return _sequence ? Last : 0;
    }

    virtual int columns() const override {
        return 2;
    }

    virtual void cell(int row, int column, StringBuilder &str) const override {
        if (column == 0) {
            formatName(Item(row), str);
        } else if (column == 1) {
            formatValue(Item(row), str);
        }
    }

    virtual void edit(int row, int column, int value, bool shift) override {
        if (column == 1) {
            editValue(Item(row), value, shift);
        }
    }

    virtual Routing::Target routingTarget(int row) const override {
        switch (Item(row)) {
        case Divisor:
            return Routing::Target::Divisor;
        case Scale:
            return Routing::Target::Scale;
        case RootNote:
            return Routing::Target::RootNote;
        case Octave:
            return Routing::Target::Octave;
        default:
            return Routing::Target::None;
        }
    }

private:
    static const char *itemName(Item item) {
        switch (item) {
        case Divisor:           return "Divisor";
        case ResetMeasure:      return "Reset Measure";
        case Scale:             return "Scale";
        case RootNote:          return "Root Note";
        case Octave:            return "Octave";
        case Last:              break;
        }
        return nullptr;
    }

    void formatName(Item item, StringBuilder &str) const {
        str(itemName(item));
    }

    void formatValue(Item item, StringBuilder &str) const {
        switch (item) {
        case Divisor:           _sequence->printDivisor(str); break;
        case ResetMeasure:      _sequence->printResetMeasure(str); break;
        case Scale:             _sequence->printScale(str); break;
        case RootNote:          _sequence->printRootNote(str); break;
        case Octave:            _sequence->printOctave(str); break;
        case Last:              break;
        }
    }

    void editValue(Item item, int value, bool shift) {
        switch (item) {
        case Divisor:           _sequence->editDivisor(value, shift); break;
        case ResetMeasure:      _sequence->editResetMeasure(value, shift); break;
        case Scale:             _sequence->editScale(value, shift); break;
        case RootNote:          _sequence->editRootNote(value, shift); break;
        case Octave:            _sequence->editOctave(value, shift); break;
        case Last:              break;
        }
    }

    ShiftRegisterSequence *_sequence = nullptr;
};
