#include <string>
#include "Scanner.hpp"
#include "utils/Error.hpp"

void Scanner::skipSpace()
{
    if (line.empty()) return;
    while (line[position] == ' ' && position < line.size()) ++position;
}

std::string Scanner::peeknext()
{
    if (isAtEnd()) return "";
    auto end = position;
    while (end < line.size() && line[end] != ' ') ++end;
    return line.substr(position, end - position);
}

std::string Scanner::nextToken()
{
    if (isAtEnd()) return "";
    auto start = position;
    while (position < line.size() && line[position] != ' ') ++position;
    std::string tmp = line.substr(start, position - start);
    skipSpace();
    return tmp;
}
std::string Scanner::readQuotedToken()
{
    //如果为空，直接抛出错误
    if (isAtEnd()) throw Invalid{};

    //检查是否有第一个引号
    if (line[position] != '"') throw Invalid{};
    //从第一个有效字符开始读入
    ++position;
    auto start = position;
    //debug: 引号里面不能有空格
    while (position < line.size() && line[position] != '"' && line[position] != ' ') ++position;
    //检查是否有最后一个引号
    if (line[position] != '"') throw Invalid{};
    //debug：substr第二个参数是长度，读完跳过空格
    std::string tmp = line.substr(start, position - start);
    ++position;
    //检查各个参数之间是否有空格
    if (!isAtEnd() && line[position] != ' ') throw Invalid{};
    skipSpace();
    return tmp;
}
std::pair<int, std::string> Scanner::readAttached()
{
    //如果已经到了行末，直接返回空
    if (isAtEnd()) return {0, ""};

    //检查首字符是不是'-'
    if (line[position] != '-') throw Invalid{};
    ++position;

    //读入=之前的提示符
    auto start = position;
    while (position < line.size() && line[position] != '=') ++position;
    std::string kind = line.substr(start, position - start);
    int pairx;
    if (kind == "ISBN") pairx = 1;
    else if (kind == "name") pairx = 2;
    else if (kind == "author") pairx = 3;
    else if (kind == "keyword") pairx = 4;
    else if (kind == "price") pairx = 5;
    else throw Invalid{};
    
    //检查提示词之后有没有'='
    if (isAtEnd() || line[position] != '=') throw Invalid{};
    ++position;

    //检查是否有附加参数内容
    if (isAtEnd()) throw Invalid{};
    //读入附加参数内容
    std::string pairy;
    //读入ISBN或者price
    if (pairx == 1 || pairx == 5) pairy = nextToken();
    //读入其他类型
    else pairy = readQuotedToken();
    //检查是否为空
    if (pairy.size() == 0) throw Invalid{};

    return {pairx, pairy};
}

bool Scanner::isAtEnd() {if (position >= line.size()) return true; return false;}
void Scanner::expectedEnd() {if (!isAtEnd()) throw Invalid();}

