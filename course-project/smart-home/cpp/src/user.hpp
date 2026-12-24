#ifndef USER_HPP
#define USER_HPP

#include "domain_types.hpp"
#include "notification.hpp"
#include <algorithm>
#include <iostream>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

namespace smarthome {

/// Класс «Пользователь» (жилец или владелец дома, принимает уведомления хаба).
class User {
private:
    std::string m_name;
    UserRole m_role;
    std::vector<Notification> m_notifications{};

public:
    User(std::string_view name, UserRole role)
        : m_name(name)
        , m_role(role) {
    }

    [[nodiscard]] std::string_view GetName() const noexcept { return m_name; }
    [[nodiscard]] UserRole GetRole() const noexcept { return m_role; }
    [[nodiscard]] bool IsOwner() const noexcept { return m_role == UserRole::Owner; }

    void ReceiveNotification(const Notification& notification) {
        m_notifications.push_back(notification);
    }

    [[nodiscard]] const std::vector<Notification>& GetNotifications() const noexcept {
        return m_notifications;
    }

    [[nodiscard]] int GetUnreadCount() const noexcept {
        return static_cast<int>(std::ranges::count_if(m_notifications, [](const Notification& n) {
            return !n.IsRead();
        }));
    }

    /// Прочитать все непрочитанные уведомления и вернуть их количество.
    int ReadNotifications() {
        int newlyRead = 0;
        for (auto& note : m_notifications) {
            if (!note.IsRead()) {
                note.MarkAsRead();
                ++newlyRead;
            }
        }
        return newlyRead;
    }
};

} // namespace smarthome

#endif // USER_HPP
