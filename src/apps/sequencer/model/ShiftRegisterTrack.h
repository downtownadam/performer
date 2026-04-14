#pragma once

#include "Config.h"
#include "Types.h"
#include "ShiftRegisterSequence.h"
#include "Serialize.h"
#include "Routing.h"

class ShiftRegisterTrack {
public:
    //----------------------------------------
    // Types
    //----------------------------------------

    typedef std::array<ShiftRegisterSequence, CONFIG_PATTERN_COUNT + CONFIG_SNAPSHOT_COUNT> ShiftRegisterSequenceArray;

    //----------------------------------------
    // Properties
    //----------------------------------------

    // slideTime

    int slideTime() const { return _slideTime.get(isRouted(Routing::Target::SlideTime)); }
    void setSlideTime(int slideTime, bool routed = false) {
        _slideTime.set(clamp(slideTime, 0, 100), routed);
    }

    void editSlideTime(int value, bool shift) {
        if (!isRouted(Routing::Target::SlideTime)) {
            setSlideTime(ModelUtils::adjustedByStep(slideTime(), value, 5, !shift));
        }
    }

    void printSlideTime(StringBuilder &str) const {
        printRouted(str, Routing::Target::SlideTime);
        str("%d%%", slideTime());
    }

    // sequences

    const ShiftRegisterSequenceArray &sequences() const { return _sequences; }
          ShiftRegisterSequenceArray &sequences()       { return _sequences; }

    const ShiftRegisterSequence &sequence(int index) const { return _sequences[index]; }
          ShiftRegisterSequence &sequence(int index)       { return _sequences[index]; }

    //----------------------------------------
    // Routing
    //----------------------------------------

    inline bool isRouted(Routing::Target target) const { return Routing::isRouted(target, _trackIndex); }
    inline void printRouted(StringBuilder &str, Routing::Target target) const { Routing::printRouted(str, target, _trackIndex); }
    void writeRouted(Routing::Target target, int intValue, float floatValue);

    //----------------------------------------
    // Methods
    //----------------------------------------

    ShiftRegisterTrack() { clear(); }

    void clear();

    void write(VersionedSerializedWriter &writer) const;
    void read(VersionedSerializedReader &reader);

private:
    void setTrackIndex(int trackIndex) {
        _trackIndex = trackIndex;
        for (auto &sequence : _sequences) {
            sequence.setTrackIndex(trackIndex);
        }
    }

    int8_t _trackIndex = -1;
    Routable<uint8_t> _slideTime;

    ShiftRegisterSequenceArray _sequences;

    friend class Track;
};
