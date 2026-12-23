#include "house.hpp"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <ranges>

namespace smarthome {

House::House(std::string_view name, double maxPowerLimitWatts, std::string_view hubName)
    : m_name(name)
    , m_maxPowerLimitWatts(maxPowerLimitWatts)
    , m_hub(std::make_unique<SmartHub>(hubName)) {
    if (m_name.empty()) {
        throw InvalidParameterException("название дома", "не может быть пустым.");
    }
    if (maxPowerLimitWatts < 500.0) {
        throw InvalidParameterException("лимит мощности дома", "должен быть не менее 500 Вт.");
    }
}

std::shared_ptr<Room> House::AddRoom(std::string_view roomName, double initialTargetTemp) {
    if (FindRoom(roomName) != nullptr) {
        throw InvalidParameterException("комната", "комната с таким именем уже существует.");
    }
    auto room = std::make_shared<Room>(roomName, initialTargetTemp);
    m_rooms.push_back(room);
    return room;
}

std::shared_ptr<User> House::AddUser(std::string_view userName, UserRole role) {
    auto user = std::make_shared<User>(userName, role);
    m_users.push_back(user);
    m_hub->SubscribeUser(user);
    return user;
}

std::shared_ptr<Room> House::FindRoom(std::string_view name) const noexcept {
    auto it = std::ranges::find_if(m_rooms, [name](const auto& r) {
        return r->GetName() == name;
    });
    return it != m_rooms.end() ? *it : nullptr;
}

double House::CalculateCurrentPower() const noexcept {
    double total = 0.0;
    for (const auto& room : m_rooms) {
        total += room->GetCurrentPower();
    }
    return total;
}

bool House::ConfigureClimate(User& user, Room& room, double targetTemp) {
    std::cout << "\n[UC-1] Пользователь '" << user.GetName() << "' (" << ToString(user.GetRole())
              << ") устанавливает климат в комнате '" << room.GetName()
              << "' на " << std::fixed << std::setprecision(1) << targetTemp << "°C.\n";

    // Шаг 2: валидация диапазона [+5°C; +35°C] (Правило 2)
    room.SetTargetTemperature(targetTemp);

    auto tempSensor = room.FindTemperatureSensor();
    auto heater = room.FindHeater();
    if (!tempSensor || !heater) {
        m_hub->SendNotification(
            "В комнате '" + std::string(room.GetName()) + "' отсутствует датчик температуры или обогреватель.",
            AlertLevel::Warning);
        return false;
    }

    // Расширение 3a: проверка работоспособности оборудования (Правило 1)
    if (!tempSensor->IsAvailableForWork() || !heater->IsAvailableForWork()) {
        m_hub->SendNotification(
            "Невозможно запустить обогрев в '" + std::string(room.GetName()) +
            "': датчик или обогреватель выключен/неисправен (Правило 1).",
            AlertLevel::Warning);
        return false;
    }

    double currentTemp = tempSensor->ReadMeasurement();
    std::cout << "  Текущая температура: " << currentTemp << "°C, целевая: " << targetTemp << "°C.\n";

    if (currentTemp >= targetTemp) {
        heater->Stop();
        std::cout << "  Нагрев не требуется. Обогреватель переведён в режим «Ожидание».\n";
        return true;
    }

    // Шаг 5: include «Проверить лимит энергопотребления» (Правило 7)
    double neededWatts = heater->CalculateAdditionalPowerFor(100.0);
    if (!CheckPowerLimit(neededWatts)) {
        throw PowerLimitExceededException(CalculateCurrentPower() + neededWatts, m_maxPowerLimitWatts);
    }

    // Шаги 6–7: включение обогревателя, пошаговый нагрев до цели, переход в Ожидание
    heater->ExecuteLevelCommand(100.0);
    std::cout << "  Обогреватель '" << heater->GetName() << "' включён ("
              << std::setprecision(0) << heater->GetCurrentPowerWatts() << " Вт). Нагрев помещения:\n";

    int step = 0;
    while (currentTemp < targetTemp && step < 15) {
        ++step;
        double delta = heater->GetHeatingDeltaPerStep();
        double nextTemp = std::min(targetTemp, currentTemp + delta);
        tempSensor->SetEnvironmentTemperature(nextTemp);
        currentTemp = tempSensor->ReadMeasurement();
        m_hub->RecordRoomUsage(std::string(room.GetName()), std::string(heater->GetName()),
                               static_cast<int>(heater->GetCurrentPowerWatts()), 0);
        std::cout << "    Шаг " << step << ": температура = "
                  << std::fixed << std::setprecision(1) << currentTemp << "°C\n";
    }

    heater->Stop();
    std::cout << "  Целевая температура " << std::fixed << std::setprecision(1) << targetTemp
              << "°C достигнута! Обогреватель переведён в состояние «Ожидание».\n";
    return true;
}

bool House::ControlActuatorManually(Actuator& actuator, double levelPercent) {
    if (!actuator.IsAvailableForWork()) {
        throw DeviceOfflineException(
            actuator.GetName(),
            "актуатор не может выполнить команду в статусе '" +
            std::string(ToString(actuator.GetStatus())) + "' (Правило 1).");
    }
    double additionalWatts = actuator.CalculateAdditionalPowerFor(levelPercent);
    if (!CheckPowerLimit(additionalWatts)) {
        throw PowerLimitExceededException(CalculateCurrentPower() + additionalWatts, m_maxPowerLimitWatts);
    }
    actuator.ExecuteLevelCommand(levelPercent);
    if (actuator.GetCurrentPowerWatts() > 0.0) {
        m_hub->RecordRoomUsage(
            std::string(actuator.GetRoomName()),
            std::string(actuator.GetName()),
            static_cast<int>(actuator.GetCurrentPowerWatts()), 0);
    }
    return true;
}

} // namespace smarthome
