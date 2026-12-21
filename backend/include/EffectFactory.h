#pragma once
#include <memory>
#include "Effect.h"
#include "Ability.h"

class EffectFactory {
public:
    static std::unique_ptr<Effect> create(const EffectInfo& info);
};
