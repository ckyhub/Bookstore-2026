#include <unordered_map>
#include <cstring>
#include <string>
#include <iostream>
#include <iomanip>
#include "Program.hpp"
#include "utils/Error.hpp"
#include "utils/Validator.hpp"
#include "Library.hpp"
#include "Log.hpp"

using namespace validator;

//debug: unifiy money changes
long long doubleTolonglong(std::string& s)
{
    //debug：size_t不能先减再判
    if (s.size() >= 2 && s[s.size() - 2] == '.')
    {
        s.erase(s.end() - 2);
        return std::stoll(s, nullptr, 10) * 10;
    }
    if (s.size() >= 3 && s[s.size() - 3] == '.')
    {
        s.erase(s.end() - 3);
        return std::stoll(s, nullptr, 10);
    }
    else return std::stoll(s, nullptr, 10) * 100;
}

void Program::AddOperationRecord(const char* userid, const char* thing)
{
    //创建新的记录
    OperationRecord operation_record;
    std::strcpy(operation_record.UserID, userid);
    std::strcpy(operation_record.things, thing);
    //写入文件
    log.AddOperationRecord(operation_record);
}
void Program::AddEmployeeRecord(const char* userid, const char* thing)
{
    //创建新的记录
    OperationRecord employee_record;
    std::strcpy(employee_record.UserID, userid);
    std::strcpy(employee_record.things, thing);
    //写入文件
    log.AddEmployeeRecord(employee_record);
}

std::unordered_map<std::string, std::pair<int, int>> tran{
    {"su", {0, 0}}, 
    {"logout", {1, 1}}, 
    {"register", {2, 0}}, 
    {"passwd", {3, 1}},
    {"useradd", {4, 3}}, 
    {"delete", {5, 7}}, 
    {"show", {6, 1}}, 
    {"buy", {7, 1}}, 
    {"select", {8, 3}}, 
    {"modify", {9, 3}}, 
    {"import", {10, 3}}, 
    {"show finance", {11, 7}},
    {"log", {12, 7}}, 
    {"report finance", {13, 7}},
    {"report employee", {14, 7}},
    {"quit", {15, 0}},
    {"exit", {16, 0}}};//<指令编号， 最低权限>

void Program::execute(Scanner &scanner)
{
    //取出指令
    std::string instruct = scanner.nextToken();
    if (instruct == "report") instruct += scanner.nextToken();
    if (instruct == "show") 
    {
        std::string tmp = scanner.peeknext();
        //debug：漏了空格
        if (tmp == "finance") instruct += " " + scanner.nextToken();
    }

    //判断指令是否合法
    if (tran.find(instruct) == tran.end()) throw Invalid();
    std::pair<int, int> num = tran[instruct];

    //取出当前的session
    Session current_session = loginstack.PeekBack();

    //检查权限
    if (num.second > current_session.account.privilege) throw Invalid();

    //分派指令
    switch (num.first)
    {
        case 0 : Su(scanner); break;
        case 1 : Logout(scanner); break;
        case 2 : Register(scanner); break;
        case 3 : Passwd(scanner); break;
        case 4 : Useradd(scanner); break;
        case 5 : Delete(scanner); break;
        case 6 : Show(scanner); break;
        case 7 : Buy(scanner); break;
        case 8 : Select(scanner); break;
        case 9 : Modify(scanner); break;
        case 10: Import(scanner); break;
        case 11: ShowFinance(scanner); break;
        case 12: log.LogAll(); break;
        case 13: ReportFinance(scanner); break;
        case 14: ReportEmploee(scanner); break;
        case 15: 
        case 16: 
        {
            scanner.expectedEnd();
            throw ExitOrQuit{}; 
        }
    }
}

void Program::Su(Scanner& scanner)
{
    //进一步解析指令并检查
    std::string tmp1, tmp2;
    tmp1 = scanner.nextToken(); checkIDandPasswd(tmp1);
    tmp2 = scanner.nextToken(); checkIDandPasswd(tmp2);
    scanner.expectedEnd();

    //检查uerid是否为空
    if (tmp1.size() == 0) 
        throw Invalid{};

    //查找账户是否存在
    Account login_account =  account_system.Find(tmp1);
    if (std::strlen(login_account.UserID) == 0) throw Invalid{};

    Session current_session = loginstack.PeekBack();
    //检查是否输入了密码
    if (tmp2.size() == 0)
    {
        //检查权限是否允许不输入密码
        if (current_session.account.privilege <= login_account.privilege) throw Invalid{};
    }
    //检查密码是否正确
    else if (std::strcmp(login_account.Password, tmp2.data()) != 0)
        throw Invalid{};

    //成功登录
    Session new_session{login_account, std::nullopt};
    loginstack.Substitute(new_session);

    //记录操作
    if (current_session.account.privilege == 0)
        AddOperationRecord("An unknown visiter", "substituted an account");
    else AddOperationRecord(current_session.account.UserID, "substituted an account");
    //如果是员工，记录员工操作
    if (current_session.account.privilege == 3)
        AddEmployeeRecord(current_session.account.UserID, "substituted an account");
}
void Program::Logout(Scanner& scanner)
{
    scanner.expectedEnd();
    loginstack.LogOut();

    //记录操作
    Session current_session = loginstack.PeekBack();
    AddOperationRecord(current_session.account.UserID, "loged out");
    //如果是员工，记录员工操作
    if (current_session.account.privilege == 3)
        AddEmployeeRecord(current_session.account.UserID, "loged out");
}
void Program::Register(Scanner& scanner)
{
    //进一步解析指令并检查
    std::string tmp1, tmp2, tmp3;
    tmp1 = scanner.nextToken(); checkIDandPasswd(tmp1);
    tmp2 = scanner.nextToken(); checkIDandPasswd(tmp2);
    tmp3 = scanner.nextToken(); checkUsername(tmp3);
    scanner.expectedEnd();

    //检查uerid, password, username是否为空
    if (tmp1.size() == 0 || tmp2.size() == 0 || tmp3.size() == 0) 
        throw Invalid{};

    //构建新的账号
    Account new_account;
    std::strcpy(new_account.UserID, tmp1.data());
    std::strcpy(new_account.Password, tmp2.data());
    std::strcpy(new_account.Username, tmp3.data());
    new_account.privilege = 1;

    //传给两个指令共用的接口
    account_system.AddandRegister(new_account);

    //记录操作
    Session current_session = loginstack.PeekBack();
    if (current_session.account.privilege == 0)
        AddOperationRecord("An unknown visiter", "registered an account");
    else AddOperationRecord(current_session.account.UserID, "registered an account");
    //如果是员工，记录员工操作
    if (current_session.account.privilege == 3)
        AddEmployeeRecord(current_session.account.UserID, "registered an account");
}
void Program::Passwd(Scanner& scanner)
{
    //进一步解析指令并检查
    std::string tmp1, tmp2, tmp3;
    tmp1 = scanner.nextToken(); checkIDandPasswd(tmp1);
    tmp2 = scanner.nextToken(); checkIDandPasswd(tmp2);
    tmp3 = scanner.nextToken(); checkIDandPasswd(tmp3);
    scanner.expectedEnd();

    //检查uerid, password是否为空
    if (tmp1.size() == 0 || tmp2.size() == 0) 
        throw Invalid{};

    //查找账户是否存在
    Account modify_account =  account_system.Find(tmp1);
    if (std::strlen(modify_account.UserID) == 0) throw Invalid{};

    //检查是否输入了密码
    if (tmp3.size() == 0)
    {
        //检查权限是否允许不输入密码
        Session current_session = loginstack.PeekBack();
        if (current_session.account.privilege != 7) throw Invalid{};
    }

    //检查密码是否正确
    else if (std::strcmp(modify_account.Password, tmp2.data()) != 0)
        throw Invalid{};

    //更新密码
    account_system.Passwd(modify_account, (tmp3.size() == 0) ? tmp2 : tmp3);

    //记录操作
    Session current_session = loginstack.PeekBack();
    AddOperationRecord(current_session.account.UserID, "changed a password");
    //如果是员工，记录员工操作
    if (current_session.account.privilege == 3)
        AddEmployeeRecord(current_session.account.UserID, "changed a password");
}
void Program::Useradd(Scanner& scanner)
{
    //进一步解析指令并检查
    std::string tmp1, tmp2, tmp3, tmp4;
    tmp1 = scanner.nextToken(); checkIDandPasswd(tmp1);
    tmp2 = scanner.nextToken(); checkIDandPasswd(tmp2);
    tmp3 = scanner.nextToken(); checkPrivilege(tmp3);
    tmp4 = scanner.nextToken(); checkUsername(tmp4);
    scanner.expectedEnd();

    //检查uerid, password, privilege, username是否为空
    if (tmp1.size() == 0 || tmp2.size() == 0 || tmp3.size() == 0 || tmp4.size() == 0) 
        throw Invalid{};

    //检查当前权限是否大于要创建的账户的权限
    Session current_session = loginstack.PeekBack();
    if (current_session.account.privilege <= (tmp3[0] - '0')) throw Invalid{};

    //构造新的account
    Account new_account;
    std::strcpy(new_account.UserID, tmp1.data());
    std::strcpy(new_account.Password, tmp2.data());
    new_account.privilege = (tmp3[0] - '0');
    std::strcpy(new_account.Username, tmp4.data());

    //传给两个指令共用的接口
    account_system.AddandRegister(new_account);

    //记录操作
    AddOperationRecord(current_session.account.UserID, "added a user");
    //如果是员工，记录员工操作
    if (current_session.account.privilege == 3)
        AddEmployeeRecord(current_session.account.UserID, "added a user");
}
void Program::Delete(Scanner& scanner)
{
    //进一步解析指令并检查
    std::string tmp1;
    tmp1 = scanner.nextToken(); checkIDandPasswd(tmp1);
    scanner.expectedEnd();

    //检查uerid是否为空
    if (tmp1.size() == 0) 
        throw Invalid{};

    //检查账户是否已登录
    if (loginstack.HasID(tmp1)) throw Invalid{};

    //传给接口，尝试删除
    account_system.Delete(tmp1);

    //记录操作
    Session current_session = loginstack.PeekBack();
    AddOperationRecord(current_session.account.UserID, "delete a user");
}

void Program::Show(Scanner& scanner)
{
    //进一步解析指令并检查
    std::pair<int, std::string> tmp;
    tmp = scanner.readAttached();
    scanner.expectedEnd();

    //如果无附加参数
    if (tmp.first == 0)
    {
        library.AllList();
        return;
    }

    //如果是ISBN查找
    if (tmp.first == 1)
    {
        //检查ISBN是否合法
        checkISBN(tmp.second);
        //检查ISBN是否存在
        ISBNrecord target = library.ISBNFind(tmp.second);
        if (std::strlen(target.ISBN) == 0) std::cout << '\n';
        //正常输出
        else 
        {
            Book book = library.readBook(target.offset);
            //转换int到固定精度的浮点数
            double price = 1.0 * book.Price / 100;
            std::cout << book.ISBN << '\t' 
                      << book.BookName << '\t'
                      << book.Author << '\t'
                      << book.Keyword << '\t'
                      << std::fixed << std::setprecision(2) << price << std::defaultfloat << '\t'
                      << book.Quantity << '\n';
        }

        return;
    }

    //其他方式查找
    //检查附加参数内容是否合法
    if (tmp.first == 2 || tmp.first == 3) checkNameandAuthor(tmp.second);
    if (tmp.first == 4) checkSingleKeyword(tmp.second);
    
    //debug:先判断再传入接口
    //如果输入了price操作失败
    if (tmp.first == 5) throw Invalid{};

    //检查之后传给统一list接口
    library.NAKlist(tmp);

    //记录操作
    Session current_session = loginstack.PeekBack();
    AddOperationRecord(current_session.account.UserID, "searched books");
    //如果是员工，记录员工操作
    if (current_session.account.privilege == 3)
        AddEmployeeRecord(current_session.account.UserID, "searched books");
}
void Program::Buy(Scanner& scanner)
{
    //进一步解析指令并检查
    std::string tmp1, tmp2;
    tmp1 = scanner.nextToken(); checkISBN(tmp1);
    tmp2 = scanner.nextToken(); checkQuantityandCount(tmp2);
    scanner.expectedEnd();

    //检查是否为空
    if (tmp1.size() == 0) throw Invalid{};
    if (tmp2.size() == 0) throw Invalid{};

    //转换数字并检查是否合法
    long long quantity = std::stoll(tmp2, nullptr, 10);
    //debug: 检查是否超出范围
    if (quantity > 2147483647 ) throw Invalid{};
    if (quantity <= 0) throw Invalid{};

    //检查是否有符合的书
    ISBNrecord target = library.ISBNFind(tmp1);
    if (std::strlen(target.ISBN) == 0) throw Invalid{};

    //检查之后传入接口
    long long income = library.Buy(target.offset, quantity);
    //记录金额
    log.RecordMoney(income);

    //记录操作
    Session current_session = loginstack.PeekBack();
    AddOperationRecord(current_session.account.UserID, "buy books");
    //如果是员工，记录员工操作
    if (current_session.account.privilege == 3)
        AddEmployeeRecord(current_session.account.UserID, "buy books");
}
void Program::Select(Scanner& scanner)
{
    //进一步解析指令并检查
    std::string tmp1;
    tmp1 = scanner.nextToken(); checkISBN(tmp1);
    scanner.expectedEnd();
    //检查ISBN是否为空
    if (tmp1.size() == 0) throw Invalid{};

    //如果是游客则操作失败
    Session current_session = loginstack.PeekBack();
    if (current_session.account.privilege == 0) throw Invalid{};

    //查找ISBN
    ISBNrecord target = library.ISBNFind(tmp1);
    int new_offset;
    //如果不存在
    if (std::strlen(target.ISBN) == 0) new_offset = library.AddISBN(tmp1);
    //如果存在
    ISBNrecord result = library.ISBNFind(tmp1);
    new_offset = result.offset;
    //更新session
    current_session.selected_book = new_offset;
    loginstack.LogOut();
    loginstack.Substitute(current_session);

    //记录操作
    AddOperationRecord(current_session.account.UserID, "selected a book");
    //如果是员工，记录员工操作
    if (current_session.account.privilege == 3)
        AddEmployeeRecord(current_session.account.UserID, "selected a book");
}
void Program::Modify(Scanner& scanner)
{
    //检查是否有书选中
    Session current_session = loginstack.PeekBack();
    if (!current_session.selected_book.has_value()) throw Invalid{};

    //进一步解析指令并检查
    std::vector<std::pair<int, std::string>> tmp;
    while (!scanner.isAtEnd())
    {
        std::pair<int, std::string> parameter = scanner.readAttached();
        //debug：忘了push_back
        tmp.push_back(parameter);
    }
    //检查是否至少有一个参数
    if (tmp.empty()) throw Invalid{};

    //检查参数是否合法，是否重复，(是否为空已在readAttached里面检查)
    std::vector<bool> has(6, false);
    for (size_t i = 0; i < tmp.size(); ++i)
    {
        //检查是否重复
        if (has[tmp[i].first]) throw Invalid{};
        has[tmp[i].first] = true;
        //检查是否合法
        if (tmp[i].first == 1) checkISBN(tmp[i].second);
        if (tmp[i].first == 2 || tmp[i].first == 3) checkNameandAuthor(tmp[i].second);
        if (tmp[i].first == 4) checkMultileKeyword(tmp[i].second);
        if (tmp[i].first == 5) checkPriceandTotalCost(tmp[i].second);
    }

    //修改图书复制本的信息
    Book old_book = library.readBook(current_session.selected_book.value());
    Book modified_book = old_book;
    for (size_t i = 0; i < tmp.size(); ++i)
    {
        if (tmp[i].first == 1) 
        {
            //debug：不能改成已有的ISBN
            if (std::strlen(library.ISBNFind(tmp[i].second).ISBN) != 0)
                throw Invalid{};
            //更新modified_book
            std::strcpy(modified_book.ISBN, tmp[i].second.data());
        }
        if (tmp[i].first == 2) 
            std::strcpy(modified_book.BookName, tmp[i].second.data());
        if (tmp[i].first == 3)
            std::strcpy(modified_book.Author, tmp[i].second.data());
        if (tmp[i].first == 4) 
            std::strcpy(modified_book.Keyword, tmp[i].second.data());
        if (tmp[i].first == 5) 
        {
            std::string price = tmp[i].second;
            modified_book.Price = doubleTolonglong(price);
        }
    }

    //传入统一修改接口(其中会切割keyword并检查是否有重复段)
    library.Modify(old_book, modified_book);

    //记录操作
    AddOperationRecord(current_session.account.UserID, "modified a book");
    //如果是员工，记录员工操作
    if (current_session.account.privilege == 3)
        AddEmployeeRecord(current_session.account.UserID, "modified a book");
}
void Program::Import(Scanner& scanner)
{
    //检查是否选中了书
    Session current_session = loginstack.PeekBack();
    if (!current_session.selected_book.has_value()) throw Invalid{};

    //进一步解析指令并检查
    std::string tmp1, tmp2;
    tmp1 = scanner.nextToken(); checkQuantityandCount(tmp1);
    tmp2 = scanner.nextToken(); checkPriceandTotalCost(tmp2);
    scanner.expectedEnd();

    //检查是否为空
    if (tmp1.size() == 0) throw Invalid{};
    if (tmp2.size() == 0) throw Invalid{};

    //转换为int, 并检查是正数
    long long quantity = std::stoll(tmp1, nullptr, 10);
    if (quantity > 2147483647 ) throw Invalid{};
    //debug: 怎么又溢出了
    long long totalcost = doubleTolonglong(tmp2);
    if (quantity <= 0) throw Invalid{};
    if (totalcost <= 0) throw Invalid{};

    //传给相应的接口
    library.Import(quantity, current_session.selected_book.value());

    //记录进货金额
    log.RecordMoney(-totalcost);

    //记录操作
    AddOperationRecord(current_session.account.UserID, "imported some books");
    //如果是员工，记录员工操作
    if (current_session.account.privilege == 3)
        AddEmployeeRecord(current_session.account.UserID, "imported some books");
}

void Program::ShowFinance(Scanner& scanner)
{
    //进一步解析指令并检查
    std::string tmp1;
    tmp1 = scanner.nextToken(); checkQuantityandCount(tmp1);
    scanner.expectedEnd();
    //count 为空时输出所有
    if (tmp1.size() == 0) {log.ShowFinance(0); return;}

    //转换为int
    long long count = std::stoll(tmp1, nullptr, 10);
    if (count > 2147483647 ) throw Invalid{};
    //count == 0特殊处理
    if (count == 0) {std::cout << '\n'; return;}

    //传入相应接口
    log.ShowFinance(count);
}
void Program::ReportFinance(Scanner& scanner)
{
    log.ReportFinance();
}
void Program::ReportEmploee(Scanner& scanner)
{
    log.ReportEmploee();
}
