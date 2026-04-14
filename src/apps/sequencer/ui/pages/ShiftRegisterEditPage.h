#pragma once

#include "BasePage.h"

#include "ui/model/ShiftRegisterSequenceListModel.h"

class ShiftRegisterEditPage : public BasePage {
public:
    ShiftRegisterEditPage(PageManager &manager, PageContext &context);

    virtual void enter() override;
    virtual void exit() override;

    virtual void draw(Canvas &canvas) override;
    virtual void updateLeds(Leds &leds) override;

    virtual void keyDown(KeyEvent &event) override;
    virtual void keyUp(KeyEvent &event) override;
    virtual void keyPress(KeyPressEvent &event) override;
    virtual void encoder(EncoderEvent &event) override;

private:
    enum class Layer {
        Register    = 0,
        Lengths     = 1,
        Density     = 2,
        Chaos       = 3,
        Filter      = 4,
    };

    // sub-items cycled by repeated F1 press
    enum class LengthsSubLayer {
        NoteRegLength,
        NoteValueBits,
        GateRegLength,
        GateValueBits,
        Last
    };

    Layer _layer = Layer::Register;
    LengthsSubLayer _lengthsSubLayer = LengthsSubLayer::NoteRegLength;

    void switchLayer(int functionKey, bool shift);
    int activeFunctionKey();

    void drawRegister(Canvas &canvas, int x, int y, int w, uint64_t reg, int length, const char *label, int valueBits = 0);

    void contextShow();
    void contextAction(int index);
    bool contextActionEnabled(int index) const;

    void initSequence();
    void copySequence();
    void pasteSequence();
    void duplicateSequence();

    ShiftRegisterSequenceListModel _listModel;
};
