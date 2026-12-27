#pragma once
#include <string>

// Окремий клас інгредієнта боса (як спорядження, що додається до Бутерброда і дає здібність)
class Ingredient {
private:
    std::string name;
    int grantedAbilityId;
    int bonusHp;
    int bonusDamage;

public:
    Ingredient(std::string name = "", int grantedAbilityId = -1, int bonusHp = 0, int bonusDamage = 0);

    bool isValid() const;
    const std::string& getName() const;
    int getGrantedAbilityId() const;
    int getBonusHp() const;
    int getBonusDamage() const;
};
