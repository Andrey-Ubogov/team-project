#ifndef DEVICE_GROUP_HPP
#define DEVICE_GROUP_HPP

#include "icontrollable.hpp"
#include <concepts>
#include <cstddef>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace smarthome {

/// Обобщённая шаблонная функция ограничения значения с концептом std::totally_ordered (ЛР 6).
template <std::totally_ordered T>
[[nodiscard]] constexpr T ClampValue(T value, T minVal, T maxVal) noexcept {
    if (value < minVal) return minVal;
    if (value > maxVal) return maxVal;
    return value;
}

/// Шаблонный класс группы управляемых устройств (паттерн Composite + концепт C++20).
/// Концепт std::derived_from<T, IControllable> на этапе компиляции запрещает
/// помещать в группу пассивные устройства (например, PassiveDisplay).
template <typename T>
    requires std::derived_from<T, IControllable>
class DeviceGroup {
private:
    std::string m_groupName{};
    std::vector<std::shared_ptr<T>> m_devices{};

public:
    explicit DeviceGroup(std::string_view groupName)
        : m_groupName(groupName) {
    }

    [[nodiscard]] std::string_view GetGroupName() const noexcept { return m_groupName; }

    void Add(std::shared_ptr<T> device) {
        if (device) {
            m_devices.push_back(std::move(device));
        }
    }

    [[nodiscard]] std::size_t Size() const noexcept { return m_devices.size(); }

    [[nodiscard]] T& operator[](std::size_t index) { return *m_devices.at(index); }
    [[nodiscard]] const T& operator[](std::size_t index) const { return *m_devices.at(index); }

    [[nodiscard]] std::size_t CountActive() const {
        std::size_t count = 0;
        for (const auto& device : m_devices) {
            if (device->IsActive()) {
                ++count;
            }
        }
        return count;
    }

    void BroadcastCommand(std::string_view command) {
        std::cout << "  [DeviceGroup '" << m_groupName << "'] Групповая команда '" << command
                  << "' (" << m_devices.size() << " устр.):\n";
        for (const auto& device : m_devices) {
            try {
                device->ExecuteCommand(command);
            } catch (const std::exception& ex) {
                std::cout << "    ! Пропуск устройства: " << ex.what() << "\n";
            }
        }
    }

    [[nodiscard]] std::vector<std::shared_ptr<T>> ReleaseAll() {
        return std::exchange(m_devices, {});
    }

    /// Шаблонный метод со своим параметром U: слияние специализированной группы U в группу T.
    template <typename U>
        requires std::derived_from<U, T>
    void MergeFrom(DeviceGroup<U>& other) {
        for (auto& device : other.ReleaseAll()) {
            m_devices.push_back(std::move(device));
        }
    }
};

} // namespace smarthome

#endif // DEVICE_GROUP_HPP
