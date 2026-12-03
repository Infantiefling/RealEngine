# Пользовательские C++-скрипты RealEngine

Скрипт работает в копии сцены во время Play. Каждый объект получает отдельный экземпляр класса. Поля класса подходят для таймеров, счётчиков и направления движения. Изменяемые глобальные и статические переменные C++ общие для экземпляров и остаются в процессе после Stop.

## Первый скрипт — вращение объекта

Пример `Spin` поворачивает объект на 90 градусов в секунду во время Play. Пути и команды ниже указаны относительно корня проекта RealEngine.

**1. Объявите класс.** Создайте файл `examples/platformer/scripts/Spin.h`.

```cpp
#pragma once
#include "scripting/Script.h"

namespace real
{
    class Spin final : public Script
    {
        void OnUpdate(float deltaTime) override;
    };
}
```

**2. Реализуйте поведение.** Рядом создайте `examples/platformer/scripts/Spin.cpp`. Движок вызывает `OnUpdate` один раз за кадр и передаёт время в секундах.

```cpp
#include "Spin.h"

namespace real
{
    void Spin::OnUpdate(float deltaTime)
    {
        auto& ctx = Context();
        if (auto* transform = ctx.GetComponent<TransformComponent>(ctx.Self()))
            transform->rotation += 90.0f * deltaTime;
    }
}
```

**3. Зарегистрируйте класс.** В начале `examples/platformer/scripts/RegisterPlatformer.cpp` добавьте `#include "Spin.h"`. Внутри существующей функции `RegisterPlatformerScripts(ScriptRegistry& registry)` добавьте строку рядом с другими регистрациями.

```cpp
registry.Register<Spin>("Spin");
```

Имя в кавычках появится в Inspector и будет записано в JSON сцены. Используйте уникальное непустое имя. Фабрика создаёт экземпляры через конструктор без аргументов.

**4. Подключите исходник к сборке.** В корневом `CMakeLists.txt` сразу после существующего объявления `add_library(platformer_scripts ...)` добавьте строку

```cmake
target_sources(platformer_scripts PRIVATE examples/platformer/scripts/Spin.cpp)
```

**5. Пересоберите и запустите редактор.** Закройте запущенный RealEngine. В PowerShell из корня проекта выполните команды по порядку, переходя к следующей после успешного завершения предыдущей.

```powershell
cmake -S . -B build
cmake --build build --config Debug --target RealEngine
.\build\Debug\RealEngine.exe
```

**6. Назначьте скрипт и проверьте результат.** В режиме Edit выберите в Hierarchy объект со спрайтом. В Inspector нажмите **Add Script**, если компонента ещё нет. В **Script Name** выберите **Spin**, включите **Enabled** и сохраните сцену. Нажмите **Play** и снова выберите объект. Значение **Rotation (degrees)** в Inspector должно меняться. После **Stop** объект вернётся к исходному углу.

Выбор **None** снимает назначение. JSON хранит `scriptName` и `enabled`. Если класс не зарегистрирован, сохранённое имя остаётся в сцене, а Inspector показывает предупреждение. Сообщения и ошибки выполнения доступны в Console.

## Время и жизненный цикл

1. Play копирует редактируемую сцену, создаёт физику, затем вызывает `OnStart()` активных назначений в порядке ID.
2. На кадр игровой сессии вызывается `OnUpdate(float deltaTime)` с длительностью кадра в секундах. Затем обрабатываются запросы удаления.
3. Для каждого шага существующего накопителя вызывается `OnFixedUpdate(float fixedDeltaTime)`, обрабатываются удаления, выполняется физический шаг 1/60 с и доставляются только события этого шага. После всей пачки событий выполняются удаления. Адаптивные подшаги решателя скрыты от скриптов.
4. После последнего шага обрабатывается первый запрос смены или перезапуска уровня за кадр. Затем редактор рисует результат. При нуле физических шагов кадровый обработчик и запрос смены сцены всё равно работают.
5. Перед каждой фазой пользовательских обработчиков система сверяет назначения. Выключение компонента, деактивация сущности, снятие или смена назначения завершает экземпляр через `OnDestroy()`. Повторное включение создаёт новый экземпляр с новым `OnStart()`. Учитывается собственный флаг активности объекта согласно модели Scene. Новые назначения запускаются при следующей сверке. Изменения, целиком отменённые между сверками, система не наблюдает.
6. При Stop или смене уровня сначала завершаются экземпляры, затем уничтожаются физика и runtime-сцена. Запросы переходов и удаления из завершающейся сессии отбрасываются. При обработанном C++-исключении Console получает класс, ID, обработчик и причину. Этот экземпляр пропускает следующие обновления и события. При снятии назначения ему предоставляется завершающий вызов. В конструкторах и деструкторах класса не выполняйте игровую логику. Используйте OnStart и OnDestroy.

## Объекты, компоненты и графика

`Context()` возвращает `ScriptContext&`. Аргумент `id` в методах контекста имеет тип `EntityId`. Для своего объекта передавайте `Self()`.

| Операция | Интерфейс |
| --- | --- |
| Идентификатор и поиск | `Self()`, `Entity* Find(EntityId) const`; `Objects()` возвращает `const Scene&` с `FindEntity`, `FindByName`, `FindByTag`, `GetEntities`, `GetParent`, `GetChildren`, `GetWorldTransform`. Поиски по имени/тегу дают вектор ID. |
| Имя, тег, активность | У найденного Entity доступны `GetName/SetName`, `GetTag/SetTag`, `IsActive/SetActive`. Проверяйте результат Find на nullptr. |
| Создание и удаление | `EntityId Create(std::string name = "Empty Entity")`, `void Destroy(EntityId)`. Создание немедленное. Удаление ставит всю ветвь в очередь. Оба участника текущей пачки контактов могут прочитать данные до удаления. |
| Иерархия | `bool SetParent(EntityId child, EntityId parent)`, `bool RemoveParent(EntityId child)`. Смена родителя сохраняет локальное преобразование. |
| Компоненты | `bool HasComponent<T>(EntityId) const`, `T* GetComponent<T>(EntityId) const`, `T* AddComponent<T>(EntityId)`, `bool RemoveComponent<T>(EntityId)`. Отсутствие объекта/компонента даёт nullptr или false. Add возвращает существующий или новый компонент. Изменения компонентов немедленные. Transform обязателен. |
| Преобразование | В Transform доступны `position` (локальная), `rotation` (градусы), `scale`. `std::optional<Vector2> WorldPosition(EntityId) const`, `bool SetWorldPosition(EntityId, Vector2)`, `bool Move(EntityId, Vector2 worldDelta)`. Два последних могут вернуть false при вырожденной матрице родителя. |
| Спрайт | Через `GetComponent<SpriteRendererComponent>` меняются `tint`, `tint.a` (0–255), `texturePath` (UTF-8 относительно assets), `visible`, `layer`, `flipX`, `flipY`. Загрузкой и кешем занимается существующий ResourceManager. |
| Сцена и журнал | `void RestartScene()`, `void LoadScene(std::filesystem::path)`, `void Log(std::string)`. Путь к сцене задаётся относительно assets, например `"scenes/ScriptLab.scene.json"`. После успешного перехода Restart восстанавливает загруженный уровень. При ошибке текущая симуляция продолжается. Stop всегда возвращает исходную сцену редактора. |

Храните ID между вызовами и заново ищите объект или компонент перед использованием. Указатель на компонент теряет силу сразу после RemoveComponent, на сущность — после удаления ветви. Не удерживайте указатели, ссылки, контекст или ID для доступа к следующей сессии. Выход из контакта после удаления может содержать ID уже отсутствующего объекта.

## Физика и контакты

`bool SetVelocity(EntityId, Vector2)`, `std::optional<Vector2> GetVelocity(EntityId) const`, `bool AddForce(EntityId, Vector2)`, `bool AddImpulse(EntityId, Vector2)`, `bool IsGrounded(EntityId) const`, `bool SetGravityScale(EntityId, float)` работают с физикой runtime-сцены. +Y направлен вниз. Скорость измеряется в мировых единицах в секунду. Сила накапливается до ближайшего физического шага, импульс меняет скорость сразу с учётом массы. Параметры тела и коллайдера доступны через RigidbodyComponent и BoxColliderComponent.

Все шесть обработчиков принимают `const ScriptContact&`: `OnCollisionEnter`, `OnCollisionStay`, `OnCollisionExit`, `OnTriggerEnter`, `OnTriggerStay`, `OnTriggerExit`. Поле `other` содержит ID второго участника. Нормаль `normal` направлена от получателя к другому телу. Для триггеров она нулевая.

```cpp
#include "scripting/Script.h"

namespace real
{
    class SpawnMarker final : public Script
    {
        void OnTriggerEnter(const ScriptContact& contact) override
        {
            auto& ctx = Context();
            auto* other = ctx.Find(contact.other);
            if (!other || other->GetTag() != "Player") return;
            auto marker = ctx.Create("Marker");
            if (auto position = ctx.WorldPosition(ctx.Self()))
                ctx.SetWorldPosition(marker, *position);
            ctx.AddComponent<SpriteRendererComponent>(marker)->tint = GOLD;
            ctx.Destroy(ctx.Self());
        }
    };
}
```

## Ввод и техническая сцена

`Controls()` возвращает `const Input&`. Методы `IsKeyDown/Pressed/Released(int)` и `IsMouseButtonDown/Pressed/Released(int)` принимают коды raylib. `Vector2 GetMousePosition() const` возвращает координаты относительно верхнего левого края изображения Game. Ввод снимается при отрисовке активного Game View для следующего обновления. Кнопки мыши учитываются внутри изображения. Потеря фокуса, скрытая вкладка, открытый popup или ввод текста сбрасывают игровой снимок и ожидающие однократные события. Симуляция продолжается.

В OnUpdate фронт нажатия виден в соответствующем кадровом снимке. В OnFixedUpdate нажатия и отпускания копятся до ближайшего фактического шага, доступны всем экземплярам и сбрасываются для последующего шага. Несколько одинаковых фронтов одной кнопки до шага объединяются. Обрабатывайте одно действие в выбранной фазе, чтобы не выполнить его и в кадровой, и в фиксированной логике.

Откройте **scenes/ScriptLab.scene.json**, нажмите Play и выберите Game. Клавиши A/D или стрелки влево и вправо перемещают игрока. Нажмите пробел или стрелку вверх, чтобы прыгнуть с опоры. Золотой предмет увеличивает счёт, красная зона перезапускает сцену, зелёный выход пишет сообщение в Console и открывает PhysicsLab в той же игровой сессии. Камера — дочерний объект игрока. Реализации PlayerController, EnemyPatrol, Collectible, DamageZone и LevelExit находятся в файле регистрации примеров.

Версия поддерживает один скомпилированный класс на объект. Изменение кода требует пересборки. Поля экземпляра живут в памяти, пользовательские параметры класса в JSON не сериализуются. Исключения C++ из обработчиков перехватываются; нативный код имеет обычные возможности и ограничения C++ процесса.
