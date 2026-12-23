#pragma once
#include "Event.h"
#include "Notification.h"
#include <vector>
#include <utility>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <sstream>
#include <iterator>
#ifdef _WIN32
#include <windows.h>
#else
#include <codecvt>
#endif

// Օժանդակ դաս. զբաղվում է միայն ֆայլում տվյալների գրանցմամբ ու կարդալով։
// OOP հիմնական տրամաբանությունը EventManager դասում է։
class EventStorage {
private:
    // Windows-ի Unicode տեքստը փոխակերպում ենք UTF-8-ի։
    static std::string toUtf8(const std::wstring& text) {
#ifdef _WIN32
        if(text.empty()) return {};
        const int length=static_cast<int>(text.size());
        int count=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,
            text.data(),length,nullptr,0,nullptr,nullptr);
        if(count<=0) throw std::runtime_error("Could not encode Unicode text.");
        std::string utf8(count,'\0');
        if(WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,
            text.data(),length,utf8.data(),count,nullptr,nullptr)!=count)
            throw std::runtime_error("Could not encode Unicode text.");
        return utf8;
#else
        std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> converter;
        return converter.to_bytes(text);
#endif
    }

    // Պահպանված UTF-8 տեքստն ընթերցում ենք որպես Unicode։
    static std::wstring fromUtf8(const std::string& bytes) {
#ifdef _WIN32
        if(bytes.empty()) return {};
        const int length=static_cast<int>(bytes.size());
        int count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,
            bytes.data(),length,nullptr,0);
        if(count<=0) throw std::runtime_error("Invalid UTF-8 data.");
        std::wstring text(count,L'\0');
        if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,
            bytes.data(),length,text.data(),count)!=count)
            throw std::runtime_error("Invalid UTF-8 data.");
        return text;
#else
        std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> converter;
        return converter.from_bytes(bytes);
#endif
    }
public:
    // Ֆայլում պահպանում ենք UTF-8 տեքստը, որպեսզի նաև հայերենը չկորչի։
    static void save(const std::filesystem::path& path,
                     const std::vector<Event>& events,
                     const std::vector<NotificationRecord>& history) {
        if (!path.parent_path().empty())
            std::filesystem::create_directories(path.parent_path());
        auto temporary = path;
        temporary += L".tmp";
        std::wostringstream content;
        content.imbue(std::locale::classic());
        content << L"EVENTHUB 2\n" << events.size() << L'\n';
        for (const Event& e : events)
            content << std::quoted(e.getTitle()) << L' ' << std::quoted(e.getDate())
                << L' ' << static_cast<int>(e.getPriority()) << L' '
                << std::quoted(e.getReminderTime()) << L' ' << e.isReminderSent() << L'\n';
        content << history.size() << L'\n';
        for (const NotificationRecord& r : history)
            content << static_cast<int>(r.channel) << L' ' << std::quoted(r.message)
                << L' ' << std::quoted(r.sentAt) << L'\n';
        const std::string utf8=toUtf8(content.str());
        std::ofstream out(temporary,std::ios::binary|std::ios::trunc);
        if(!out) throw std::runtime_error("Could not open data file.");
        out.write(utf8.data(),static_cast<std::streamsize>(utf8.size()));
        out.close();
        if (!out) throw std::runtime_error("Could not write data file.");
        // Սկզբում գրում ենք ժամանակավոր ֆայլը, հետո փոխարինում հին տվյալները։
        std::filesystem::rename(temporary, path);
    }

    // Կարդում ենք ժամանակավոր հավաքածուների մեջ, որպեսզի սխալ ֆայլը
    // ծրագիրը չխափանի և գործող տվյալները չջնջի։
    static bool load(const std::filesystem::path& path,
                     std::vector<Event>& events,
                     std::vector<NotificationRecord>& history) {
        if (!std::filesystem::exists(path)) return false;
        std::ifstream file(path,std::ios::binary);
        if(!file) throw std::runtime_error("Could not open data file.");
        std::string bytes((std::istreambuf_iterator<char>(file)),
            std::istreambuf_iterator<char>());
        if(file.bad()) throw std::runtime_error("Could not read data file.");
        std::wistringstream in(fromUtf8(bytes));
        in.imbue(std::locale::classic());
        std::wstring magic;
        int version=0;
        std::size_t count=0;
        if (!(in >> magic >> version >> count) || magic != L"EVENTHUB" ||
            (version != 1 && version != 2) || count > 100000)
            throw std::runtime_error("Invalid EventHub data file.");
        std::vector<Event> loadedEvents;
        std::vector<NotificationRecord> loadedHistory;
        for (std::size_t i=0; i<count; ++i) {
            std::wstring title, date;
            int priority;
            if (!(in >> std::quoted(title) >> std::quoted(date) >> priority) ||
                priority < 0 || priority > 2)
                throw std::runtime_error("Invalid event record.");
            std::wstring reminderTime;
            int sent=0;
            // Հին (version 1) ֆայլերը շարունակում են բացվել առանց փոփոխության։
            if(version==2 && (!(in >> std::quoted(reminderTime) >> sent) ||
                (sent!=0 && sent!=1)))
                throw std::runtime_error("Invalid reminder record.");
            loadedEvents.emplace_back(title,date,static_cast<Priority>(priority),
                reminderTime,sent!=0);
        }
        if (!(in >> count) || count > 100000)
            throw std::runtime_error("Invalid notification history.");
        for (std::size_t i=0; i<count; ++i) {
            NotificationRecord r{};
            int channel;
            if (!(in >> channel >> std::quoted(r.message) >> std::quoted(r.sentAt)) ||
                channel < 0 || channel > (version==2?3:2))
                throw std::runtime_error("Invalid notification record.");
            r.channel=static_cast<NotificationChannel>(channel);
            loadedHistory.push_back(r);
        }
        events=std::move(loadedEvents);
        history=std::move(loadedHistory);
        return true;
    }
};
