#include <iomanip>
#include <iostream>
#include "Log.hpp"
#include "utils/Error.hpp"

void Log::ShowFinance(int count)
{
    //查询总记录数量
    int end_offset = Finance_dat.get_end();
    int totalcnt = end_offset / sizeof(FinanceRecord);
    //检查Count大于历史交易总笔数
    if (count > totalcnt) throw Invalid{};

    FinanceRecord target_record;
    //没有一条记录
    if (totalcnt == 0)
    {
        std::cout << "+ " << "0.00" << " - " << "0.00" << '\n';
        return;
    }

    //debug：最近count笔要用前缀和相减
    int target_offset = end_offset - sizeof(FinanceRecord);
    Finance_dat.read(target_record, target_offset);
    if (count > 0 && count < totalcnt)
    {
        FinanceRecord old_record;
        Finance_dat.read(old_record, target_offset - count * sizeof(FinanceRecord));
        target_record.total_income -= old_record.total_income;
        target_record.total_outcome -= old_record.total_outcome;
    }
    //输出记录
    //debug: 转成double会丢精度
    long long income = target_record.total_income;
    long long outcome = target_record.total_outcome;
    std::cout << "+ " << income / 100 << '.' << std::setfill('0') << std::setw(2) << income % 100
              << " - " << outcome / 100 << '.' << std::setw(2) << outcome % 100 << '\n';
}
void Log::RecordMoney(long long money)
{
    FinanceRecord new_record{0, 0};
    int end_offset = Finance_dat.get_end();

    //如果记录本还是为空
    if (end_offset == 0) 
    {
        if (money > 0) new_record.total_income = money;
        if (money < 0) new_record.total_outcome = (-money);
    }
    else
    {
        //复制上一条记录
        Finance_dat.read(new_record, end_offset - sizeof(FinanceRecord));
        if (money > 0) new_record.total_income += money;
        if (money < 0) new_record.total_outcome += (-money);
    }
    
    //写入记录本
    Finance_dat.write(new_record);
}
void Log::ReportFinance()
{
    //查询总记录数量
    int end_offset = Finance_dat.get_end();
    int totalcnt = end_offset / sizeof(FinanceRecord);

    //如果是空的话
    if (totalcnt == 0) 
    {
        std::cout << "No money in, no money out." << '\n';
        return;
    }
    //按照时间顺序输出总额
    FinanceRecord target_record;
    for (size_t i = 0; i < totalcnt; ++i)
    {
        Finance_dat.read(target_record, i * sizeof(FinanceRecord));
        //输出记录
        //debug: 同上
        long long income = target_record.total_income;
        long long outcome = target_record.total_outcome;
        std::cout << i << "th times: "
                << "+ " << income / 100 << '.' << std::setfill('0') << std::setw(2) << income % 100
                << " - " << outcome / 100 << '.' << std::setw(2) << outcome % 100 << '\n';
    }
}
void Log::ReportEmploee()
{
    //查询总记录数量
    int end_offset = EmployeeWork_dat.get_end();
    int totalcnt = end_offset / sizeof(OperationRecord);

    //如果是空的
    if (totalcnt == 0) 
    {
        std::cout << "They are all touching fish!" << '\n';
        return;
    }
    //按照时间顺序输出
    OperationRecord target_record;
    for (size_t i = 0; i < totalcnt; ++i)
    {
        EmployeeWork_dat.read(target_record, i * sizeof(OperationRecord));
        //输出记录
        std::cout << "man: " << target_record.UserID << '\t' << "did: " << target_record.things << '\n';
    }
}
void Log::LogAll()
{
    std::cout << "----------operation log----------" << '\n';
    //查询总记录数量
    int end_offset = OperationHistory_dat.get_end();
    int totalcnt = end_offset / sizeof(OperationRecord);

    //如果是空的
    if (totalcnt == 0) 
    {
        std::cout << "Nobody came, what a poor bookstore!" << '\n';
        return;
    }
    //按照时间顺序输出
    OperationRecord target_record;
    for (size_t i = 0; i < totalcnt; ++i)
    {
        OperationHistory_dat.read(target_record, i * sizeof(OperationRecord));
        //输出记录
        std::cout << "guy: " << target_record.UserID << '\t' << "did: " << target_record.things << '\n';
    }

    std::cout << "----------finance log----------" << '\n';
    ReportFinance();
}
void Log::AddOperationRecord(OperationRecord& record)
{
    OperationHistory_dat.write(record);
}
void Log::AddEmployeeRecord(OperationRecord& record)
{
    EmployeeWork_dat.write(record);
}
