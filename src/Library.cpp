#include "../include/Library.hpp"
#include "../include/utils/Error.hpp"
#include <iostream>
#include <iomanip>
#include <unordered_set>
#include <cstring>
#include <vector>
#include <string_view>

bool ISBNless(const ISBNrecord& a, const ISBNrecord& b)
{
    if (std::strcmp(a.ISBN, b.ISBN) == -1) return true;
    return false;
}
bool NameLess(const NAKRecord& a, const NAKRecord& b)
{
    int namecmp = std::strcmp(a.NAK, b.NAK);
    int isbncmp = std::strcmp(a.ISBN, b.ISBN);
    if (namecmp == -1) return true;
    if (namecmp == 1) return false;
    if (isbncmp == -1) return true;
    return false;
}
struct NAKpeek
{
    bool operator()(const NAKRecord& opt, const NAKRecord& index) const
    {
        if (std::strcmp(opt.NAK, index.NAK) == 0) return true;
        return false;
    }
};
std::vector<std::string> splitByPipe(std::string_view sv) {
    std::vector<std::string> result;
    size_t start = 0;

    while (true) {
        size_t pos = sv.find('|', start);
        if (pos == std::string_view::npos) {
            if (start < sv.size()) {
                result.emplace_back(sv.data() + start, sv.size() - start);
            }
            break;
        }
        result.emplace_back(sv.data() + start, pos - start);
        start = pos + 1;
    }
    return result;
}
bool hasSame(const std::vector<std::string>& keyword)
{
    std::unordered_set<std::string> copy;
    copy.reserve(keyword.size());

    for (size_t i = 0; i < keyword.size(); ++i)
    {
        copy.insert(keyword[i]);
        if (copy.size() < i + 1) return true;
    }

    return false;
}

ISBNrecord Library::ISBNFind(const std::string& ISBN)
{
    ISBNrecord tmp;
    std::strcpy(tmp.ISBN, ISBN.data());
    return ISBNIndex_dat.Find(tmp);
}
Book Library::readBook(int offset)
{
    Book book;
    Books_dat.read(book, offset);
    return book;
}
void Library::NAKlist(std::pair<int, std::string> tmp)
{
    //创建index
    NAKRecord index;
    std::strcpy(index.NAK, tmp.second.data());

    //找到所有符合条件的记录地址
    std::vector<NAKRecord> found;
    if (tmp.first == 2) found = NameIndex_dat.PartSearch<NAKpeek>(index);
    if (tmp.first == 3) found = AuthorIndex_dat.PartSearch<NAKpeek>(index);
    if (tmp.first == 4) found = KeywordIndex_dat.PartSearch<NAKpeek>(index);

    //无满足时输出空行
    if (found.empty()) {std::cout << '\n'; return;}

    //取出真实记录并输出
    for (size_t i = 0; i < found.size(); ++i)
    {
        Book book;
        Books_dat.read(book, found[i].offset);
        //转换int到固定精度的浮点数
        double price = 1.0 * book.Price / 100;
        std::cout << book.ISBN << '\t' 
            << book.BookName << '\t'
            << book.Author << '\t'
            << book.Keyword << '\t'
            << std::fixed << std::setprecision(2) << price << std::defaultfloat << '\t' 
            << book.Quantity << '\n';
    }
}
void Library::AllList()
{
    std::vector<ISBNrecord> found = ISBNIndex_dat.List();
    //无满足直接输出空行
    if (found.empty()) {std::cout << '\n'; return;}

    //取出真实记录并输出
    for (size_t i = 0; i < found.size(); ++i)
    {
        Book book;
        Books_dat.read(book, found[i].offset);
        //转换int到固定精度的浮点数
        double price = 1.0 * book.Price / 100;
        std::cout << book.ISBN << '\t' 
            << book.BookName << '\t'
            << book.Author << '\t'
            << book.Keyword << '\t'
            << std::fixed << std::setprecision(2) << price << std::defaultfloat << '\t' 
            << book.Quantity << '\n';
    }
}
long long Library::Buy(int offset, int quantity)
{
    //读入要买的书的记录
    Book book;
    Books_dat.read(book, offset);

    //库存不足
    if (quantity > book.Quantity) throw Invalid{};
    //修改记录并写回
    book.Quantity -= quantity;
    Books_dat.update(book, offset);
    //输出金额
    long long income = book.Price * quantity;
    double money = 1.0 * income / 100;
    std::cout << std::fixed << std::setprecision(2) << money << std::defaultfloat << '\n';

    //返回income
    return income;
}
int Library::AddISBN(const std::string& isbn)
{
    //创建新的ISBNrecord
    ISBNrecord new_isbnrecord;
    std::strcpy(new_isbnrecord.ISBN, isbn.data());
    //创建新的Book
    Book new_book;
    std::strcpy(new_book.ISBN, isbn.data());
    //加入新的Book
    int new_offset = Books_dat.get_end();
    Books_dat.update(new_book, new_offset);
    //加入新的ISBN record
    new_isbnrecord.offset = new_offset;
    ISBNIndex_dat.Insert(new_isbnrecord);
    //放回新的绝对位置
    return new_offset;
}
void Library::Modify(const Book& old_book, Book& modified_book)
{
    //预处理字符串
    std::vector<std::string> keyword;
    bool keyword_changed = (std::strcmp(old_book.Keyword, modified_book.Keyword) != 0);
    if (keyword_changed)
    {
        //分割并读取keyword
        std::string keyword_copy;
        std::strcpy(keyword_copy.data(), modified_book.Keyword);
        keyword = splitByPipe(keyword_copy);
        //检查是否有重复
        if (hasSame(keyword)) throw Invalid{};
    }

    //先修改Books.dat
    //找到旧的记录
    std::string old_isbn;
    std::strcpy(old_isbn.data(), old_book.ISBN);
    ISBNrecord old_isbn_record = ISBNFind(old_isbn);
    //修改Books.dat
    Books_dat.update(modified_book, old_isbn_record.offset);

    //更新ISBNIndex.dat
    if (std::strcmp(old_book.ISBN, modified_book.ISBN) != 0)
    {
        //创建新的ISBNrecord
        ISBNrecord new_isbn_record = old_isbn_record;
        std::strcpy(new_isbn_record.ISBN, modified_book.ISBN);
        //删旧加新
        ISBNIndex_dat.Delete(old_isbn_record);
        ISBNIndex_dat.Insert(new_isbn_record);
    }

    //更新NameIndex.dat
    if (std::strcmp(modified_book.BookName, old_book.BookName) != 0)
    {
        //创建新、旧NAKRecord
        NAKRecord new_nakrecord, old_nakrecord;
        std::strcpy(new_nakrecord.NAK, modified_book.BookName);
        std::strcpy(new_nakrecord.ISBN, modified_book.ISBN);
        std::strcpy(old_nakrecord.NAK, old_book.BookName);
        std::strcpy(old_nakrecord.ISBN, old_book.ISBN);
        //删旧加新
        NameIndex_dat.Delete(old_nakrecord);
        NameIndex_dat.Insert(new_nakrecord);
    }
    //更新AuthorIndex.dat
    if (std::strcmp(modified_book.Author, old_book.Author) != 0)
    {
        //创建新、旧NAKRecord
        NAKRecord new_nakrecord, old_nakrecord;
        std::strcpy(new_nakrecord.NAK, modified_book.Author);
        std::strcpy(new_nakrecord.ISBN, modified_book.ISBN);
        std::strcpy(old_nakrecord.NAK, old_book.Author);
        std::strcpy(old_nakrecord.ISBN, old_book.ISBN);
        //删旧加新
        AuthorIndex_dat.Delete(old_nakrecord);
        AuthorIndex_dat.Insert(new_nakrecord);
    }

    //KeywordIndex.dat
    if (keyword_changed)
    {
        //删除旧的keyword
        //分割并读取旧的keyword
        std::string old_keyword_copy;
        std::strcpy(old_keyword_copy.data(), modified_book.Keyword);
        std::vector<std::string> old_keyword = splitByPipe(old_keyword_copy);
        //创建并删除旧的keyword记录
        for (size_t i = 0; i < old_keyword.size(); ++i)
        {
            NAKRecord old_nakrecord;
            std::strcpy(old_nakrecord.NAK, old_book.Keyword);
            std::strcpy(old_nakrecord.ISBN, old_book.ISBN);

            KeywordIndex_dat.Delete(old_nakrecord);
        }

        //加入新的keyword
        //创建并加入新的keyword记录
        for (size_t i = 0; i < keyword.size(); ++i)
        {
            NAKRecord new_nakrecord;
            std::strcpy(new_nakrecord.NAK, modified_book.Keyword);
            std::strcpy(new_nakrecord.ISBN, modified_book.ISBN);

            KeywordIndex_dat.Insert(new_nakrecord);
        }
    }
}
void Library::Import(int quantity, int offset)
{
    //读入旧的Book
    Book target;
    Books_dat.read(target, offset);
    //更新并写入新的Book
    target.Quantity += quantity;
    Books_dat.update(target, offset);
}


