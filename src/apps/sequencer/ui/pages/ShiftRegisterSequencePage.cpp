#include "ShiftRegisterSequencePage.h"

#include "Pages.h"

#include "ui/LedPainter.h"
#include "ui/painters/WindowPainter.h"

#include "core/utils/StringBuilder.h"

enum class ContextAction {
    Init,
    Copy,
    Paste,
    Duplicate,
    Route,
    Last
};

static const ContextMenuModel::Item contextMenuItems[] = {
    { "INIT" },
    { "COPY" },
    { "PASTE" },
    { "DUPL" },
    { "ROUTE" },
};

ShiftRegisterSequencePage::ShiftRegisterSequencePage(PageManager &manager, PageContext &context) :
    ListPage(manager, context, _listModel)
{}

void ShiftRegisterSequencePage::enter() {
    _listModel.setSequence(&_project.selectedShiftRegisterSequence());
}

void ShiftRegisterSequencePage::exit() {
    _listModel.setSequence(nullptr);
}

void ShiftRegisterSequencePage::draw(Canvas &canvas) {
    WindowPainter::clear(canvas);
    WindowPainter::drawHeader(canvas, _model, _engine, "SEQUENCE");
    WindowPainter::drawActiveFunction(canvas, Track::trackModeName(_project.selectedTrack().trackMode()));
    WindowPainter::drawFooter(canvas);

    ListPage::draw(canvas);
}

void ShiftRegisterSequencePage::updateLeds(Leds &leds) {
    ListPage::updateLeds(leds);
}

void ShiftRegisterSequencePage::keyPress(KeyPressEvent &event) {
    const auto &key = event.key();

    if (key.isContextMenu()) {
        contextShow();
        event.consume();
        return;
    }

    if (key.pageModifier()) {
        return;
    }

    if (!event.consumed()) {
        ListPage::keyPress(event);
    }
}

void ShiftRegisterSequencePage::contextShow() {
    showContextMenu(ContextMenu(
        contextMenuItems,
        int(ContextAction::Last),
        [&] (int index) { contextAction(index); },
        [&] (int index) { return contextActionEnabled(index); }
    ));
}

void ShiftRegisterSequencePage::contextAction(int index) {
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
    case ContextAction::Route:
        initRoute();
        break;
    case ContextAction::Last:
        break;
    }
}

bool ShiftRegisterSequencePage::contextActionEnabled(int index) const {
    switch (ContextAction(index)) {
    case ContextAction::Paste:
        return _model.clipBoard().canPasteShiftRegisterSequence();
    case ContextAction::Route:
        return _listModel.routingTarget(selectedRow()) != Routing::Target::None;
    default:
        return true;
    }
}

void ShiftRegisterSequencePage::initSequence() {
    _project.selectedShiftRegisterSequence().clear();
    showMessage("SEQUENCE INITIALIZED");
}

void ShiftRegisterSequencePage::copySequence() {
    _model.clipBoard().copyShiftRegisterSequence(_project.selectedShiftRegisterSequence());
    showMessage("SEQUENCE COPIED");
}

void ShiftRegisterSequencePage::pasteSequence() {
    _model.clipBoard().pasteShiftRegisterSequence(_project.selectedShiftRegisterSequence());
    showMessage("SEQUENCE PASTED");
}

void ShiftRegisterSequencePage::duplicateSequence() {
    if (_project.selectedTrack().duplicatePattern(_project.selectedPatternIndex())) {
        showMessage("SEQUENCE DUPLICATED");
    }
}

void ShiftRegisterSequencePage::initRoute() {
    _manager.pages().top.editRoute(_listModel.routingTarget(selectedRow()), _project.selectedTrackIndex());
}
