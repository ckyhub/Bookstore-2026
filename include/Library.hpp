#pragma once
#include "UnrolledLinkedList.hpp"

struct Book
{
    char ISBN[21], BookName[61], Author[61];
    char Keyword[61];
    //debug: 库存累加会爆int
    long long Quantity;
    //金额有关数据全部乘以100
    //debug: 怎么又溢出了
    long long Price, TotalCost;
};
struct ISBNrecord
{
    char ISBN[21];
    int offset;
};
struct NAKRecord
{
    char NAK[61], ISBN[21];
    int offset;
    NAKRecord(const std::string& nak, const std::string& isbn, int coordinate = -1);
    NAKRecord() = default;
};

bool ISBNless(const ISBNrecord& a, const ISBNrecord& b);
//Name, Author, Keyword unified compare function
bool NAKLess(const NAKRecord& a, const NAKRecord& b);

class Library
{
private:
    ULLfilePart<Book> Books_dat;

    ULLfile<ISBNrecord, ISBNless, (24 * 1024) / sizeof(ISBNrecord)> ISBNIndex_dat;
    ULLfile<NAKRecord, NAKLess, (24 * 1024) / sizeof(NAKRecord)> NameIndex_dat;
    ULLfile<NAKRecord, NAKLess, (24 * 1024) / sizeof(NAKRecord)> AuthorIndex_dat;
    ULLfile<NAKRecord, NAKLess, (24 * 1024) / sizeof(NAKRecord)> KeywordIndex_dat;

public:
    Library() : Books_dat("Books.dat"), 
                ISBNIndex_dat("ISBNIndexHead.dat", "ISBNIndexBody.dat"), 
                NameIndex_dat("NameIndexHead.dat", "NameIndexBody.dat"), 
                AuthorIndex_dat("AuthorIndexHead.dat", "AuthorIndexBody.dat"), 
                KeywordIndex_dat("KeywordIndexHead.dat", "KeywordIndexBody.dat") {}

    //没有找到时返回空
    ISBNrecord ISBNFind(const std::string& ISBN);
    Book readBook(int offset);
    void NAKlist(std::pair<int, std::string>);
    void AllList();
    long long Buy(int offset, int quantity);
    int AddISBN(const std::string& isbn);
    void Modify(const Book& old_book, Book& modified_book);
    void Import(int quantity, int offset);
};


