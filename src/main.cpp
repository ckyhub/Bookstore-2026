#include <string>
#include <iostream>

#include "../include/Program.hpp"
#include "../include/Scanner.hpp"
#include "../include/utils/Error.hpp"

int main()
{
    Program program;

    std::string line;
    while (std::getline(std::cin, line, '\n'))
    {
        try {
        //每次临时初始化一个scanner
        Scanner scanner(line);
        //跳过行首空格
        scanner.skipSpace();
        //如果只有空格就下一行
        if (scanner.isAtEnd()) continue;
        //统一执行接口
        program.execute(scanner);
        } 


        catch (const Invalid& i) 
        {
            std::cout << "Invalid\n";
        }
        catch (const ExitOrQuit& e) 
        {
            break;
        }
    }

    //write back NodeHead

    return 0;
}