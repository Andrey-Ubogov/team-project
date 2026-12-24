# Курсовой проект: «Симулятор умного дома»

**Дисциплина:** Программирование (ООП, 3 семестр)  
**Учебное заведение:** ФГБОУ ВО «АлтГТУ им. И. И. Ползунова», ФИТ, кафедра программной инженерии  
**Студент:** Тухватуллин И. Ф., группа ПИ-51  
**Преподаватель:** доцент, к.ф.-м.н. Троицкий В. С.  
**Обозначение документа:** КП 09.03.04.100.000 ПЗ  

## Описание проекта

Полноценный объектно-ориентированный **Симулятор умного дома**, выполненный в **двух эквивалентных реализациях** на языках **C++20** и **C# (.NET 8)** (требование на оценку «отлично»).

Модель полностью соответствует отчёту по предметной области (Задание 2) и UML-диаграммам (Задание 3):
- Двухуровневая полиморфная иерархия устройств: `BaseDevice` -> `Sensor` (`TemperatureSensor`, `MotionSensor`), `Actuator` (`Heater`, `SmartLamp`), `PassiveDisplay`.
- Все 3 ключевых сценария использования:
  1. **Сценарий 1 (UC-1):** Автоматическое поддержание климата в комнате (`+18°C -> +22°C`).
  2. **Сценарий 2 (UC-2 расш. 2a):** Отказ датчика / потеря связи, автоприостановка зависимых сценариев, предупреждение пользователю.
  3. **Сценарий 3 (UC-2 расш. 3a):** Резкая утечка тепла (`+22°C -> +12°C`), переход в «Аварийный» режим, включение обогревателя на максимум, возврат в «Штатный» режим.
- Все 7 правил и ограничений предметной области (проверяются инвариантами и специализированными исключениями `DeviceOfflineException`, `InvalidParameterException`, `PowerLimitExceededException`, `PlacementConflictException`).
- Все навыки ЛР 1–7: инкапсуляция, наследование, полиморфизм, `Clone()` (Prototype), интерфейсы (`IControllable`, `ISecurityPolicy`), динамическая проверка типов (`dynamic_cast` / `is`), паттерн Strategy, перегрузка методов и операторов (`EnergyCost`), шаблоны/обобщения с ограничениями (`DeviceGroup<T>`), контейнеры STL/`.NET` (`vector`/`List`, `array`, `list`/`LinkedList`, `map`/`SortedDictionary`, `span`/`ReadOnlySpan`), алгоритмы и ленивые представления (`std::ranges`/`std::views` и LINQ), `std::variant` + `std::visit` / `abstract record` + `switch`, лямбды и `std::function`/`Func`.

## Структура проекта

```text
SmartHome_CourseProject/
├── cpp/                         # Реализация на C++20 (CMake + MSVC)
│   ├── src/                     # Исходные файлы (.hpp / .cpp)
│   ├── CMakeLists.txt
│   ├── build_msvc.bat
│   └── run.bat
├── csharp/
│   └── SmartHomeSimulator/      # Реализация на C# (.NET 8)
│       ├── *.cs
│       ├── SmartHomeSimulator.csproj
│       ├── SmartHomeSimulator.sln
│       ├── build_roslyn.ps1
│       └── run.bat
└── docs/
    ├── diagrams/                # UML-диаграммы (draw.io + PNG/SVG)
    ├── screenshots/             # Скриншоты работы обеих версий
    ├── Отчет_КП_Симулятор_умного_дома_Тухватуллин.docx
    └── Отчет_КП_Симулятор_умного_дома_Тухватуллин.pdf
```

## Сборка и запуск

### 1. Версия на C++20

**MSVC (Visual Studio 2022):**
```bat
cd cpp
build_msvc.bat
smart_home_cpp.exe
```
Для автоматической комплексной демонстрации всех сценариев и правил:
```bat
smart_home_cpp.exe --demo
```

**CMake (MSVC / GCC / Clang):**
```bash
cd cpp
cmake -B build
cmake --build build
./build/smart_home_cpp
```

### 2. Версия на C# (.NET 8)

**Через .NET SDK:**
```bash
cd csharp/SmartHomeSimulator
dotnet run
# или авто-демонстрация:
dotnet run -- --demo
```

**Через Roslyn `csc.exe` + .NET 8 Runtime (если .NET SDK не установлен):**
```powershell
cd csharp/SmartHomeSimulator
powershell -ExecutionPolicy Bypass -File .\build_roslyn.ps1
dotnet SmartHomeSimulator.dll
# или авто-демонстрация:
dotnet SmartHomeSimulator.dll --demo
```
