#pragma once
#include "Event.h"
#include "Notification.h"
#include "EventStorage.h"
#include <vector>
#include <memory>
#include <functional>
#include <cstddef>
#include <cwctype>

// Կառավարում է իրադարձությունները և ծանուցումները։
class EventManager {
private:
    // vector-ը դինամիկ հավաքածու է։
    std::vector<Event> events;
    std::vector<NotificationRecord> history;

    // Callback-ը ֆունկցիա է, որը կանչվում է ծանուցումից հետո։
    std::function<void(const NotificationRecord&)> callback;

    // Ստուգում ենք՝ արդյոք այդ ինդեքսով կա իրադարձություն։
    void checkIndex(std::size_t index) const {
        if (index >= events.size()) {
            throw std::out_of_range("Event not found.");
        }
    }

    // Օժանդակ մեթոդ. տեքստում որոնում է բառ՝ առանց մեծատառ/փոքրատառ տարբերակման։
    static bool containsText(const std::wstring& title,
                             const std::wstring& query) {
        if (query.empty()) {
            return true;
        }
        if (query.size() > title.size()) {
            return false;
        }
        for (std::size_t pos = 0; pos + query.size() <= title.size(); pos++) {
#ifdef _WIN32
            // Windows-ի Unicode համեմատում՝ նաև հայերեն տառերի համար։
            int result = CompareStringOrdinal(
                title.data() + pos, static_cast<int>(query.size()),
                query.data(), static_cast<int>(query.size()), TRUE);
            if (result == CSTR_EQUAL) {
                return true;
            }
#else
            bool same = true;
            for (std::size_t j = 0; j < query.size(); j++) {
                if (std::towlower(title[pos + j]) != std::towlower(query[j])) {
                    same = false;
                    break;
                }
            }
            if (same) {
                return true;
            }
#endif
        }
        return false;
    }

public:
    // 1. Իրադարձություն ավելացնել։
    void addEvent(const Event& event) {
        events.push_back(event);
    }

    // 2. Վերադարձնել բոլոր իրադարձությունները։
    const std::vector<Event>& getEvents() const {
        return events;
    }

    // 3. Խմբագրել իրադարձությունը։
    void updateEvent(std::size_t index, const Event& event) {
        checkIndex(index);

        // Եթե օրը և ժամը չեն փոխվել, հիշում ենք ուղարկված վիճակը։
        bool alreadySent = false;
        const Event& oldEvent = events[index];
        if (oldEvent.isReminderSent()) {
            if (oldEvent.getDate() == event.getDate()) {
                if (oldEvent.getReminderTime() == event.getReminderTime()) {
                    alreadySent = true;
                }
            }
        }

        events[index] = event;
        if (alreadySent) {
            events[index].markReminderSent();
        }
    }

    // 4. Ջնջել իրադարձությունը։
    void deleteEvent(std::size_t index) {
        checkIndex(index);
        events.erase(events.begin() + index);
    }

    // 5. Որոնել իրադարձության անունը։
    std::vector<std::size_t> searchEvents(const std::wstring& query) const {
        std::vector<std::size_t> results;
        for (std::size_t i = 0; i < events.size(); i++) {
            if (containsText(events[i].getTitle(), query)) {
                results.push_back(i);
            }
        }
        return results;
    }

    // 6. Գրանցել հետադարձ կանչը։
    void setCallback(std::function<void(const NotificationRecord&)> function) {
        callback = function;
    }

    // 7. Ուղարկել ծանուցում։
    // unique_ptr-ը կառավարում է ծանուցման օբյեկտի հիշողությունը։
    void notify(std::size_t index,
                std::unique_ptr<INotification> notification,
                const std::wstring& sentAt) {
        checkIndex(index);

        if (!notification) {
            throw std::invalid_argument("Invalid notification type.");
        }

        NotificationRecord record;
        record.channel = notification->channel();

        // ՊՈԼԻՄՈՐՖԻԶՄ. համապատասխան ժառանգի send մեթոդն է կանչվում։
        record.message = notification->send(events[index]);
        record.sentAt = sentAt;

        history.push_back(record);

        // CALLBACK. եթե ֆունկցիա գրանցված է, կանչում ենք այն։
        if (callback) {
            callback(record);
        }
    }

    // 8. Ստուգել հիշեցումները։
    std::size_t checkReminders(const std::wstring& today,
                                const std::wstring& now,
                                const std::wstring& sentAt) {
        std::size_t delivered = 0;
        ReminderNotification reminder;

        for (Event& event : events) {
            if (event.reminderIsDue(today, now)) {
                NotificationRecord record;
                record.channel = reminder.channel();
                record.message = reminder.send(event);
                record.sentAt = sentAt;

                history.push_back(record);
                event.markReminderSent();
                delivered++;

                if (callback) {
                    callback(record);
                }
            }
        }

        return delivered;
    }

    // 9. Վերադարձնել ծանուցումների պատմությունը։
    const std::vector<NotificationRecord>& getHistory() const {
        return history;
    }

    // 10. Զտել պատմությունը ըստ տեսակի։
    // -1 նշանակում է բոլոր ծանուցումները։
    std::vector<std::size_t> filterHistory(int channel = -1) const {
        std::vector<std::size_t> results;

        for (std::size_t i = 0; i < history.size(); i++) {
            if (channel == -1) {
                results.push_back(i);
            } else if (static_cast<int>(history[i].channel) == channel) {
                results.push_back(i);
            }
        }
        return results;
    }

    // 11. Մաքրել միայն ծանուցումները։
    void clearHistory() {
        history.clear();
    }

    // 12. Պահպանել կամ բեռնել տվյալները։
    // Ֆայլի տեխնիկական գործը կատարում է EventStorage օժանդակ դասը։
    void save(const std::filesystem::path& path) const {
        EventStorage::save(path, events, history);
    }

    bool load(const std::filesystem::path& path) {
        return EventStorage::load(path, events, history);
    }
};
