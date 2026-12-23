#pragma once
#include "Event.h"

// Ծանուցման չորս տեսակները։
enum class NotificationChannel {
    Email,
    SMS,
    System,
    Reminder
};

// Պատմության մեկ գրառում՝ տեսակը, տեքստը և ուղարկման ժամը։
struct NotificationRecord {
    NotificationChannel channel;
    std::wstring message;
    std::wstring sentAt;
};

// Աբստրակտ դաս / ինտերֆեյս. սահմանում է ընդհանուր գործողությունները։
class INotification {
public:
    // = 0 նշանակում է՝ ժառանգ դասերը պարտադիր պետք է իրականացնեն մեթոդը։
    virtual std::wstring send(const Event& event) const = 0;
    virtual NotificationChannel channel() const = 0;

    // virtual դեստրուկտոր՝ ժառանգ օբյեկտները ճիշտ ոչնչացնելու համար։
    virtual ~INotification() = default;
};

// Յուրաքանչյուր ժառանգ դաս ունի նույն send մեթոդի սեփական իրականացումը։
class EmailNotification : public INotification {
public:
    std::wstring send(const Event& event) const override {
        return L"EMAIL: " + event.getTitle() + L" - " + event.getDate();
    }

    NotificationChannel channel() const override {
        return NotificationChannel::Email;
    }
};

class SMSNotification : public INotification {
public:
    std::wstring send(const Event& event) const override {
        return L"SMS: " + event.getTitle() + L" - " + event.getDate();
    }

    NotificationChannel channel() const override {
        return NotificationChannel::SMS;
    }
};

class SystemNotification : public INotification {
public:
    std::wstring send(const Event& event) const override {
        return L"SYSTEM: " + event.getTitle() + L" - " + event.getDate();
    }

    NotificationChannel channel() const override {
        return NotificationChannel::System;
    }
};

// Ավտոմատ հիշեցումը նույնպես նույն ինտերֆեյսի ժառանգն է։
class ReminderNotification : public INotification {
public:
    std::wstring send(const Event& event) const override {
        return L"REMINDER: " + event.getTitle() + L" - " +
               event.getDate() + L" " + event.getReminderTime();
    }

    NotificationChannel channel() const override {
        return NotificationChannel::Reminder;
    }
};
