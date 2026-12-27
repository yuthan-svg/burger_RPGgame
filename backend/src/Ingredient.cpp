#include "Ingredient.h"
#include <utility>

Ingredient::Ingredient(std::string name, int grantedAbilityId, int bonusHp, int bonusDamage)
    : name(std::move(name)),
      grantedAbilityId(grantedAbilityId),
      bonusHp(bonusHp),
      bonusDamage(bonusDamage) {}

bool Ingredient::isValid() const {
    return !name.empty() && grantedAbilityId != -1;
}

const std::string& Ingredient::getName() const { return name; }
int Ingredient::getGrantedAbilityId() const { return grantedAbilityId; }
int Ingredient::getBonusHp() const { return bonusHp; }
int Ingredient::getBonusDamage() const { return bonusDamage; }
