#include "Account.hpp"
#include <cstring>
#include "utils/Error.hpp"

bool AccountLess(const Account& a, const Account& b)
{
    //debug：strcmp返回的负数不一定是-1
    if (std::strcmp(a.UserID, b.UserID) < 0) return true;
    return false;
}

Account AccountSystem::Find(const std::string& user_id)
{
    Account tmp;
    std::strcpy(tmp.UserID, user_id.data());
    return Account_dat.Find(tmp);
}
void AccountSystem::AddandRegister(const Account& new_account)
{
    //检查user ID是否重复
    Account tmp = Account_dat.Find(new_account);
    if (std::strlen(tmp.UserID) != 0) throw Invalid{};

    //插入新的账号
    Account_dat.Insert(new_account);
}
void AccountSystem::Passwd(const Account& account, const std::string& new_passwd)
{
    Account new_account = account;
    std::strcpy(new_account.Password, new_passwd.data());
    Account_dat.Modify(account, new_account);
}
void AccountSystem::Delete(const std::string& userid)
{
    //创建将要删除的账号
    Account delete_account;
    std::strcpy(delete_account.UserID, userid.data());

    //检查user ID是否存在
    Account tmp = Account_dat.Find(delete_account);
    if (std::strlen(tmp.UserID) == 0) throw Invalid{};

    //删除账号
    Account_dat.Delete(tmp);
}