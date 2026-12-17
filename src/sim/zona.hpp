#pragma once
#include "core/config.hpp"
#include "core/math.hpp"
#include "core/rng.hpp"
#include <vector>

namespace iz {

struct ZonePhase {
    float waitSeconds;
    float shrinkSeconds;
    float radiusStart;
    float radiusEnd;
    float dps;
};

class Zone {
public:
    void init(const MatchConfig& cfg, Rng& rng);
    void update(float dt, Rng& rng);

    bool contains(const Vec2& p) const;
    Vec2 center() const { return curCenter_; }
    float radius() const { return curRadius_; }
    float dps() const { return curDps_; }
    bool finished() const { return phaseIndex_ >= (int)phases_.size(); }
    int phaseIndex() const { return phaseIndex_; }
    bool shrinking() const { return shrinking_; }

private:
    std::vector<ZonePhase> phases_;
    int phaseIndex_ = 0;
    float phaseTime_ = 0.f;
    bool shrinking_ = false;
    Vec2 curCenter_{ 0.f, 0.f }, nextCenter_{ 0.f, 0.f }, startCenter_{ 0.f, 0.f };
    float curRadius_ = 0.f, startRadius_ = 0.f, endRadius_ = 0.f;
    float curDps_ = 0.f;
};

} // namespace iz
