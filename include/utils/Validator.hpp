#include <string>
#include "Error.hpp"
namespace validator
{
void checkIDandPasswd(const std::string& s)
{
    if (s.size() > 30) throw Invalid{};
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (s[i] == '_') continue;
        if (s[i] >= '0' && s[i] <= '9') continue;
        if (s[i] >= 'a' && s[i] <= 'z') continue;
        if (s[i] >= 'A' && s[i] <= 'Z') continue;
        throw Invalid{};
    }
}
void checkUsername(const std::string& s)
{
    if (s.size() > 30) throw Invalid{};
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] == 127 || (s[i] >= 0 && s[i] <= 31))
            throw Invalid{};
}
void checkPrivilege(const std::string& s)
{
    if (s.size() != 1) throw Invalid{};
    if (s[0] != '1' && s[0] != '3') throw Invalid{};
}

void checkISBN(const std::string& s)
{
    if (s.size() > 20) throw Invalid{};
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] == 127 || (s[i] >= 0 && s[i] <= 31))
            throw Invalid{};
}
void checkNameandAuthor(const std::string& s)
{
    if (s.size() > 60) throw Invalid{};
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] == 127 || (s[i] >= 0 && s[i] <= 31)
            || s[i] == '"')
            throw Invalid{};
}
void checkSingleKeyword(const std::string& s)
{
    //如果为空，直接返回
    if (s.size() == 0) return;

    //逐字符检查是否合法
    if (s.size() > 60) throw Invalid{};
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] == 127 || (s[i] >= 0 && s[i] <= 31)
            || s[i] == '"' || s[i] == '|')
            throw Invalid{};
}
void checkMultileKeyword(const std::string& s)
{
    //如果为空，直接返回
    if (s.size() == 0) return;

    if (s.size() > 60) throw Invalid{};
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] == 127 || (s[i] >= 0 && s[i] <= 31)
            || s[i] == '"')
            throw Invalid{};

    //首字符不可以为'|'
    if (s[0] == '|') throw Invalid{};
    //不可以出现两个重复的'|'
    for (size_t i = 1; i < s.size(); ++i)
        if (s[i] == '|' && i + 1 < s.size() && s[i + 1] == '|')
            throw Invalid{};
    //尾字符不可以为'|'
    if (s[s.size() - 1] == '|') throw Invalid{};
}
void checkQuantityandCount(const std::string& s)
{
    if (s.size() > 10) throw Invalid{};

    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] < '0' || s[i] > '9') throw Invalid{};
}
void checkPriceandTotalCost(const std::string& s)
{
    //如果为空，直接返回
    if (s.size() == 0) throw Invalid{};
    if (s.size() > 13) throw Invalid{};
    //检查字符和合法
    for (size_t i = 0; i < s.size(); ++i)
        if ((s[i] < '0' || s[i] > '9') && s[i] != '.') throw Invalid{};
    //首字符不可以为'.'
    if (s[0] == '.') throw Invalid{};
    //尾字符不可以为'.'
    if (s[s.size() - 1] == '.') throw Invalid{};
    //检查'.'是否只在尾部倒数三位，是否只有一个
    //debug：长度小于4时size_t会下溢
    for (size_t i = 1; i + 3 < s.size(); ++i)
        if (s[i] == '.') throw Invalid{};
    if (s.size() >= 4)
    {
        if (s[s.size() - 2] == '.' && s[s.size() - 3] == '.')
            throw Invalid{};
    }    
}

}