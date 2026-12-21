#pragma once
#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>

using std::string;
using std::fstream;
using std::ifstream;
using std::ofstream;

//NodeHead头类模板
template<typename T>
struct NodeHead
{
    int NodeBody_position;
    int last_position;
    int current_position;
    int next_position;
    int record_cnt;
    T head_record;
    T tail_record;
};

//块状链表文件Head或者Body的类模板
template<typename T, int info_len = 0>
class ULLfilePart {
private:
    fstream file;
    string file_name;
    int sizeofT = sizeof(T);

public:
    ULLfilePart() = default;
    explicit ULLfilePart(const string& name) : file_name(name) 
    {
        initialise(name);
    }

    void initialise(string FN);
    //读出第n个int的值赋给tmp，1_base
    void get_info(int &tmp, int n);
    //获取文件尾的绝对坐标
    int get_end();
    //将tmp写入第n个int的位置，1_base
    void write_info(int tmp, int n);
    //在文件末尾append
    int write(T &t);
    //用t的值更新位置索引index对应的对象，保证调用的index都是由write函数产生
    void update(T &t, const int index);
    //读出位置索引index对应的T对象的值并赋值给t，保证调用的index都是由write函数产生
    void read(T &t, const int index);
    bool Empty();
};

//Information{0, 0}表示文件还是空的
struct Information
{
    int tag_position;
    int record_num;//处在这个records的第几个Record
};

template<typename T>
using CmpFn = bool (*)(const T&, const T&);

//完整的ULLfile类模板
//支持的基本功能：查找、插入、修改、删除
//Record是record结构体，NodeBody是NodeBody结构体
template<typename Record, CmpFn<Record> Cmp, int MAXCAPACITY = 128>
class ULLfile
{
private:
    struct NodeBody
    {
        Record records[MAXCAPACITY];
    };
    ULLfilePart<NodeBody, 0> body_file;
    ULLfilePart<NodeHead<Record>, 1> head_file;

    Information LowerBound(const Record& record);
    void Split(NodeHead<Record>& tag);
    void DeleteBlock(NodeHead<Record>& tag);
    void Merge(NodeHead<Record>& tag);
public:
    //debug: 字面常量只能赋值给const类型的变量
    explicit ULLfile(const std::string& head_file_name, const std::string& body_file_name)
         : body_file(body_file_name), head_file(head_file_name) {}

    void Insert(const Record& record);
    void Delete(const Record& record);
    //used for accurate search(ISBN and UserID)
    Record Find(const Record& record);
    //used for part search(show command); return {(start_offset, end_offset]}
    //传入判断函数peek判断终止位置
    template<typename peek>
    const std::vector<Record> PartSearch(const Record& record);
    void Modify(const Record& old_record, const Record& new_record);
    const std::vector<Record> List();
};


template <typename T, int info_len>
int ULLfilePart<T, info_len>::get_end()
{
    file.seekp(0, std::ios::end);
    return static_cast<int>(file.tellp());
}
template <typename T, int info_len>
void ULLfilePart<T, info_len>::write_info(int tmp, int n)
{
    if (n > info_len) return;
    file.seekp((n - 1) * sizeof(int), std::ios::beg);
    file.write(reinterpret_cast<char *>(&tmp), sizeof(int));
}
template<typename T, int info_len>
int ULLfilePart<T, info_len>::write(T &t) {
    file.seekp(0, std::ios::end);
    size_t index = file.tellp();
    file.write(reinterpret_cast<char *>(&t), sizeofT);
    return index;
}
template<typename T, int info_len>
void ULLfilePart<T, info_len>::update(T &t, const int index) {
    file.seekp(index, std::ios::beg);
    file.write(reinterpret_cast<char *>(&t), sizeofT);
}
template<typename T, int info_len>
void ULLfilePart<T, info_len>::read(T &t, const int index) {
    file.seekg(index, std::ios::beg);
    file.read(reinterpret_cast<char *>(&t), sizeofT);
}
template<typename T, int info_len>
void ULLfilePart<T, info_len>::initialise(string FN) 
{
    file_name = FN;
    
    ofstream fout(file_name, std::ios::binary | std::ios::app);
    fout.close();
    
    int tmp = 0;
    file.open(file_name, std::ios::out | std::ios::in | std::ios::binary | std::ios::ate);
    if (file.tellg() == 0)
        for (int i = 0; i < info_len; ++i)
            file.write(reinterpret_cast<char *>(&tmp), sizeof(int));
}
template<typename T, int info_len>
void ULLfilePart<T, info_len>::get_info(int &tmp, int n) 
{
    if (n > info_len) return;
    file.seekg((n - 1) * sizeof(int), std::ios::beg);
    file.read(reinterpret_cast<char *>(&tmp), sizeof(int));
}
template<typename T, int info_len>
bool ULLfilePart<T, info_len>::Empty() 
{
    int tmp;
    get_info(tmp, 1);
    if (tmp == 0) return true;
    return false;
}


template<typename Record, CmpFn<Record> Cmp, int MAXCAPACITY>
Information ULLfile<Record, Cmp, MAXCAPACITY>::LowerBound(const Record& record)
{
    int tmp;
    head_file.get_info(tmp, 1);
    if (head_file.Empty()) return Information{0, 0};
    NodeHead<Record> tag;
    head_file.read(tag, tmp);
    NodeBody item;
    while (true)
    {
        //debug :是record > tail才跳过这个NodeBody
        bool cmp_tail = Cmp(tag.tail_record, record);
        if (cmp_tail) 
        {
            if (tag.next_position == -1) return Information{tag.current_position, tag.record_cnt};
            head_file.read(tag, tag.next_position);
            continue;
        }
        body_file.read(item, tag.NodeBody_position);
        auto it = std::lower_bound(item.records, item.records + tag.record_cnt, record, Cmp);
        return Information{tag.current_position, static_cast<int>(it - item.records)};
    }
}
template<typename Record, CmpFn<Record> Cmp, int MAXCAPACITY>
void ULLfile<Record, Cmp, MAXCAPACITY>::Split(NodeHead<Record>& tag)
{
    NodeHead<Record> newNH;
    NodeBody oldNB, newNB;
    body_file.read(oldNB, tag.NodeBody_position);

    int left = tag.record_cnt / 2;
    int right = tag.record_cnt - left;
    std::move(oldNB.records + left, oldNB.records + MAXCAPACITY, newNB.records);

    newNH.NodeBody_position = body_file.get_end();
    newNH.current_position = head_file.get_end();
    newNH.next_position = tag.next_position;
    newNH.last_position = tag.current_position;
    newNH.head_record = newNB.records[0];
    //debug：右块有right条记录
    newNH.tail_record = newNB.records[right - 1];
    newNH.record_cnt = right;

    if (newNH.next_position != -1)
    {
        NodeHead<Record> nextNH;
        head_file.read(nextNH, newNH.next_position);
        nextNH.last_position = newNH.current_position;
        head_file.update(nextNH, nextNH.current_position);
    }

    tag.record_cnt = left;
    tag.tail_record = oldNB.records[left - 1];
    tag.next_position = newNH.current_position;

    head_file.update(tag, tag.current_position);
    head_file.update(newNH, newNH.current_position);
    body_file.update(oldNB, tag.NodeBody_position);
    body_file.update(newNB, newNH.NodeBody_position);
}
template<typename Record, CmpFn<Record> Cmp, int MAXCAPACITY>
void ULLfile<Record, Cmp, MAXCAPACITY>::DeleteBlock(NodeHead<Record>& tag)
{
    bool is_head = (tag.last_position == 0);
    bool is_tail = (tag.next_position == -1);
    NodeHead<Record> lastNH, nextNH;
    if (!is_head) head_file.read(lastNH, tag.last_position);
    if (!is_tail) head_file.read(nextNH, tag.next_position);

    if (is_head)
    {
        if (is_tail) 
        {
            head_file.write_info(0, 1);
            return;
        }
        head_file.write_info(nextNH.current_position, 1);
        nextNH.last_position = 0;
        head_file.update(nextNH, nextNH.current_position);
        return;
    }
    if (is_tail)
    {
        lastNH.next_position = -1;
        head_file.update(lastNH, lastNH.current_position);
        return;
    }

    lastNH.next_position = nextNH.current_position;
    nextNH.last_position = lastNH.current_position;
    head_file.update(lastNH, lastNH.current_position);
    head_file.update(nextNH, nextNH.current_position);
}
template<typename Record, CmpFn<Record> Cmp, int MAXCAPACITY>
void ULLfile<Record, Cmp, MAXCAPACITY>::Merge(NodeHead<Record>& tag)
{
    bool is_head = (tag.last_position == 0);
    bool is_tail = (tag.next_position == -1);
    NodeHead<Record> lastNH, nextNH;
    if (!is_head) head_file.read(lastNH, tag.last_position);
    if (!is_tail) head_file.read(nextNH, tag.next_position);

    if (tag.record_cnt == 0) 
    {
        DeleteBlock(tag);
        return;
    }
    NodeBody this_bar;
    body_file.read(this_bar, tag.NodeBody_position);
    if (!is_head)
    {
        NodeBody last_bar;
        body_file.read(last_bar, lastNH.NodeBody_position);
        if (tag.record_cnt + lastNH.record_cnt <= MAXCAPACITY * 3 / 4) 
        {
            std::move(this_bar.records, this_bar.records + tag.record_cnt, last_bar.records + lastNH.record_cnt);
            lastNH.record_cnt += tag.record_cnt;
            lastNH.tail_record = tag.tail_record;
            //debug: 内存里面的指针是旧的
            lastNH.next_position = tag.next_position;

            DeleteBlock(tag);
            
            body_file.update(last_bar, lastNH.NodeBody_position);
            head_file.update(lastNH, lastNH.current_position);

            // Check(lastNH, last_bar);
            return;
        }
    }

    if (!is_tail && tag.record_cnt + nextNH.record_cnt <= MAXCAPACITY * 3 / 4)
    {
        NodeBody next_bar;
        body_file.read(next_bar, nextNH.NodeBody_position);

        std::move(next_bar.records, next_bar.records + nextNH.record_cnt, this_bar.records + tag.record_cnt);

        tag.record_cnt += nextNH.record_cnt;
        tag.tail_record = nextNH.tail_record;
        tag.next_position = nextNH.next_position;

        DeleteBlock(nextNH);

        body_file.update(this_bar, tag.NodeBody_position);
        head_file.update(tag, tag.current_position);

        // Check(tag, this_bar);
        return;
    }
}
template<typename Record, CmpFn<Record> Cmp, int MAXCAPACITY>
void ULLfile<Record, Cmp, MAXCAPACITY>::Insert(const Record& record)
{
    if (head_file.Empty())
    {
        //debug：首块前面还有一个int
        NodeHead<Record> newNH{0, 0, sizeof(int), -1, 1, record, record};
        head_file.update(newNH, sizeof(int));
        //debug: refresh first int
        head_file.write_info(newNH.current_position, 1);
        NodeBody records{{record}};
        body_file.update(records, 0);
        // Check(newNH, records);
        return;
    }

    Information position = LowerBound(record);    
    NodeHead<Record> tag;
    head_file.read(tag, position.tag_position);
    int insert_tag = position.tag_position;
    int insert_num = position.record_num;//插在LowerBound的对应位置，后面的Record movebackwards

    //更新NodeBody
    NodeBody bar;
    body_file.read(bar, tag.NodeBody_position);
    std::move_backward(bar.records + insert_num, bar.records + tag.record_cnt, bar.records + tag.record_cnt + 1);
    bar.records[insert_num] = record;
    body_file.update(bar, tag.NodeBody_position);

    //更新NodeHead
    if (insert_num == 0) tag.head_record = record;
    //debug：应该是返回 n 时特判
    if (insert_num == tag.record_cnt) tag.tail_record = record;
    //debug: 要用新的cnt move
    tag.record_cnt++;
    head_file.update(tag, insert_tag);

    // Check(tag, bar);
    if (tag.record_cnt == MAXCAPACITY) Split(tag);//保证所有的NodeBody容量触及达到上限
}
template<typename Record, CmpFn<Record> Cmp, int MAXCAPACITY>
void ULLfile<Record, Cmp, MAXCAPACITY>::Delete(const Record& record)
{
    if (head_file.Empty()) return;

    Information position = LowerBound(record);
    NodeHead<Record> tag;
    NodeBody bar;
    head_file.read(tag, position.tag_position);
    body_file.read(bar, tag.NodeBody_position);

    Record to_delete = bar.records[position.record_num];
    //debug：两个方向都不小于才相等
    if (Cmp(to_delete, record) || Cmp(record, to_delete)) return;

    std::move(bar.records + position.record_num + 1, bar.records + tag.record_cnt, bar.records + position.record_num);
    //debug: folish mistake
    bar.records[tag.record_cnt - 1] = {};
    
    tag.record_cnt--;
    //what if cnt == 0
    if (tag.record_cnt > 0)
    {
        tag.head_record = bar.records[0];
        tag.tail_record = bar.records[tag.record_cnt - 1];
    }
    
    head_file.update(tag, tag.current_position);
    body_file.update(bar, tag.NodeBody_position);

    Merge(tag);
}
template<typename Record, CmpFn<Record> Cmp, int MAXCAPACITY>
Record ULLfile<Record, Cmp, MAXCAPACITY>::Find(const Record& record)
{
    Information position = LowerBound(record);

    if (position.tag_position == 0) return Record{};

    NodeHead<Record> tag;
    NodeBody bar;
    head_file.read(tag, position.tag_position);
    body_file.read(bar, tag.NodeBody_position);
    Record tmp(bar.records[position.record_num]);

    if (!Cmp(tmp, record) && !Cmp(record, tmp)) return tmp;
    return Record{};
}
template<typename Record, CmpFn<Record> Cmp, int MAXCAPACITY>
template<typename peek>
const std::vector<Record> ULLfile<Record, Cmp, MAXCAPACITY>::PartSearch(const Record& record)
{
    peek judge;
    //创建返回数组
    std::vector<Record> found;

    //找到下界的位置
    Information position = LowerBound(record);
    //debug: 先判空
    if (position.tag_position == 0) return found;

    NodeHead<Record> tag;
    NodeBody bar;
    head_file.read(tag, position.tag_position);
    body_file.read(bar, tag.NodeBody_position);

    //读入第一个可能符合的Record
    Record tmp = bar.records[position.record_num];

    //判断->压入->读取下一个
    while (judge(tmp, record)) 
    {
        found.push_back(tmp);
        if (++position.record_num < tag.record_cnt) tmp = bar.records[position.record_num];
        else 
        {
            if (tag.next_position == -1) break;
            head_file.read(tag, tag.next_position);
            body_file.read(bar, tag.NodeBody_position);
            position.record_num = 0;
            tmp = bar.records[0];
        }
    }

    return found;
}
template<typename Record, CmpFn<Record> Cmp, int MAXCAPACITY>
void ULLfile<Record, Cmp, MAXCAPACITY>::Modify(const Record& old_record, const Record& new_record)
{
    //找到相应的tag
    Information information = LowerBound(old_record);
    NodeHead<Record> tag;
    head_file.read(tag, information.tag_position);

    //创建新的NodeBody bar
    NodeBody bar;
    body_file.read(bar, tag.NodeBody_position);
    bar.records[information.record_num] = new_record;

    //覆盖写入新的bar
    body_file.update(bar, tag.NodeBody_position);
}
template<typename Record, CmpFn<Record> Cmp, int MAXCAPACITY>
const std::vector<Record> ULLfile<Record, Cmp, MAXCAPACITY>::List()
{
    //创建返回数组
    std::vector<Record> found;
    //空文件直接空返回
    if (head_file.Empty()) return found;
    //读取第一条tag
    int tmp;
    head_file.get_info(tmp, 1);
    NodeHead<Record> tag;
    head_file.read(tag, tmp);

    //循环压入数组
    while (true)
    {
        NodeBody bar;
        body_file.read(bar, tag.NodeBody_position);

        for (int i = 0; i < tag.record_cnt; ++i)
        {
            Record record = bar.records[i];
            found.push_back(record);
        }
        //如果到了文件尾直接返回
        if (tag.next_position == -1) return found;
        head_file.read(tag, tag.next_position);
    }
}
