#include "ShiftRegisterTrack.h"

void ShiftRegisterTrack::writeRouted(Routing::Target target, int intValue, float floatValue) {
    switch (target) {
    case Routing::Target::SlideTime:
        setSlideTime(intValue, true);
        break;
    default:
        break;
    }
}

void ShiftRegisterTrack::clear() {
    setSlideTime(0);

    for (auto &sequence : _sequences) {
        sequence.clear();
    }
}

void ShiftRegisterTrack::write(VersionedSerializedWriter &writer) const {
    writer.write(_slideTime.base);
    writeArray(writer, _sequences);
}

void ShiftRegisterTrack::read(VersionedSerializedReader &reader) {
    reader.read(_slideTime.base);
    readArray(reader, _sequences);
}
