#include "EffectFactory.h"
#include "PoisonEffect.h"
#include "BurnEffect.h"
#include "RegenEffect.h"
#include "StunEffect.h"
#include "BleedEffect.h"
#include <stdexcept>

std::unique_ptr<Effect> EffectFactory::create(const EffectInfo& info) {
    switch (info.type) {
    case EffectType::Poison:
        return std::make_unique<PoisonEffect>(info.power, info.duration);
    case EffectType::Burn:
        return std::make_unique<BurnEffect>(info.power, info.duration);
    case EffectType::Regen:
        return std::make_unique<RegenEffect>(info.power, info.duration);
    case EffectType::Stun:
        return std::make_unique<StunEffect>(info.power, info.duration);
    case EffectType::Bleed:
        return std::make_unique<BleedEffect>(info.power, info.duration);
    default:
        throw std::invalid_argument("EffectFactory: unknown EffectType");
    }
}
