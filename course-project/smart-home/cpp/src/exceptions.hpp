#ifndef EXCEPTIONS_HPP
#define EXCEPTIONS_HPP

#include <stdexcept>
#include <string>
#include <string_view>

namespace smarthome {

/// Исключение предметной области: устройство недоступно, выключено или неисправно (Правило 1).
class DeviceOfflineException : public std::runtime_error {
private:
    std::string m_deviceName;

public:
    explicit DeviceOfflineException(std::string_view deviceName, std::string_view message)
        : std::runtime_error("Ошибка устройства '" + std::string(deviceName) + "': " + std::string(message))
        , m_deviceName(deviceName) {
    }

    [[nodiscard]] std::string_view GetDeviceName() const noexcept {
        return m_deviceName;
    }
};

/// Исключение предметной области: нарушение допустимого диапазона параметра (Правила 2, 5).
class InvalidParameterException : public std::logic_error {
private:
    std::string m_parameterName;

public:
    explicit InvalidParameterException(std::string_view paramName, std::string_view reason)
        : std::logic_error("Ошибка валидации параметра '" + std::string(paramName) + "': " + std::string(reason))
        , m_parameterName(paramName) {
    }

    [[nodiscard]] std::string_view GetParameterName() const noexcept {
        return m_parameterName;
    }
};

/// Исключение предметной области: превышение лимита мощности электросети дома (Правило 7).
class PowerLimitExceededException : public std::runtime_error {
private:
    double m_requestedWatts;
    double m_limitWatts;

public:
    PowerLimitExceededException(double requestedWatts, double limitWatts)
        : std::runtime_error(
            "Превышен лимит электросети дома! Запрошено " +
            std::to_string(static_cast<int>(requestedWatts)) + " Вт при лимите " +
            std::to_string(static_cast<int>(limitWatts)) + " Вт.")
        , m_requestedWatts(requestedWatts)
        , m_limitWatts(limitWatts) {
    }

    [[nodiscard]] double GetRequestedWatts() const noexcept { return m_requestedWatts; }
    [[nodiscard]] double GetLimitWatts() const noexcept { return m_limitWatts; }
};

/// Исключение предметной области: нарушение уникальности размещения устройства в комнатах (Правило 4).
class PlacementConflictException : public std::logic_error {
private:
    std::string m_deviceName;
    std::string m_currentRoom;

public:
    PlacementConflictException(std::string_view deviceName, std::string_view currentRoom)
        : std::logic_error(
            "Нарушение Правила 4: устройство '" + std::string(deviceName) +
            "' уже размещено в комнате '" + std::string(currentRoom) + "'.")
        , m_deviceName(deviceName)
        , m_currentRoom(currentRoom) {
    }

    [[nodiscard]] std::string_view GetDeviceName() const noexcept { return m_deviceName; }
    [[nodiscard]] std::string_view GetCurrentRoom() const noexcept { return m_currentRoom; }
};

} // namespace smarthome

#endif // EXCEPTIONS_HPP
