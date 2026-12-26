#include "ProjectNames.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <exception>
#include <string_view>
#include "SemVerRange.hpp"

namespace project
{
    namespace
    {
        // A file system takes 255; what is added to a name needs some of it.
        constexpr size_t MAX_LENGTH = 200;

        // Windows opens a device for these, with any extension.
        bool isDeviceName(const std::string& name)
        {
            std::string base = name.substr(0, name.find('.'));
            base.erase(base.find_last_not_of(' ') + 1);
            std::transform(base.begin(), base.end(), base.begin(),
                           [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
            constexpr std::array<std::string_view, 6> DEVICES{"CON", "PRN", "AUX", "NUL", "CONIN$", "CONOUT$"};
            if (std::find(DEVICES.begin(), DEVICES.end(), base) != DEVICES.end()) return true;
            const std::string port = base.substr(0, 3);
            if (port != "COM" && port != "LPT") return false;
            const std::string number = base.substr(3);
            return (number.size() == 1 && std::isdigit(static_cast<unsigned char>(number[0]))) ||
                   number == "\xC2\xB9" || number == "\xC2\xB2" || number == "\xC2\xB3";  // superscript 1, 2, 3
        }

        std::string problemWithFileName(const std::string& name)
        {
            if (name.empty()) return "is empty";
            if (name.size() > MAX_LENGTH) return "is longer than " + std::to_string(MAX_LENGTH) + " characters";
            for (const char c : name)
            {
                if (static_cast<unsigned char>(c) < 0x20 || c == 0x7F) return "has a control character";
                if (std::string_view("/\\:*?\"<>|").find(c) != std::string_view::npos)
                {
                    return std::string("has '") + c + "', which no file name can have";
                }
            }
            if (name.front() == ' ') return "starts with a space";
            if (name.back() == ' ' || name.back() == '.')
            {
                return std::string("ends with ") + (name.back() == ' ' ? "a space" : "a dot") +
                       ", which Windows takes off a file name";
            }
            return isDeviceName(name) ? "is a device on Windows, not a file" : std::string();
        }
    }

    std::string ProjectNames::problemWithName(const std::string& name)
    {
        const size_t slash = name.find('/');
        if (name.empty() || name.front() != '@' || slash == std::string::npos) return problemWithFileName(name);
        if (slash == 1) return "has no scope between '@' and '/'";
        const std::string scope = problemWithFileName(name.substr(0, slash));
        return scope.empty() ? problemWithFileName(name.substr(slash + 1)) : scope;
    }

    std::string ProjectNames::problemWithVersion(const std::string& version)
    {
        return version.empty() ? std::string() : problemWithFileName(version);
    }

    std::string ProjectNames::problemWithVersionRange(const std::string& range)
    {
        try
        {
            (void)packagemanager::SemVerRange::parse(range);
            return {};
        }
        catch (const std::exception&)
        {
            // Another text is the version of a library that has the same one.
            if (range.find_first_of("^~<>=*|") == std::string::npos && problemWithVersion(range).empty()) return {};
        }
        return std::string("is no version and no range of versions: accepted are ") + packagemanager::SemVerRange::FORMS;
    }
}
