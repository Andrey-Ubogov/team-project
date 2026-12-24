#ifndef HOUSE_HPP
#define HOUSE_HPP

#include "exceptions.hpp"
#include "room.hpp"
#include "smart_hub.hpp"
#include "user.hpp"
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace smarthome {

/// Класс «Дом» (главный объект жилья).
/// Композиционно владеет комнатами (1..*) и ровно одним ЦентральнымХабом (Правило 6).
/// Контролирует суммарный лимит мощности электросети (Правило 7).
class House {
private:
    std::string m_name;
    double m_maxPowerLimitWatts;
    std::unique_ptr<SmartHub> m_hub; // Ровно 1 активный контроллер (Правило 6)
    std::vector<std::shared_ptr<Room>> m_rooms{};
    std::vector<std::shared_ptr<User>> m_users{};

public:
    House(std::string_view name,
          double maxPowerLimitWatts,
          std::string_view hubName = "ЦентральныйХаб-АлтГТУ");

    [[nodiscard]] std::string_view GetName() const noexcept { return m_name; }
    [[nodiscard]] double GetMaxPowerLimitWatts() const noexcept { return m_maxPowerLimitWatts; }

    [[nodiscard]] SmartHub& GetHub() noexcept { return *m_hub; }
    [[nodiscard]] const SmartHub& GetHub() const noexcept { return *m_hub; }

    std::shared_ptr<Room> AddRoom(std::string_view roomName, double initialTargetTemp = 22.0);
    std::shared_ptr<User> AddUser(std::string_view userName, UserRole role);

    [[nodiscard]] const std::vector<std::shared_ptr<Room>>& GetRooms() const noexcept { return m_rooms; }
    [[nodiscard]] const std::vector<std::shared_ptr<User>>& GetUsers() const noexcept { return m_users; }
    [[nodiscard]] std::shared_ptr<Room> FindRoom(std::string_view name) const noexcept;

    /// Правило 7: суммарная текущая потребляемая мощность всех актуаторов дома (Вт).
    [[nodiscard]] double CalculateCurrentPower() const noexcept;

    /// Подфункция «Проверить лимит энергопотребления» (include на диаграмме Use Case).
    [[nodiscard]] bool CheckPowerLimit(double additionalWatts) const noexcept {
        return (CalculateCurrentPower() + additionalWatts) <= m_maxPowerLimitWatts;
    }

    /// UC-1 / Сценарий 1: настройка климата в комнате с проверкой Правил 1, 2 и 7.
    bool ConfigureClimate(User& user, Room& room, double targetTemp);

    /// Прямое управление актуатором вручную с проверкой Правил 1 и 7.
    bool ControlActuatorManually(Actuator& actuator, double levelPercent);
};

} // namespace smarthome

#endif // HOUSE_HPP
