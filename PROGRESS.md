# PROGRESS — Журнал прогресу та рішень

## Поточний стан
- **Завершено:** Аудит архітектури + Задача 1 (покрокові ефекти та масштабування через `power`).
- **Наступна задача:** Задача 2 (`EffectInfo`, `EffectFactory`, `Ability`, `Character`, `AbilityDatabase`).

---

## Прийняті архітектурні рішення
1. **Покрокова модель часу:** відмовились від реалтайм-тіків (`float dt`, `tickInterval`) в ефектах на користь покрокових ходів (`int remaining`). Таймер у секундах використовується лише для фази друку слова.
2. **Механіка друку:**
   - Атака/здібність — гравець друкує назву здібності, помилки стираються через `Backspace`, результат **бінарний** (встиг або промах).
   - Захист — під час атаки бота гравець друкує складне слово зі списку `data/defense_words.txt`, захист рахується **у відсотках** від точності/повноти вводу.
3. **Масштабування ефектів:** поле `power` в `Effect` тепер означає **рівень ефекту** (`>= 1`), а конкретні характеристики (`damage`, `weakness` тощо) обчислюються в перевизначеному методі `dependenceOnPower()`.
4. **Інгредієнти:** окремий клас `Ingredient` (як спорядження/зброя для `HeroBurger`), що дає бонуси до статів, відкриває здібність боса і відповідає за візуальний шар.
5. **Стек інтеграції та UI:** `CMake + pybind11` (C++ -> Python) + `pygame-ce` (десктопний фронтенд).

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
