#nullable enable
using System.Collections.Generic;
using System.Linq;

namespace SmartHomeSimulator;

/// <summary>Класс «Пользователь» (Жилец / Владелец), принимающий уведомления хаба.</summary>
public sealed class User
{
    private readonly List<Notification> _notifications = new();

    public string Name { get; }
    public UserRole Role { get; }
    public bool IsOwner => Role == UserRole.Owner;
    public IReadOnlyList<Notification> Notifications => _notifications;

    public User(string name, UserRole role)
    {
        Name = name;
        Role = role;
    }

    public void ReceiveNotification(Notification notification) => _notifications.Add(notification);

    public int GetUnreadCount() => _notifications.Count(n => !n.IsRead);

    public int ReadNotifications()
    {
        int newlyRead = 0;
        foreach (var note in _notifications)
        {
            if (!note.IsRead)
            {
                note.MarkAsRead();
                newlyRead++;
            }
        }
        return newlyRead;
    }
}
