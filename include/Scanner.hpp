#pragma once
#include <string>
#include "../include/LoginStack.hpp"
    

class Scanner
{
private:
    std::string line;
    size_t position;

public:
    Scanner(std::string input) : line(input), position(0) {}
    Scanner() = default;

    void skipSpace();//要考虑一个空格都没有的情况
    std::string nextToken();
    std::string peeknext();
    //从position在'"'开始读
    std::string readQuotedToken();
    //读入一个完整的附加参数
    std::pair<int, std::string> readAttached();

    bool isAtEnd();
    void expectedEnd();
};