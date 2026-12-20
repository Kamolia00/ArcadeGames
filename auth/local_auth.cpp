#include "auth/local_auth.h"

#include <algorithm>
#include <cctype>
#include <fstream>

namespace
{
    bool EqualsIgnoreCase(const std::string &a, const std::string &b)
    {
        if (a.size() != b.size())
            return false;
        for (size_t i = 0; i < a.size(); ++i)
        {
            if (std::tolower(static_cast<unsigned char>(a[i])) !=
                std::tolower(static_cast<unsigned char>(b[i])))
                return false;
        }
        return true;
    }
}

LocalAuth::LocalAuth(std::string filePath) : filePath(std::move(filePath)) {}

std::string LocalAuth::NormalizeUsername(const std::string &username)
{
    size_t begin = 0;
    size_t end = username.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(username[begin])))
        ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(username[end - 1])))
        --end;

    std::string result;
    result.reserve(end - begin);
    for (size_t i = begin; i < end; ++i)
        result.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(username[i]))));
    return result;
}

bool LocalAuth::ValidateUsername(const std::string &username, std::string &error)
{
    const std::string clean = NormalizeUsername(username);
    if (clean.size() < 3 || clean.size() > 20)
    {
        error = "Username must be 3-20 letters, numbers, or _.";
        return false;
    }
    for (char c : clean)
    {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
        if (!ok)
        {
            error = "Username can only use letters, numbers, or _.";
            return false;
        }
    }
    return true;
}

bool LocalAuth::ValidatePassword(const std::string &password, std::string &error)
{
    if (password.size() < 4 || password.size() > 32)
    {
        error = "Password must be 4-32 characters.";
        return false;
    }
    for (unsigned char c : password)
    {
        if (c < 32 || c > 126 || c == '|')
        {
            error = "Password cannot contain '|' or control characters.";
            return false;
        }
    }
    return true;
}

bool LocalAuth::Load()
{
    accounts.clear();

    std::ifstream in(filePath);
    if (in.is_open())
    {
        std::string line;
        while (std::getline(in, line))
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (line.empty())
                continue;

            const size_t sep = line.find('|');
            if (sep == std::string::npos)
                continue;

            LocalAccount account;
            account.username = NormalizeUsername(line.substr(0, sep));
            account.password = line.substr(sep + 1);
            if (!account.username.empty())
                accounts.push_back(account);
        }
    }

    // Always keep the built-in default player available, even if users.txt
    // does not exist yet or was edited outside the game.
    bool hasDefault = false;
    for (const LocalAccount &account : accounts)
    {
        if (EqualsIgnoreCase(account.username, "kamolia"))
        {
            hasDefault = true;
            break;
        }
    }
    if (!hasDefault)
    {
        accounts.push_back({"kamolia", "676769"});
        SaveAll(); // Best effort; login still works for this run if writing fails.
    }
    return true;
}

bool LocalAuth::SaveAll() const
{
    std::ofstream out(filePath, std::ios::trunc);
    if (!out.is_open())
        return false;

    for (const LocalAccount &account : accounts)
        out << account.username << '|' << account.password << '\n';

    return out.good();
}

bool LocalAuth::Login(const std::string &username, const std::string &password,
                      std::string &error)
{
    error.clear();

    // Always reload so users.txt is the source of truth on every attempt.
    Load();

    const std::string wanted = NormalizeUsername(username);
    if (wanted.empty() || password.empty())
    {
        error = "Enter a username and password first.";
        return false;
    }

    for (const LocalAccount &account : accounts)
    {
        if (EqualsIgnoreCase(account.username, wanted) && account.password == password)
            return true;
    }

    error = "No account found with that username and password. Please create a new account.";
    return false;
}

bool LocalAuth::Register(const std::string &username, const std::string &password,
                         std::string &error)
{
    error.clear();
    Load();

    if (!ValidateUsername(username, error))
        return false;
    if (!ValidatePassword(password, error))
        return false;

    const std::string clean = NormalizeUsername(username);
    for (const LocalAccount &account : accounts)
    {
        if (EqualsIgnoreCase(account.username, clean))
        {
            error = "That username already exists. Please log in instead.";
            return false;
        }
    }

    accounts.push_back({clean, password});
    if (!SaveAll())
    {
        accounts.pop_back();
        error = "Could not save account to users.txt.";
        return false;
    }
    return true;
}
