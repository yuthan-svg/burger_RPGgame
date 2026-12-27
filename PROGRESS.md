# PROGRESS — Журнал прогресу та рішень

## Поточний стан
- **Завершено:** Усі Задачі 1–7 (повна грабельна версія: C++20 ООП-ядро + `Campaign`/`Encounter`/`SaveManager` + `pybind11` + ретро-піксельний Python `pygame-ce` інтерфейс із картою 6 боїв, крадіжкою здібностей, збереженням та режимом Дуель 1v1).
- **Наступний крок:** Фінальне тестування балансу, за бажанням додавання власних PNG у `data/sprites/` та підготовка звіту до захисту курсової.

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
7. **Фіксований час раунду та змінні слова ультимейта:** тривалість раунду фіксована (`ROUND_TIME = 5.0f`); у `Ability` додано прапорець `hasDynamicWord()`, і на початку кожного ходу `Battle::startPlayerTurn()` генерує нове складне слово з `WordBank` (`Hard`) для ультимативних здібностей.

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

### [Задача 3 — Завершено] ШІ (`AIStrategy`), `WordBank`, клас `Battle` та консольний тест
- **Додано [AIStrategy.h](file:///d:/cursova/backend/include/AIStrategy.h), [AIStrategy.cpp](file:///d:/cursova/backend/src/AIStrategy.cpp), [SimpleAI.h](file:///d:/cursova/backend/include/SimpleAI.h), [SimpleAI.cpp](file:///d:/cursova/backend/src/SimpleAI.cpp), [BossAI.h](file:///d:/cursova/backend/include/BossAI.h), [BossAI.cpp](file:///d:/cursova/backend/src/BossAI.cpp):**
  - Реалізовано патерн Strategy для ШІ: спільні методи `getUsableAbilityIds()` і `findBasicAttackId()` (`BASIC_ATTACK_ID = 1`) винесено в базовий `AIStrategy`.
  - `SimpleAI` (моб): 15% провал друку, 70%/30% вибір базової/спец-здібності, щит 20% на 10% блоку.
  - `BossAI` (бос): лікується при HP <= 40%, 20% базова атака для економії стаміни, пріоритетно накладає відсутні ефекти, інакше найсильніша атака; щит 35% на 25% блоку.
- **Додано [defense_words.txt](file:///d:/cursova/data/defense_words.txt), [WordBank.h](file:///d:/cursova/backend/include/WordBank.h), [WordBank.cpp](file:///d:/cursova/backend/src/WordBank.cpp):**
  - 45 слів захисту на 3 рівні складності (`Easy`, `Medium`, `Hard`), запасний вбудований список, розрахунок таймера `getTimeLimitForWord()` і точності `calculateDefenseRatio()`.
- **Оновлено [Ability.h](file:///d:/cursova/backend/include/Ability.h), [AttackAbility.h](file:///d:/cursova/backend/include/AttackAbility.h), [AttackAbility.cpp](file:///d:/cursova/backend/src/AttackAbility.cpp), [HealthAbility.h](file:///d:/cursova/backend/include/HealthAbility.h), [HealthAbility.cpp](file:///d:/cursova/backend/src/HealthAbility.cpp):**
  - Додано параметр за замовчуванням `float damageReduction = 0.0f` у `Ability::use()` для відсоткового щита.
- **Реалізовано [Battle.h](file:///d:/cursova/backend/include/Battle.h), [Battle.cpp](file:///d:/cursova/backend/src/Battle.cpp) та [main.cpp](file:///d:/cursova/backend/src/main.cpp):**
  - Повний покроковий цикл (`startPlayerTurn`, `executePlayerAbility`, `prepareEnemyTurn`, `resolveEnemyTurn`) без `std::cout` усередині `Battle` (повертає структури `DefensePrompt` і `TurnResult` для UI).
  - У `main.cpp` створено грабельний консольний бій 1v1 з вибором суперника (Моб або Бос) та реальним таймером через `std::chrono::steady_clock`.
- **До чого це призвело:** C++ ядро бою повністю готове й грабельне в консолі; можна переходити до `CMake + pybind11` (Задача 4) та Python UI (Задача 5).

### [Задача 4 — Завершено] Збірка `CMake` + біндінги `pybind11` (`rpg_core.pyd`)
- **Оновлено [Battle.h](file:///d:/cursova/backend/include/Battle.h) і [Battle.cpp](file:///d:/cursova/backend/src/Battle.cpp):**
  - Додано `skipFailedPlayerTurn()` для ситуації, коли 5-секундний таймер раунду вийшов без жодного введеного слова.
- **Додано [bindings.cpp](file:///d:/cursova/backend/src/bindings.cpp):**
  - Експортовано в модуль `rpg_core`: `EffectType`, `WordDifficulty`, `BattleState`, `EffectInfo`, `ActiveEffectInfo`, `CharacterConfig`, `DefensePrompt`, `TurnResult`, `Ability`, `AbilityDatabase`, `Character`, `WordBank`, `Battle` та фабричну функцію `create_battle(...)`.
- **Додано [CMakeLists.txt](file:///d:/cursova/CMakeLists.txt), [build_and_test.bat](file:///d:/cursova/build_and_test.bat) та [test_binding.py](file:///d:/cursova/frontend/test_binding.py):**
  - Зібрано 64-бітний модуль `frontend/rpg_core.cp315-win_amd64.pyd` (Visual Studio 18 2026 x64, Python 3.15.3, pybind11 3.1.0) та `rpg_console.exe`.
  - Тест `test_binding.py` успішно підтвердив роботу зв'язки: передачу слів раунду (включно з динамічною ультою), накладання `BurnEffect` та відсотковий захист 75%.
- **До чого це призвело:** місток C++ <-> Python повністю працює; проєкт готовий до створення 2D-інтерфейсу на `pygame-ce` (Задача 5 — Бета / MVP).

### [Задача 5 — Завершено] Бета фронтенду на Python (`pygame-ce`) — Екран бою 1v1
- **Додано [ui_draw.py](file:///d:/cursova/frontend/ui_draw.py):**
  - Стилізована палітра, смужки HP/Stamina/Timer, бейджі активних ефектів, посимвольна підсвітка введених літер та завантаження PNG-спрайтів персонажів із `data/sprites/`.
- **Додано [main.py](file:///d:/cursova/frontend/main.py):**
  - Повноцінне десктопне вікно `1120x680` (60 FPS) на `pygame-ce`, підключене до C++ `rpg_core`.
  - Екран вибору суперника (Моб або Бос), спільний 5-секундний таймер раунду, 5 карток здібностей зі словами зверху (ульта `mega smash` щораунду змінює слово!), миттєвий друк без натискання цифр `1–5` + `Backspace`, екран відсоткового захисту на ході бота з живим підрахунком `%` блоку, тряска при ударі, спливаючі цифри шкоди/лікування, лог бою та екран перемоги/поразки.
- **До чого це призвело:** досягнуто **Бета-версію (MVP)** — повноцінна грабельна десктопна гра на C++ + Python. Далі розширюємо гру через ООП-нащадки (сюжет, інгредієнти, 3 боси, Дуель 1v1).

### [Розширення босів, ефектів і 4-рівневої системи слів — Завершено]
- **4-рівнева система слів ([defense_words.txt](file:///d:/cursova/data/defense_words.txt), [WordBank.h](file:///d:/cursova/backend/include/WordBank.h), [WordBank.cpp](file:///d:/cursova/backend/src/WordBank.cpp)):**
  - Слова розбито на `Level1` (базова атака), `Level2` (2-га здібність, хіл, захист), `Level3` (ультимативні), `Level4` (найважчі — для дебафу Хот-дога).
  - На початку бою кожна здібність отримує фіксоване слово свого рівня на весь бій (без зміни щораунду, крім спец-ульт босів).
- **Нові ефекти-нащадки `Effect` ([RegenEffect.h](file:///d:/cursova/backend/include/RegenEffect.h), [StunEffect.h](file:///d:/cursova/backend/include/StunEffect.h), [BleedEffect.h](file:///d:/cursova/backend/include/BleedEffect.h)):**
  - `RegenEffect` — лікує 10 HP за раунд (`isHarmful() == false`).
  - `StunEffect` — змушує пропустити 1 хід (`Character::isStunned()`).
  - `BleedEffect` — періодична шкода + ослаблення (`weakness`).
- **Нові здібності-нащадки `Ability` ([VampireAbility.h](file:///d:/cursova/backend/include/VampireAbility.h), [CleanseHealAbility.h](file:///d:/cursova/backend/include/CleanseHealAbility.h)) та повний ростер в [AbilityDatabase.cpp](file:///d:/cursova/backend/src/AbilityDatabase.cpp):**
  - Моб `Minion Fries`: `Basic Attack` + `Freeburn` (50% шанс `Burn` на 1 хід через `EffectInfo::chancePercent`).
  - Бос 1 `Burger Boss`: `Basic Attack` + `Grease Spit` (`Burn` 2х) + `Juicy Regen` (`Regen` 3x10) + ульта `Patty Smash` (`Stun` 1х).
  - Бос 2 `Hot-Dog Boss`: `Basic Attack` + `Grill Flame` (`Burn` 2х) + `Ketchup Heal` + ульта `Sausage Skewer` (`VampireAbility` 50% + `Bleed` 2х + слова гравця на +1 рівень важчі на 1 раунд).
  - Бос 3 `Sushi Duo` (спрощено до єдиного парного боса 1v1 без ламання дуельного рушія): `Basic Attack` + `Wasabi Strike` (`Poison` 3х) + `Helper Roll` (`CleanseHealAbility`: хіл + зменшення негативних ефектів на 1 хід + щит помічника +35% на наступний удар) + ульта `Twin Tempest` (`Stun` 1х + `Poison` 2х + зміна слів місцями на раунд після стану).
- **Оновлено `Battle`, `BossAI`, `bindings.cpp`, `CMakeLists.txt`, `BurgerRPG.vcxproj` та `frontend/`:** усі 4 суперники доступні для вибору й тестування у вікні `pygame-ce`.
- **Додано кулдаун ультимативних здібностей (`ULTIMATE_COOLDOWN = 2`):** усі ульти (`Level3`) і у гравця, і у босів можна застосовувати раз на 2 ходи (`Character::abilityCooldowns`, перевірка всередині `canUse()`, відображення `COOLDOWN: 1t` на картці в UI).
- **Додано довідник [CHARACTERS_GUIDE.txt](file:///d:/cursova/CHARACTERS_GUIDE.txt) та двокроковий вибір бійця (`За кого грати` -> `Проти кого грати`) у [main.py](file:///d:/cursova/frontend/main.py):** тепер можна грати за будь-кого з 4 бійців (`Hero Sandwich`, `Burger`, `Hot-Dog`, `Sushi Duo`) проти будь-кого з 4 суперників (`Minion Fries`, `Burger Boss`, `Hot-Dog Boss`, `Sushi Duo`); якщо гравець ультою Хот-дога або Суші ускладнює/міняє слова боту, бот має 35% шанс збитися при друці на наступному ході.

### [Задачі 6 і 7 — Завершено] Карта проходження (6 боїв + крадіжка здібностей), `SaveManager` та піксельний UI
- **Реалізовано [Encounter.h](file:///d:/cursova/backend/include/Encounter.h), [Encounter.cpp](file:///d:/cursova/backend/src/Encounter.cpp), [SaveManager.h](file:///d:/cursova/backend/include/SaveManager.h), [SaveManager.cpp](file:///d:/cursova/backend/src/SaveManager.cpp), [Campaign.h](file:///d:/cursova/backend/include/Campaign.h), [Campaign.cpp](file:///d:/cursova/backend/src/Campaign.cpp):**
  - Драбинка з 6 етапів: `Fries I -> Burger Boss -> Fries II -> Hot-Dog Boss -> Fries III -> Sushi Duo`.
  - Перемога над мобом підвищує рівень (`+Max HP`, `+Base DMG`), перемога над босом автоматично краде його фірмову здібність (`Patty Smash`, `Grill Flame`, `Wasabi Strike`) у слоти героя (до 5 здібностей).
  - Прогрес автоматично зберігається у `data/save.txt` і завантажується при запуску гри.
- **Оновлено [CMakeLists.txt](file:///d:/cursova/CMakeLists.txt) та [bindings.cpp](file:///d:/cursova/backend/src/bindings.cpp):** `Encounter` та `Campaign` підключено до Python.
- **Перероблено візуал на піксель-арт у [ui_draw.py](file:///d:/cursova/frontend/ui_draw.py) та [main.py](file:///d:/cursova/frontend/main.py):**
  - Вертикальне головне меню (`Campaign`, `New Campaign`, `Free Duel 1v1`, `Quit Game`) з керуванням мишкою або стрілками.
  - Екран карти проходження з 6 вузлами, піксельними фігурками ворогів і панеллю прокачки героя.
  - Завантаження готових PNG-спрайтів персонажів із папки `data/sprites/` ([README_SPRITES.txt](file:///d:/cursova/data/sprites/README_SPRITES.txt)).

### [Баланс та візуальні правки — Завершено]
- **Темно-зелена піксельна тема UI** у [ui_draw.py](file:///d:/cursova/frontend/ui_draw.py) та [main.py](file:///d:/cursova/frontend/main.py).
- **Ослаблення вкрадених здібностей босів (патерн Prototype — `Ability::cloneWeakened`)**: при передачі здібності боса герою (`Campaign::transferWeakenedBossAbility` + `AbilityDatabase::getWeakenedAbilityId`) її `power` зменшується до `65%`, а тривалість ефектів `> 1` скорочується на 1 хід.
- **Ультимативна здібність завжди остання:** і в `Character::learnAbility()`, і в `Campaign` застосовано `std::stable_partition`, який завжди тримає ультимативну здібність (`Level3`) в останньому слоті.
- **Баланс боїв:** регенерацію стаміни всіх персонажів зменшено вдвічі (`8..13` замість `15..25`), а босів посилено (`Burger Boss`: 165 HP / 12 DMG, `Hot-Dog Boss`: 190 HP / 14 DMG, `Sushi Duo`: 220 HP / 15 DMG).
- **Ульта `Sushi Duo` (приховування половини слова) та чистий заголовок меню:** замість обміну слів ульта Суші на раунд після стану ховає другу половину кожного слова на картках (`"mint"` -> `"mi"`), щоб гравець дописував слово по пам'яті; прибрано підзаголовок `C++ OOP CORE + PYTHON PIXEL EDITION` із головного меню.
- **Клас `Ingredient` та 4 візуальні стадії Бутерброда ([Ingredient.h](file:///d:/cursova/backend/include/Ingredient.h), [Campaign.cpp](file:///d:/cursova/backend/src/Campaign.cpp)):** після перемоги над кожним босом герой отримує його інгредієнт (`Beef Patty`, `Spicy Sausage`, `Wasabi Roll`), який дає бонус до статів, відкриває ослаблену здібність цього боса та змінює PNG-спрайт героя (`sandwich.png` -> `sandwich_1.png` -> `sandwich_2.png` -> `sandwich_3.png`) на карті, у меню та в бою.
