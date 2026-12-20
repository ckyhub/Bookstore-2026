#pragma once
#include "UnrolledLinkedList.hpp"

struct FinanceRecord
{
    long long total_income;
    long long total_outcome;
};
struct OperationRecord
{
    char UserID[31];
    char things[31];
};

class Log
{
private:
    ULLfilePart<FinanceRecord> Finance_dat;
    ULLfilePart<OperationRecord> EmployeeWork_dat;
    ULLfilePart<OperationRecord> OperationHistory_dat;

public:
    Log() : Finance_dat("Finance.dat"), 
            EmployeeWork_dat("EmployeeWork.dat"), 
            OperationHistory_dat("OperationHistory.dat") {}
            
    //count == 0表示全部输出，需要检查Count 大于历史交易总笔数
    void ShowFinance(int count); 
    //money > 0表示income，money < 0表示outcome
    void RecordMoney(long long money);
    void ReportFinance();
    void ReportEmploee();
    void LogAll();
    void AddOperationRecord(OperationRecord&);
    void AddEmployeeRecord(OperationRecord&);
};
