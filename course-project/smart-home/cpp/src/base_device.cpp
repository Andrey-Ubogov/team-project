#include "base_device.hpp"
#include <algorithm>
#include <sstream>

namespace smarthome {

BaseDevice::BaseDevice(std::string_view name, int batteryLevel)
    : m_id(NextId())
    , m_name(name)
    , m_status(DeviceStatus::Active) {
    if (m_name.empty()) {
        throw InvalidParameterException("название устройства", "имя устройства не может быть пустым.");
    }
    SetBatteryLevel(batteryLevel);
}

BaseDevice::BaseDevice(const BaseDevice& other)
    : m_id(NextId())
    , m_name(other.m_name + " (копия)")
    , m_status(other.m_status)
    , m_batteryLevel(other.m_batteryLevel)
    , m_roomName{} { // Копия не привязана к комнате автоматически (Правило 4)
}

BaseDevice& BaseDevice::operator=(const BaseDevice& other) {
    if (this != &other) {
        m_name = other.m_name;
        m_status = other.m_status;
        m_batteryLevel = other.m_batteryLevel;
    }
    return *this;
}

std::string BaseDevice::FormatHeader() const {
    std::ostringstream oss;
    oss << "[ID:" << m_id << "] " << m_name
        << " | Комната: " << (m_roomName.empty() ? "<не размещено>" : m_roomName)
        << " | Статус: " << ToString(m_status)
        << " | Заряд: " << m_batteryLevel << "%";
    return oss.str();
}

bool BaseDevice::RespondToPoll() {
    if (m_batteryLevel <= 0) {
        m_status = DeviceStatus::Unavailable;
        return false;
    }
    return m_status == DeviceStatus::Active;
}

void BaseDevice::RestoreOnline() {
    if (m_batteryLevel <= 0) {
        m_batteryLevel = 100;
    }
    m_status = DeviceStatus::Active;
}

void BaseDevice::SetBatteryLevel(int level) {
    if (level < 0 || level > 100) {
        throw InvalidParameterException(
            "уровень заряда",
            "уровень заряда должен находиться в диапазоне [0%; 100%] (Правило 5).");
    }
    m_batteryLevel = level;
    if (m_batteryLevel == 0) {
        m_status = DeviceStatus::Unavailable;
    }
}

void BaseDevice::DrainBattery(int delta) noexcept {
    if (delta <= 0) {
        return;
    }
    m_batteryLevel = std::max(0, m_batteryLevel - delta);
    if (m_batteryLevel == 0) {
        m_status = DeviceStatus::Unavailable;
    }
}

void BaseDevice::AssignRoom(std::string_view roomName) {
    if (!m_roomName.empty() && m_roomName != roomName) {
        throw PlacementConflictException(m_name, m_roomName);
    }
    m_roomName = std::string(roomName);
}

std::string BaseDevice::Describe() const {
    return FormatHeader();
}

} // namespace smarthome
