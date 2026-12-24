#include "room.hpp"
#include <algorithm>
#include <ranges>

namespace smarthome {

Room::Room(std::string_view name, double targetTemp)
    : m_name(name) {
    if (m_name.empty()) {
        throw InvalidParameterException("название комнаты", "не может быть пустым.");
    }
    SetTargetTemperature(targetTemp);
}

void Room::SetTargetTemperature(double tempC) {
    if (tempC < MIN_TARGET_TEMP || tempC > MAX_TARGET_TEMP) {
        throw InvalidParameterException(
            "целевая температура",
            "допустимый диапазон [+5°C; +35°C] (Правило 2).");
    }
    m_targetTemperature = tempC;
}

bool Room::PlaceDevice(std::shared_ptr<BaseDevice> device) {
    if (!device) {
        return false;
    }
    // Если устройство уже в этой комнате — дубликат не добавляем
    auto exists = std::ranges::any_of(m_devices, [&](const auto& d) {
        return d->GetId() == device->GetId();
    });
    if (exists) {
        return false;
    }
    // Проверка Правила 4: если устройство уже привязано к другой комнате — исключение
    device->AssignRoom(m_name);
    m_devices.push_back(std::move(device));
    return true;
}

std::shared_ptr<BaseDevice> Room::RemoveDevice(int deviceId) {
    auto it = std::ranges::find_if(m_devices, [deviceId](const auto& d) {
        return d->GetId() == deviceId;
    });
    if (it == m_devices.end()) {
        return nullptr;
    }
    auto removed = *it;
    removed->DetachRoom();
    m_devices.erase(it);
    return removed;
}

double Room::GetCurrentPower() const noexcept {
    double total = 0.0;
    for (const auto& device : m_devices) {
        if (const auto* actuator = dynamic_cast<const Actuator*>(device.get())) {
            total += actuator->GetCurrentPowerWatts();
        }
    }
    return total;
}

std::shared_ptr<TemperatureSensor> Room::FindTemperatureSensor() const noexcept {
    for (const auto& device : m_devices) {
        if (auto sensor = std::dynamic_pointer_cast<TemperatureSensor>(device)) {
            return sensor;
        }
    }
    return nullptr;
}

std::shared_ptr<Heater> Room::FindHeater() const noexcept {
    for (const auto& device : m_devices) {
        if (auto heater = std::dynamic_pointer_cast<Heater>(device)) {
            return heater;
        }
    }
    return nullptr;
}

std::shared_ptr<SmartLamp> Room::FindSmartLamp() const noexcept {
    for (const auto& device : m_devices) {
        if (auto lamp = std::dynamic_pointer_cast<SmartLamp>(device)) {
            return lamp;
        }
    }
    return nullptr;
}

std::shared_ptr<MotionSensor> Room::FindMotionSensor() const noexcept {
    for (const auto& device : m_devices) {
        if (auto motion = std::dynamic_pointer_cast<MotionSensor>(device)) {
            return motion;
        }
    }
    return nullptr;
}

} // namespace smarthome
