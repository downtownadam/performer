#pragma once

#include "Config.h"

#include "RoutableListModel.h"

#include "model/ShiftRegisterTrack.h"

class ShiftRegisterTrackListModel : public RoutableListModel {
public:
    enum Item {
        SlideTime,
        Last
    };

    void setTrack(ShiftRegisterTrack &track) {
        _track = &track;
    }

    virtual int rows() const override {
        return _track ? Last : 0;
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
        case SlideTime:
            return Routing::Target::SlideTime;
        default:
            return Routing::Target::None;
        }
    }

private:
    static const char *itemName(Item item) {
        switch (item) {
        case SlideTime:     return "Slide Time";
        case Last:          break;
        }
        return nullptr;
    }

    void formatName(Item item, StringBuilder &str) const {
        str(itemName(item));
    }

    void formatValue(Item item, StringBuilder &str) const {
        switch (item) {
        case SlideTime:     _track->printSlideTime(str); break;
        case Last:          break;
        }
    }

    void editValue(Item item, int value, bool shift) {
        switch (item) {
        case SlideTime:     _track->editSlideTime(value, shift); break;
        case Last:          break;
        }
    }

    ShiftRegisterTrack *_track = nullptr;
};
