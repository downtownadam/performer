#include "ShiftRegisterSequence.h"

void ShiftRegisterSequence::writeRouted(Routing::Target target, int intValue, float floatValue) {
    switch (target) {
    case Routing::Target::Scale:
        setScale(intValue, true);
        break;
    case Routing::Target::RootNote:
        setRootNote(intValue, true);
        break;
    case Routing::Target::Divisor:
        setDivisor(intValue, true);
        break;
    case Routing::Target::Chaos:
        setChaos(intValue, true);
        break;
    case Routing::Target::Density:
        setDensity(intValue, true);
        break;
    case Routing::Target::Octave:
        setOctave(intValue, true);
        break;
    default:
        break;
    }
}

void ShiftRegisterSequence::clear() {
    setScale(-1);
    setRootNote(-1);
    setDivisor(12);
    setResetMeasure(0);
    setNoteRegLength(DefaultRegLength);
    setGateRegLength(DefaultRegLength);
    setNoteValueBits(DefaultValueBits);
    setGateValueBits(DefaultValueBits);
    // use track index to give each track a unique default seed
    uint32_t trackSeed = uint32_t(_trackIndex + 1) * 2654435761u;
    setNoteRegSeed(trackSeed);
    setGateRegSeed(trackSeed ^ 0x5A5A5A5A);
    setChaos(0);
    setDensity(50);
    resetScaleFilter();
    setOctave(0);
}

void ShiftRegisterSequence::write(VersionedSerializedWriter &writer) const {
    writer.write(_scale.base);
    writer.write(_rootNote.base);
    writer.write(_divisor.base);
    writer.write(_resetMeasure);
    writer.write(_noteRegLength);
    writer.write(_gateRegLength);
    writer.write(_noteValueBits);
    writer.write(_gateValueBits);
    writer.write(_noteRegSeed);
    writer.write(_gateRegSeed);
    writer.write(_chaos.base);
    writer.write(_density.base);
    writer.write(_scaleFilter);
    writer.write(_octave.base);
}

void ShiftRegisterSequence::read(VersionedSerializedReader &reader) {
    reader.read(_scale.base);
    reader.read(_rootNote.base);
    reader.read(_divisor.base);
    reader.read(_resetMeasure);
    reader.read(_noteRegLength);
    reader.read(_gateRegLength);
    reader.read(_noteValueBits);
    reader.read(_gateValueBits);
    reader.read(_noteRegSeed);
    reader.read(_gateRegSeed);
    reader.read(_chaos.base);
    reader.read(_density.base);
    reader.read(_scaleFilter);
    reader.read(_octave.base);
}
