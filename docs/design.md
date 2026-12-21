设计手写原图见仓库written-notes-design.pdf

**项目名称**　Bookstore 书店管理系统  
**作者**　程康业

## 1. 程序功能与主体逻辑

### 程序功能

书店管理系统分为帐户、图书和日志三个部分。游客可以注册、登录，客户可以查书、购书，员工还可以创建帐户、录入和修改图书、进货。店主拥有员工的全部权限，还可以删除帐户、查收支、查看员工的工作情况和系统日志。

### 主体逻辑

`main.cpp` 用 `while (true)` 的 `try-catch` 循环，每次处理一行指令。

1. 用 `Scanner` 读取一行指令，检查格式。
2. 看 `LoginStack` 栈顶的 `LoginSession`，确定当前用户和权限。栈为空时按游客处理。
3. 根据指令调用用户类中对应的操作。登录成功就把新的会话压入栈，注销时弹出栈顶，回到上一层会话。
4. 指令格式非法、权限不够或操作失败时，捕获异常，输出一行 `Invalid`，继续读下一行。

以购书为例，`Library` 先根据 ISBN 在 `ISBNIndex.dat` 中查到 offset，再到 `Books.dat` 中读出这本书的信息。库存足够时扣减库存，由 `Log` 记录这笔收入，最后输出购书总金额。

读到 EOF 或执行 `quit`、`exit` 时跳出循环，将各个块状链表的 `NodeHead` 列写回对应的文件。

## 2. 代码文件结构

```text
Bookstore-2026-main/
├── CMakeLists.txt                CMake 构建配置
├── src/
│   ├── main.cpp                  逐行读取指令，调用 Program::execute 并处理异常
│   ├── Program.cpp               检查权限，分派指令，协调帐户、图书和日志操作
│   ├── Scanner.cpp               读取指令中的单词、引号内文本和附加参数
│   ├── LoginStack.cpp            维护嵌套登录状态，查询帐户是否已登录
│   ├── Account.cpp               查找、创建和删除帐户，修改密码
│   ├── Library.cpp               管理图书、库存和四种检索索引
│   └── Log.cpp                   记录收支和操作，生成报表
└── include/
    ├── Program.hpp               声明 Program 和各条指令的处理函数
    ├── Scanner.hpp               声明 Scanner 的指令读取接口
    ├── LoginStack.hpp            定义 Session 和 LoginStack，保存每层选中的图书
    ├── Account.hpp               定义帐户记录 Account 和帐户系统 AccountSystem
    ├── Library.hpp               定义图书、索引记录和图书管理类 Library
    ├── Log.hpp                   定义财务记录、操作记录和日志类 Log
    ├── UnrolledLinkedList.hpp    实现文件读写模板 ULLfilePart 和块状链表模板 ULLfile
    └── utils/
        ├── Error.hpp             定义 Invalid 和 ExitOrQuit 两种异常
        └── Validator.hpp         检查帐户、图书、数量和金额等参数的格式
```

## 3. 功能结构图

```text
main.cpp
├── Scanner
├── Program
|   |--LoginStack
│   |--AccountSystem
    |   |--Account_dat
    |--Library
    |   |--Books_dat
    |   |--ISBNIndex_dat
    |   |--NameIndex_dat
    |   |--AuthorIndex_dat
    |   |--KeywordIndex_dat
    |--Log
    |   |--Finance_dat
    |   |--EmployeeWork_dat
    |   |--OperationHistory_dat
```

## 4. 类和结构体

内存除了 `main.cpp` 之外还有这几个文件。

1. `Visiter.hpp`　游客类
2. `Customer.hpp`　客户类
3. `Employee.hpp`　员工类
4. `Boss.hpp`　店主类

以上四个类从上到下是继承关系，各个类有对应的可用操作（指令）。

5. `LoginStack.hpp`　用 `std::vector` 实现的登录栈，数组里面存放了 `LoginSession` 的结构体。
6. `UnrolledLinkedList.hpp`　外存几个块状链表文件的类模板，支持类似第二题的块状链表文件操作（部分复用第二题的代码）。
7. `Scanner.hpp`　一行的指令扫描类，处理输入的读取与非法格式的识别。

还有三个对应于官方要求文档的系统型类。

8. `Library.hpp`　处理与外存图书文件相关的操作。
9. `Log.hpp`　处理与外存日志文件相关的操作。
10. `Account.hpp`　处理与外存帐户文件相关的操作。//modified

## 5. 外存设计

外存一共存 9 个文件。

1. `Books.dat`　顺序存放每本书的完整结构体信息。
2. `ISBNIndex.dat`　存放 ISBN 到对应的书在 `Books.dat` 中的 offset 的键值对。
3. `NameIndex.dat`　（书名，ISBN）到 offset 的键值对。
4. `AuthorIndex.dat`　（作者名，ISBN）到 offset 的键值对。
5. `KeywordIndex.dat`　（单个关键词，ISBN）到 offset 的键值对。

第 2 到第 5 个文件都用块状链表的结构，按照如上顺序排列。文件头存放 `NodeHead` 列，在程序开始的时候直接读入 `NodeHead` 列，在内存中修改，程序结束时再写入对应的文件。//修改：各分成两个文件（Body and head）

6. `Accout.dat`　按照 UserID 排序，存放所有帐户（不包括游客）的完整信息，结构与第 2 到第 5 个文件类似。
7. `Finance.dat`　存放每次交易的财务信息，按照时间排列。
8. `EmployeeWork.dat`　存放员工的操作信息，按照时间排序。
9. `OperationHistory.dat`　存放所有操作信息，按照时间排序。

## 6. 修订记录

2026-12-14 first edition
2026-12-15 modify design.md（add some .cpp）
2026-12-15 split .dat
2026-12-18 modify system class functions
2026-12-19 add Program.hpp & Program.cpp, delete four user files
2026-12-21 add include/utils/validator.hpp to ease src/program.cpp