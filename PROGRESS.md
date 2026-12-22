# PROGRESS — Журнал прогресу та рішень

## Поточний стан
- **Завершено:** Аудит архітектури + Задача 1 (покрокові ефекти) + Задача 2 (`EffectFactory`, `Ability`, `Character`, `AbilityDatabase`).
- **Наступна задача:** Задача 3 (`AIStrategy`, `WordBank`, `Battle` + консольний тест у `main.cpp`).

---

## Прийняті архітектурні рішення
1. **Покрокова модель часу:** відмовились від реалтайм-тіків (`float dt`, `tickInterval`) в ефектах на користь покрокових ходів (`int remaining`). Таймер у секундах використовується лише для фази друку слова.
2. **Механіка друку:**
   - Атака/здібність — гравець друкує назву здібності, помилки стираються через `Backspace`, результат **бінарний** (встиг або промах).
   - Захист — під час атаки бота гравець друкує складне слово зі списку `data/defense_words.txt`, захист рахується **у відсотках** від точності/повноти вводу.
3. **Масштабування ефектів:** поле `power` в `Effect` тепер означає **рівень ефекту** (`>= 1`), а конкретні характеристики (`damage`, `weakness` тощо) обчислюються в перевизначеному методі `dependenceOnPower()`.
4. **Інгредієнти:** окремий клас `Ingredient` (як спорядження/зброя для `HeroBurger`), що дає бонуси до статів, відкриває здібність боса і відповідає за візуальний шар.
5. **Стек інтеграції та UI:** `CMake + pybind11` (C++ -> Python) + `pygame-ce` (десктопний фронтенд).
6. **Базова атака без стаміни:** звичайна атака (`id = 1`, `"attack"`) коштує `0` стаміни, щоб ні гравець, ні бот не застрягали в пропусках ходу; `BossAI` також із шансом `20%` робить базову атаку для економії стаміни та варіативності.

---

## Історія змін по задачах

### [Старт] Аудит наявної кодової бази
- Проаналізовано початкові класи в `backend/` (`Ability`, `AttackAbility`, `HealthAbility`, `AbilityDatabase`, `Effect`, `PoisonEffect`, `Character`, порожні `Battle`, `SaveManager`, `main.cpp`).
- Виявлено слабкі місця: конфлікт реалтайм-ефектів із покроковим боєм, відсутність типу ефекту в `EffectInfo`, ігнорування `baseDamage` в `AttackAbility`, відсутність `Battle` та зв'язки з Python.
- **Результат:** сформовано `SPEC.md`, `PLAN.md` та покрокову стратегію виходу на Бету (MVP).

### [Задача 1 — Завершено] Покрокові ефекти (`Effect`, `PoisonEffect`, `BurnEffect`)
- **Змінено [Effect.h](file:///d:/cursova/backend/include/Effect.h) і [Effect.cpp](file:///d:/cursova/backend/src/Effect.cpp):**
  - Прибрано `tickInterval`, `accumulated`, `float dt`; `remaining` переведено на `int` (ходи).
  - Додано `enum class EffectType { Poison, Burn }`, чисто віртуальні `onTurnStart()`, `dependenceOnPower()`, `getType()`, а також `setPower()` і виправлено `refresh()` (присвоєння `remaining = std::max(...)`).
  - Видалено циклічний `#include "Character.h"` із `Effect.h` (залишено forward declaration `class Character;`).
- **Змінено [PoisonEffect.h](file:///d:/cursova/backend/include/PoisonEffect.h) і [PoisonEffect.cpp](file:///d:/cursova/backend/src/PoisonEffect.cpp):**
  - Додано поля `damage` і `weakness` (з геттерами), які перераховуються в `dependenceOnPower()` залежно від `power`.
  - Збережено правило, що отрута не опускає HP нижче 1.
- **Додано [BurnEffect.h](file:///d:/cursova/backend/include/BurnEffect.h) і [BurnEffect.cpp](file:///d:/cursova/backend/src/BurnEffect.cpp):**
  - Додано поле `damage` (перераховується в `dependenceOnPower()`), прибрано обмеження на 1 HP (горіння може добити ціль).
- **До чого це призвело:** ієрархія ефектів повністю готова до покрокового бою, поліморфного масштабування та підключення до `EffectFactory` і `Character` у Задачі 2.

### [Задача 2 — Завершено] Зв'язка `EffectFactory` -> `Ability` -> `Character`
- **Додано [EffectFactory.h](file:///d:/cursova/backend/include/EffectFactory.h) і [EffectFactory.cpp](file:///d:/cursova/backend/src/EffectFactory.cpp):**
  - Реалізовано патерн Factory Method (`EffectFactory::create(const EffectInfo&)`), який створює `PoisonEffect` або `BurnEffect` за `EffectType`.
- **Змінено [Ability.h](file:///d:/cursova/backend/include/Ability.h), [Ability.cpp](file:///d:/cursova/backend/src/Ability.cpp), [AttackAbility.h](file:///d:/cursova/backend/include/AttackAbility.h), [AttackAbility.cpp](file:///d:/cursova/backend/src/AttackAbility.cpp), [HealthAbility.h](file:///d:/cursova/backend/include/HealthAbility.h), [HealthAbility.cpp](file:///d:/cursova/backend/src/HealthAbility.cpp):**
  - Оновлено `EffectInfo` (`EffectType type`, `int power`, `int duration`), додано `timeLimit` у `Ability` та захищений метод `applyEffectsTo(Character& target)`.
  - Метод `use()` зроблено `const`, щоб його можна було викликати на `const Ability&` з `AbilityDatabase::getById()`.
  - В `AttackAbility::use()` підключено `user.getBaseDamage()`, `user.getDamageMultiplier()` (врахування `weakness` отрути) та накладання ефектів на ціль; в `HealthAbility::use()` — лікування та накладання ефектів на себе.
- **Змінено [Character.h](file:///d:/cursova/backend/include/Character.h) і [Character.cpp](file:///d:/cursova/backend/src/Character.cpp):**
  - Додано `virtual ~Character()`, `getDamageMultiplier()` (через `dynamic_cast<const PoisonEffect*>`), `getActiveEffects()`.
  - Реалізовано `addEffect()` без дублікатів (оновлює тривалість і бере сильніший `power`) та `startTurn()` (тікає активні ефекти й видаляє завершені через `erase-remove_if`).
- **Змінено [AbilityDatabase.h](file:///d:/cursova/backend/include/AbilityDatabase.h) і [AbilityDatabase.cpp](file:///d:/cursova/backend/src/AbilityDatabase.cpp):**
  - Додано захист від повторного виклику `init()` та 4 стартові здібності (`attack`, `hot sauce`, `wasabi`, `quick bite`).
- **До чого це призвело:** здібності, фабрика ефектів і персонаж працюють як єдина система; усе готово для написання класу `Battle` та ШІ в Задачі 3.
