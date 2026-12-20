#include <string>
#include <cstring>
#include "../include/LoginStack.hpp"
#include "../include/utils/Error.hpp"


Session LoginStack::PeekBack() const
{
    if (loginstack.empty()) return Session{"", "", 0};
    
    return loginstack.back();
}
void LoginStack::LogOut()
{
    if (loginstack.empty()) throw Invalid();
    loginstack.pop_back();
}
void LoginStack::Substitute(const Session& session)
{
    loginstack.push_back(session);
}
bool LoginStack::HasID(const std::string& userid)
{
    for (size_t i = 0; i < loginstack.size(); ++i)
        if (std::strcmp(loginstack[i].account.UserID, userid.data()) == 0)
            return true;
    return false;
}
