#pragma once

#include "TrackEngine.h"
#include "SortedQueue.h"
#include "Groove.h"

class ShiftRegisterTrackEngine : public TrackEngine {
public:
    ShiftRegisterTrackEngine(Engine &engine, const Model &model, Track &track, const TrackEngine *linkedTrackEngine) :
        TrackEngine(engine, model, track, linkedTrackEngine),
        _shiftRegisterTrack(track.shiftRegisterTrack())
    {
        reset();
    }

    virtual Track::TrackMode trackMode() const override { return Track::TrackMode::ShiftRegister; }

    virtual void reset() override;
    virtual void restart() override;
    virtual TickResult tick(uint32_t tick) override;
    virtual void update(float dt) override;

    virtual void changePattern() override;

    virtual const TrackLinkData *linkData() const override { return &_linkData; }

    virtual bool activity() const override { return _activity; }
    virtual bool gateOutput(int index) const override { return _gateOutput; }
    virtual float cvOutput(int index) const override { return _cvOutput; }

    const ShiftRegisterSequence &sequence() const { return *_sequence; }
    bool isActiveSequence(const ShiftRegisterSequence &sequence) const { return &sequence == _sequence; }

    uint64_t noteRegister() const { return _noteRegister; }
    uint64_t gateRegister() const { return _gateRegister; }
    int currentStep() const { return _stepCount; }

private:
    void triggerStep(uint32_t tick, uint32_t divisor);
    void shiftRegister(uint64_t &reg, int length);
    float computeNoteCV() const;
    bool computeGate() const;

    ShiftRegisterTrack &_shiftRegisterTrack;

    TrackLinkData _linkData;

    ShiftRegisterSequence *_sequence = nullptr;

    uint32_t _freeRelativeTick;
    int _stepCount;

    uint64_t _noteRegister;
    uint64_t _gateRegister;

    bool _activity;
    bool _gateOutput;
    float _cvOutput;
    float _cvOutputTarget;
    bool _slideActive;

    struct Gate {
        uint32_t tick;
        bool gate;
    };

    struct GateCompare {
        bool operator()(const Gate &a, const Gate &b) {
            return a.tick < b.tick;
        }
    };

    SortedQueue<Gate, 16, GateCompare> _gateQueue;

    struct Cv {
        uint32_t tick;
        float cv;
    };

    struct CvCompare {
        bool operator()(const Cv &a, const Cv &b) {
            return a.tick < b.tick;
        }
    };

    SortedQueue<Cv, 16, CvCompare> _cvQueue;

};
