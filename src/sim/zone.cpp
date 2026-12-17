#include "sim/zone.hpp"
#include <algorithm>
#include <cmath>

namespace iz {

void Zone::init(const MatchConfig& cfg, Rng& rng) {
    (void)rng;
    phases_.clear();
    const float h = cfg.mapHalfExtent;
    // wait, shrink, radiusStart, radiusEnd, dps
    phases_.push_back({ 30.f, 120.f, h,          h * 0.60f, 0.5f });
    phases_.push_back({ 30.f,  90.f, h * 0.60f,  h * 0.35f, 1.5f });
    phases_.push_back({ 30.f,  70.f, h * 0.35f,  h * 0.20f, 3.0f });
    phases_.push_back({ 25.f,  50.f, h * 0.20f,  h * 0.10f, 6.0f });
    phases_.push_back({ 20.f,  30.f, h * 0.10f,  h * 0.04f, 9.0f });
    phases_.push_back({ 15.f,  20.f, h * 0.04f,  0.f,       13.f });

    phaseIndex_ = 0;
    phaseTime_ = 0.f;
    shrinking_ = false;
    curCenter_ = { 0.f, 0.f };
    startCenter_ = curCenter_;
    nextCenter_ = curCenter_;
    curRadius_ = h;
    startRadius_ = h;
    endRadius_ = h;
    curDps_ = phases_[0].dps;
}

void Zone::update(float dt, Rng& rng) {
    if (finished()) return;
    const ZonePhase& ph = phases_[(size_t)phaseIndex_];
    phaseTime_ += dt;

    if (!shrinking_) {
        curDps_ = ph.dps;
        if (phaseTime_ >= ph.waitSeconds) {
            shrinking_ = true;
            phaseTime_ = 0.f;
            startCenter_ = curCenter_;
            startRadius_ = curRadius_;
            endRadius_ = ph.radiusEnd;
            const float maxOffset = std::max(0.f, startRadius_ - endRadius_);
            const float ang = rng.range(0.f, 6.2831853f);
            const float off = rng.uniform01() * maxOffset;
            nextCenter_ = { curCenter_.x + std::cos(ang) * off, curCenter_.y + std::sin(ang) * off };
        }
        return;
    }

    float t = ph.shrinkSeconds > 0.f ? phaseTime_ / ph.shrinkSeconds : 1.f;
    if (t > 1.f) t = 1.f;
    curRadius_ = startRadius_ + (endRadius_ - startRadius_) * t;
    curCenter_ = { startCenter_.x + (nextCenter_.x - startCenter_.x) * t,
                   startCenter_.y + (nextCenter_.y - startCenter_.y) * t };

    if (t >= 1.f) {
        phaseIndex_++;
        phaseTime_ = 0.f;
        shrinking_ = false;
        curCenter_ = nextCenter_;
        curRadius_ = endRadius_;
        if (!finished()) curDps_ = phases_[(size_t)phaseIndex_].dps;
    }
}

bool Zone::contains(const Vec2& p) const {
    if (finished()) return false; // final circle has collapsed
    return distance(p, curCenter_) <= curRadius_;
}

} // namespace iz
