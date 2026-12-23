#pragma once
#include <string>
#include <stdexcept>

// Իրադարձության երեք հնարավոր առաջնահերթությունները։
enum class Priority {
    Low,
    Medium,
    High
};

class Event {
private:
    // Տվյալները փակ են. դրանք կառավարում ենք դասի մեթոդներով։
    std::wstring title;
    std::wstring date;
    Priority priority;
    std::wstring reminderTime;
    bool reminderSent;

public:
    // Կոնստրուկտոր. ստեղծում և ստուգում է իրադարձությունը։
    Event(const std::wstring& eventTitle,
          const std::wstring& eventDate,
          Priority eventPriority,
          const std::wstring& time = L"",
          bool alreadySent = false)
        : title(eventTitle),
          date(eventDate),
          priority(eventPriority),
          reminderTime(time),
          reminderSent(false) {

        if (title.empty()) {
            throw std::invalid_argument("Event title and date are required.");
        }
        if (date.empty()) {
            throw std::invalid_argument("Event title and date are required.");
        }
        if (!validReminderTime(reminderTime)) {
            throw std::invalid_argument("Reminder time must be HH:MM (00:00 - 23:59).");
        }

        // Եթե հիշեցում չկա, ուղարկված դրոշակը միշտ false է։
        if (!reminderTime.empty()) {
            reminderSent = alreadySent;
        }
    }

    // Getter մեթոդները վերադարձնում են փակ փոփոխականների արժեքները։
    std::wstring getTitle() const {
        return title;
    }

    std::wstring getDate() const {
        return date;
    }

    Priority getPriority() const {
        return priority;
    }

    std::wstring getReminderTime() const {
        return reminderTime;
    }

    bool hasReminder() const {
        if (reminderTime.empty()) {
            return false;
        }
        return true;
    }

    bool isReminderSent() const {
        return reminderSent;
    }

    void markReminderSent() {
        reminderSent = true;
    }

    // Ժամը պարտադիր չէ։ Եթե լրացված է, պետք է լինի HH:MM ձևաչափով։
    static bool validReminderTime(const std::wstring& time) {
        if (time.empty()) {
            return true;
        }
        if (time.size() != 5) {
            return false;
        }
        if (time[2] != L':') {
            return false;
        }

        // Երկկետից բացի մնացած չորս նիշերը պետք է թվանշան լինեն։
        for (int i = 0; i < 5; i++) {
            if (i == 2) {
                continue;
            }
            if (time[i] < L'0' || time[i] > L'9') {
                return false;
            }
        }

        // substr-ը վերցնում է տողի հատվածը, stoi-ն դարձնում ամբողջ թիվ։
        int hour = std::stoi(time.substr(0, 2));
        int minute = std::stoi(time.substr(3, 2));

        if (hour >= 24) {
            return false;
        }
        if (minute >= 60) {
            return false;
        }
        return true;
    }

    // Ստուգում ենք՝ հիշեցման ժամանակն արդեն հասե՞լ է։
    bool reminderIsDue(const std::wstring& today,
                       const std::wstring& now) const {
        if (!hasReminder()) {
            return false;
        }
        if (reminderSent) {
            return false;
        }

        // Եթե նշանակված օրը անցել է, հիշեցումը բաց է թողնվել։
        if (date < today) {
            return true;
        }

        // Եթե օրը այսօր է և նշանակված ժամը հասել է։
        if (date == today) {
            if (reminderTime <= now) {
                return true;
            }
        }

        return false;
    }

    // Դեստրուկտոր։
    ~Event() = default;
};
