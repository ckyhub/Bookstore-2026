#pragma once
#include <vector>
#include <optional>
#include "Account.hpp"

struct Session
{
    Account account;
    std::optional<int> selected_book;
};

class LoginStack
{
private:
    std::vector<Session> loginstack;
public:
    Session PeekBack() const;
    void LogOut();
    void Substitute(const Session& session);
    bool HasID(const std::string& userid);
};