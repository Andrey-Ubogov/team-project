#ifndef ICONTROLLABLE_HPP
#define ICONTROLLABLE_HPP

#include <string_view>

namespace smarthome {

/// Интерфейс-контракт устройства, поддерживающего удалённое управление командами.
/// Реализуется актуаторами и управляемыми датчиками (но не пассивными экранами).
class IControllable {
public:
    virtual ~IControllable() = default;

    virtual void TurnOn() = 0;
    virtual void TurnOff() = 0;
    [[nodiscard]] virtual bool IsActive() const noexcept = 0;
    virtual void ExecuteCommand(std::string_view command) = 0;
};

} // namespace smarthome

#endif // ICONTROLLABLE_HPP
