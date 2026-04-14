#include "ShiftRegisterEditPage.h"

#include "Pages.h"

#include "ui/LedPainter.h"
#include "ui/painters/WindowPainter.h"

#include "model/Scale.h"

#include "os/os.h"

#include "core/utils/StringBuilder.h"

enum class ContextAction {
    Init,
    Copy,
    Paste,
    Duplicate,
    Last
};

static const ContextMenuModel::Item contextMenuItems[] = {
    { "INIT" },
    { "COPY" },
    { "PASTE" },
    { "DUPL" },
};

static const char *functionNames[] = { "REG", "LEN", "DENS", "CHAOS", "FILT" };

static const char *lengthsSubLayerNames[] = { "Note Len", "Note Bits", "Gate Len", "Gate Bits" };

ShiftRegisterEditPage::ShiftRegisterEditPage(PageManager &manager, PageContext &context) :
    BasePage(manager, context)
{}

void ShiftRegisterEditPage::enter() {
    _layer = Layer::Register;
    _lengthsSubLayer = LengthsSubLayer::NoteRegLength;
}

void ShiftRegisterEditPage::exit() {
}

void ShiftRegisterEditPage::draw(Canvas &canvas) {
    WindowPainter::clear(canvas);
    WindowPainter::drawHeader(canvas, _model, _engine, "STEPS");

    // draw active function name
    switch (_layer) {
    case Layer::Lengths:
        WindowPainter::drawActiveFunction(canvas, lengthsSubLayerNames[int(_lengthsSubLayer)]);
        break;
    default:
        WindowPainter::drawActiveFunction(canvas, functionNames[int(_layer)]);
        break;
    }

    WindowPainter::drawFooter(canvas, functionNames, pageKeyState(), activeFunctionKey());

    canvas.setBlendMode(BlendMode::Set);

    const auto &sequence = _project.selectedShiftRegisterSequence();
    const auto &trackEngine = _engine.selectedTrackEngine();

    // get live register state from engine if this is the active sequence
    uint64_t noteReg = sequence.noteRegSeed();
    uint64_t gateReg = sequence.gateRegSeed();
    if (trackEngine.trackMode() == Track::TrackMode::ShiftRegister) {
        const auto &srEngine = trackEngine.as<ShiftRegisterTrackEngine>();
        if (srEngine.isActiveSequence(sequence)) {
            noteReg = srEngine.noteRegister();
            gateReg = srEngine.gateRegister();
        }
    }

    const int noteLen = sequence.noteRegLength();
    const int gateLen = sequence.gateRegLength();

    switch (_layer) {
    case Layer::Register:
    case Layer::Chaos:
    case Layer::Density:
    {
        // draw both registers
        drawRegister(canvas, 0, 13, Width, noteReg, noteLen, "NOTE", sequence.noteValueBits());
        drawRegister(canvas, 0, 28, Width, gateReg, gateLen, "GATE", sequence.gateValueBits());

        // status line
        canvas.setColor(0xf);
        FixedStringBuilder<64> str;
        str("C=%d%% D=%d%% n=%d/%d g=%d/%d Oct:%+d",
            sequence.chaos(), sequence.density(),
            noteLen, sequence.noteValueBits(),
            gateLen, sequence.gateValueBits(),
            sequence.octave());
        canvas.drawText(2, 50, str);
        break;
    }
    case Layer::Lengths:
    {
        // draw both registers
        drawRegister(canvas, 0, 13, Width, noteReg, noteLen, "NOTE", sequence.noteValueBits());
        drawRegister(canvas, 0, 28, Width, gateReg, gateLen, "GATE", sequence.gateValueBits());

        // status line showing current sub-parameter value
        canvas.setColor(0xf);
        FixedStringBuilder<64> str;
        switch (_lengthsSubLayer) {
        case LengthsSubLayer::NoteRegLength:
            str("Note Reg Length: %d", noteLen);
            break;
        case LengthsSubLayer::NoteValueBits:
            str("Note Value Bits: %d", sequence.noteValueBits());
            break;
        case LengthsSubLayer::GateRegLength:
            str("Gate Reg Length: %d", gateLen);
            break;
        case LengthsSubLayer::GateValueBits:
            str("Gate Value Bits: %d", sequence.gateValueBits());
            break;
        case LengthsSubLayer::Last:
            break;
        }
        canvas.drawText(2, 50, str);
        break;
    }
    case Layer::Filter:
    {
        const auto &scale = sequence.selectedScale(_project.scale());
        int rootNote = sequence.selectedRootNote(_project.rootNote());
        int notesPerOctave = scale.notesPerOctave();
        int maxShow = std::min(notesPerOctave, 16);
        int cellWidth = Width / maxShow;
        int blockWidth = std::max(cellWidth - 4, 2);

        for (int i = 0; i < maxShow; ++i) {
            int x = i * cellWidth;
            bool enabled = sequence.scaleFilterEnabled(i);

            // note name above the block
            FixedStringBuilder<8> str;
            scale.noteName(str, i, rootNote, Scale::Short1);
            canvas.setColor(enabled ? 0xf : 0x5);
            canvas.drawText(x + (cellWidth - canvas.textWidth(str) + 1) / 2, 18, str);

            // block: filled = enabled, hollow = disabled
            if (enabled) {
                canvas.setColor(0xf);
                canvas.fillRect(x + 2, 28, blockWidth, 12);
            } else {
                canvas.setColor(0x5);
                canvas.drawRect(x + 2, 28, blockWidth, 12);
            }
        }

        // status line
        canvas.setColor(0xf);
        FixedStringBuilder<48> statusStr;
        statusStr("Root:");
        if (rootNote >= 0) {
            Types::printNote(statusStr, rootNote);
        } else {
            statusStr("Def");
        }
        statusStr("  Scale:%s", Scale::name(sequence.scale() < 0 ? _project.scale() : sequence.scale()));
        canvas.drawText(2, 50, statusStr);
        break;
    }
    }
}

void ShiftRegisterEditPage::drawRegister(Canvas &canvas, int x, int y, int w, uint64_t reg, int length, const char *label, int valueBits) {
    // draw label (offset down to align with middle of blocks)
    canvas.setColor(0xf);
    canvas.drawText(x + 1, y + 2, label);

    int labelWidth = 30;
    int regX = x + labelWidth;
    int regW = w - labelWidth - 2;

    // each bit gets a narrow rectangle
    int bitWidth = std::max(1, regW / length);
    int totalWidth = bitWidth * length;
    int startX = regX + (regW - totalWidth) / 2;

    // the top valueBits are the leftmost on display (MSB first)
    int activeStart = 0;
    int activeEnd = std::min(valueBits, length);

    for (int i = 0; i < length; ++i) {
        // MSB on the left
        int bitIndex = length - 1 - i;
        bool bitSet = (reg >> bitIndex) & 1;
        bool isActive = (i >= activeStart && i < activeEnd);

        int bx = startX + i * bitWidth;

        if (bitSet) {
            canvas.setColor(0xf);
            canvas.fillRect(bx, y, bitWidth - 1, 12);
        } else {
            canvas.setColor(0x7);
            canvas.drawRect(bx, y, bitWidth - 1, 12);
        }

        // underline indicator for bits used in value calculation
        if (isActive) {
            canvas.setColor(0xf);
            canvas.hline(bx, y + 13, bitWidth - 1);
        }
    }
}

void ShiftRegisterEditPage::updateLeds(Leds &leds) {
    const auto &sequence = _project.selectedShiftRegisterSequence();
    const auto &trackEngine = _engine.selectedTrackEngine();

    uint64_t noteReg = sequence.noteRegSeed();
    uint64_t gateReg = sequence.gateRegSeed();
    if (trackEngine.trackMode() == Track::TrackMode::ShiftRegister) {
        const auto &srEngine = trackEngine.as<ShiftRegisterTrackEngine>();
        if (srEngine.isActiveSequence(sequence)) {
            noteReg = srEngine.noteRegister();
            gateReg = srEngine.gateRegister();
        }
    }

    switch (_layer) {
    case Layer::Register:
    case Layer::Lengths:
    case Layer::Chaos:
    {
        // show note register bits on S-keys (lower 16 bits)
        int noteLen = sequence.noteRegLength();
        for (int i = 0; i < 16; ++i) {
            int bitIndex = std::min(noteLen - 1, 15) - i;
            bool bitSet = (bitIndex >= 0 && bitIndex < noteLen) ? ((noteReg >> bitIndex) & 1) : false;
            leds.set(MatrixMap::fromStep(i), false, bitSet);
        }
        break;
    }
    case Layer::Density:
    {
        // show gate register bits on S-keys
        int gateLen = sequence.gateRegLength();
        for (int i = 0; i < 16; ++i) {
            int bitIndex = std::min(gateLen - 1, 15) - i;
            bool bitSet = (bitIndex >= 0 && bitIndex < gateLen) ? ((gateReg >> bitIndex) & 1) : false;
            leds.set(MatrixMap::fromStep(i), false, bitSet);
        }
        break;
    }
    case Layer::Filter:
    {
        // show scale filter on S-keys
        const auto &scale = sequence.selectedScale(_project.scale());
        int notesPerOctave = scale.notesPerOctave();
        for (int i = 0; i < 16; ++i) {
            if (i < notesPerOctave) {
                bool enabled = sequence.scaleFilterEnabled(i);
                leds.set(MatrixMap::fromStep(i), false, enabled);
            } else {
                leds.set(MatrixMap::fromStep(i), false, false);
            }
        }
        break;
    }
    }
}

void ShiftRegisterEditPage::keyDown(KeyEvent &event) {
    event.consume();
}

void ShiftRegisterEditPage::keyUp(KeyEvent &event) {
    event.consume();
}

void ShiftRegisterEditPage::keyPress(KeyPressEvent &event) {
    const auto &key = event.key();

    if (key.isContextMenu()) {
        contextShow();
        event.consume();
        return;
    }

    if (key.pageModifier()) {
        return;
    }

    if (key.isFunction()) {
        switchLayer(key.function(), key.shiftModifier());
        event.consume();
        return;
    }

    if (key.isStep()) {
        int stepIndex = key.step();

        if (_layer == Layer::Filter) {
            auto &sequence = _project.selectedShiftRegisterSequence();
            const auto &scale = sequence.selectedScale(_project.scale());
            int notesPerOctave = scale.notesPerOctave();
            if (stepIndex < notesPerOctave) {
                sequence.toggleScaleFilter(stepIndex);
            }
            event.consume();
            return;
        }
    }
}

void ShiftRegisterEditPage::encoder(EncoderEvent &event) {
    auto &sequence = _project.selectedShiftRegisterSequence();

    switch (_layer) {
    case Layer::Register:
        // rotate note register seed (shift+encoder for gate)
        if (event.pressed()) {
            sequence.setGateRegSeed(sequence.gateRegSeed() + event.value());
        } else {
            sequence.setNoteRegSeed(sequence.noteRegSeed() + event.value());
        }
        break;
    case Layer::Lengths:
        switch (_lengthsSubLayer) {
        case LengthsSubLayer::NoteRegLength:
            sequence.editNoteRegLength(event.value(), event.pressed());
            break;
        case LengthsSubLayer::NoteValueBits:
            sequence.editNoteValueBits(event.value(), event.pressed());
            break;
        case LengthsSubLayer::GateRegLength:
            sequence.editGateRegLength(event.value(), event.pressed());
            break;
        case LengthsSubLayer::GateValueBits:
            sequence.editGateValueBits(event.value(), event.pressed());
            break;
        case LengthsSubLayer::Last:
            break;
        }
        break;
    case Layer::Density:
        sequence.editDensity(event.value(), event.pressed());
        break;
    case Layer::Chaos:
        sequence.editChaos(event.value(), event.pressed());
        break;
    case Layer::Filter:
        // encoder adjusts octave on filter page
        sequence.editOctave(event.value(), event.pressed());
        break;
    }
}

void ShiftRegisterEditPage::switchLayer(int functionKey, bool shift) {
    Layer newLayer = Layer(functionKey);

    if (newLayer == Layer::Lengths && _layer == Layer::Lengths) {
        // cycle through sub-layers
        _lengthsSubLayer = LengthsSubLayer((int(_lengthsSubLayer) + 1) % int(LengthsSubLayer::Last));
    } else {
        _layer = newLayer;
        if (newLayer == Layer::Lengths) {
            _lengthsSubLayer = LengthsSubLayer::NoteRegLength;
        }
    }
}

int ShiftRegisterEditPage::activeFunctionKey() {
    return int(_layer);
}

void ShiftRegisterEditPage::contextShow() {
    showContextMenu(ContextMenu(
        contextMenuItems,
        int(ContextAction::Last),
        [&] (int index) { contextAction(index); },
        [&] (int index) { return contextActionEnabled(index); }
    ));
}

void ShiftRegisterEditPage::contextAction(int index) {
    switch (ContextAction(index)) {
    case ContextAction::Init:
        initSequence();
        break;
    case ContextAction::Copy:
        copySequence();
        break;
    case ContextAction::Paste:
        pasteSequence();
        break;
    case ContextAction::Duplicate:
        duplicateSequence();
        break;
    case ContextAction::Last:
        break;
    }
}

bool ShiftRegisterEditPage::contextActionEnabled(int index) const {
    switch (ContextAction(index)) {
    case ContextAction::Paste:
        return _model.clipBoard().canPasteShiftRegisterSequence();
    default:
        return true;
    }
}

void ShiftRegisterEditPage::initSequence() {
    _project.selectedShiftRegisterSequence().clear();
    showMessage("SEQUENCE INITIALIZED");
}

void ShiftRegisterEditPage::copySequence() {
    _model.clipBoard().copyShiftRegisterSequence(_project.selectedShiftRegisterSequence());
    showMessage("SEQUENCE COPIED");
}

void ShiftRegisterEditPage::pasteSequence() {
    _model.clipBoard().pasteShiftRegisterSequence(_project.selectedShiftRegisterSequence());
    showMessage("SEQUENCE PASTED");
}

void ShiftRegisterEditPage::duplicateSequence() {
    if (_project.selectedTrack().duplicatePattern(_project.selectedPatternIndex())) {
        showMessage("SEQUENCE DUPLICATED");
    }
}
