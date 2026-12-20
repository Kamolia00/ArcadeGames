#ifndef LOCAL_AUTH_H
#define LOCAL_AUTH_H

#include <string>
#include <vector>

struct LocalAccount
{
    std::string username;
    std::string password;
};

// Desktop-only local account store backed by a plain text file.
// File format (one account per line): username|password
// A built-in admin account is added automatically when missing and is not shown in the UI.
class LocalAuth
{
public:
    explicit LocalAuth(std::string filePath = "users.txt");

    // Re-reads the accounts file from disk.
    bool Load();

    // Checks the credentials currently stored on disk.
    bool Login(const std::string &username, const std::string &password,
               std::string &error);

    // Validates and appends a new account to the accounts file.
    bool Register(const std::string &username, const std::string &password,
                  std::string &error);

    const std::string &GetFilePath() const { return filePath; }
    const std::vector<LocalAccount> &GetAccounts() const { return accounts; }

    static std::string NormalizeUsername(const std::string &username);
    static bool ValidateUsername(const std::string &username, std::string &error);
    static bool ValidatePassword(const std::string &password, std::string &error);

private:
    bool SaveAll() const;

    std::string filePath;
    std::vector<LocalAccount> accounts;
};

#endif
