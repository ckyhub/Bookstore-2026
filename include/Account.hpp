#pragma once
#include "UnrolledLinkedList.hpp"
#include <string>
#include <cstring>

struct Account
{
    char UserID[31], Password[31], Username[31];
    int privilege = 0;
};

bool AccountLess(const Account& a, const Account& b);

class AccountSystem
{
private:
    ULLfile<Account, AccountLess, (24 * 1024 / sizeof(Account))> Account_dat;
public:
    //debug：构造时要创建管理员
    AccountSystem() : Account_dat("AccountHead.dat", "AccountBody.dat") 
    {
        Account boss;
        std::strcpy(boss.UserID, "root");
        std::strcpy(boss.Password, "sjtu");
        boss.privilege = 7;
        //debug：只在第一次运行时创建root
        if (std::strlen(Account_dat.Find(boss).UserID) == 0) Account_dat.Insert(boss);
    }

    //没有找到时返回空
    Account Find(const std::string& user_id);
    void AddandRegister(const Account& new_account);
    //只用于修改这个一步
    void Passwd(const Account& account, const std::string& new_passwd);
    void Delete(const std::string& userid);
};
//每次取出24KiB
