#pragma once
#include "Scanner.hpp"
#include "LoginStack.hpp"
#include "Account.hpp"
#include "Library.hpp"
#include "Log.hpp"


class Program
{
private:
    LoginStack loginstack;

    AccountSystem account_system;
    Library library;
    Log log;
    void AddOperationRecord(const char* userid, const char* thing);
    void AddEmployeeRecord(const char* userid, const char* thing);

    void Su(Scanner& scanner);
    void Logout(Scanner& scanner);
    void Register(Scanner& scanner);
    void Passwd(Scanner& scanner);
    void Useradd(Scanner& scanner);
    void Delete(Scanner& scanner);

    void Show(Scanner& scanner);
    void Buy(Scanner& scanner);
    void Select(Scanner& scanner);
    void Modify(Scanner& scanner);
    void Import(Scanner& scanner);

    void ShowFinance(Scanner& scanner);
    void ReportFinance(Scanner& scanner);
    void ReportEmploee(Scanner& scanner);
public:
    Program() : loginstack(), account_system(), library(), log() {}

    //命令执行的统一接口
    void execute(Scanner &scanner);
};