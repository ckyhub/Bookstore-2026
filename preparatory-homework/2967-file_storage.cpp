#include <iostream>
#include <string>
#include <unordered_map>
#include <cstring>
#include <algorithm>

#include <fstream>
using std::string;
using std::fstream;
using std::ifstream;
using std::ofstream;

template<class T, int info_len = 2>
class MemoryRiver {
private:
    /* your code here */
    fstream file;
    string file_name;
    int sizeofT = sizeof(T);
public:
    MemoryRiver() = default;

    MemoryRiver(const string& file_name) : file_name(file_name) {}

    void initialise(string FN = "") {
        int tmp = 0;
        if (FN != "") file_name = FN;
        ofstream fout(file_name, std::ios::binary | std::ios::app);
        fout.close();
        file.open(file_name, std::ios::app | std::ios::binary);
        if (file.tellg() == 0)
        // file.open(file_name, std::ios::out);
        // int tmp = 0;
            for (int i = 0; i < info_len; ++i)
                file.write(reinterpret_cast<char *>(&tmp), sizeof(int));
        file.close();
    }

    int get_end() {file.seekg(0, std::ios::end); return file.tellg();}

    //读出第n个int的值赋给tmp，1_base
    void get_info(int &tmp, int n) {
        /* your code here */
        if (n > info_len) return;
        file.open(file_name, std::ios::in | std::ios::out | std::ios::binary);
        file.seekg((n - 1) * sizeof(int), std::ios::beg);
        file.read(reinterpret_cast<char *>(&tmp), sizeof(int));
        file.close();
    }

    //将tmp写入第n个int的位置，1_base
    void write_info(int tmp, int n) {
        /* your code here */
        if (n > info_len) return;
        file.open(file_name, std::ios::in | std::ios::out | std::ios::binary);
        file.seekp((n - 1) * sizeof(int), std::ios::beg);
        file.write(reinterpret_cast<char *>(&tmp), sizeof(int));
        file.close();
    }

    //在文件末尾append
    //在文件合适位置写入类对象t，并返回写入的位置索引index
    //位置索引意味着当输入正确的位置索引index，在以下三个函数中都能顺利的找到目标对象进行操作
    //位置索引index可以取为对象写入的起始位置
    int write(T &t) {
        /* your code here */
        file.open(file_name, std::ios::in | std::ios::out | std::ios::binary);
        file.seekp(0, std::ios::end);
        size_t index = file.tellp();
        file.write(reinterpret_cast<char *>(&t), sizeofT);
        file.close();
        return index;
    }

    //用t的值更新位置索引index对应的对象，保证调用的index都是由write函数产生
    void update(T &t, const int index) {
        /* your code here */
        file.open(file_name, std::ios::in | std::ios::out | std::ios::binary);
        file.seekp(index, std::ios::beg);
        file.write(reinterpret_cast<char *>(&t), sizeofT);
        file.close();
    }

    //读出位置索引index对应的T对象的值并赋值给t，保证调用的index都是由write函数产生
    void read(T &t, const int index) {
        /* your code here */
        file.open(file_name, std::ios::in | std::ios::out | std::ios::binary);
        file.seekg(index, std::ios::beg);
        file.read(reinterpret_cast<char *>(&t), sizeofT);
        file.close();
    }

    //删除位置索引index对应的对象(不涉及空间回收时，可忽略此函数)，保证调用的index都是由write函数产生
    void Delete(int index) {
        /* your code here */
    }
};

constexpr int MAXCAPACITY = 341, MERGELIMIT = 256;

struct Record
{
    char index[65];
    int value;

    Record () = default;
    Record (const std::string& index, int value)
    {
        std::strcpy(this->index, index.data());
        this->value = value;
    }
};
struct NodeHead
{
    int NodeBody_position;
    int current_position;
    int next_position;
    int last_position;
    Record head_record;
    Record tail_record;
    int record_cnt;
};
struct NodeBody
{
    Record records[MAXCAPACITY];//0-based
};
//Information{0, 0}表示文件还是空的
struct Information
{
    int tag_position;
    int record_num;//处在这个records的第几个Record
};

bool Empty();
//first < second ?
bool Cmp(const Record& first, const Record& second);
//找到第一个 >= record的Record在Body.bin文件中的绝对位置
Information LowerBound(const Record& record);
//返回分裂之后新的Nodebody的position
void Split(NodeHead& tag);
void DeleteBlock(NodeHead &tag);
void Merge(NodeHead& tag);
void Insert(const std::string& index, int value);
void Delete(const std::string& index, int value);
void Find(const std::string& index);

MemoryRiver<NodeBody> body;//
MemoryRiver<NodeHead, 1> head;//一个int表示第一个Nodehead的绝对位置（0-based）

int main()
{
    int n;
    std::cin >> n;
    body.initialise("Body.bin");
    head.initialise("Head.bin");

    enum class Opt{Insert, Find, Delete};
    std::unordered_map<std::string, Opt> transfer;
    //debug: initialize first hand
    transfer["insert"] = Opt::Insert, transfer["find"] = Opt::Find, transfer["delete"] = Opt::Delete;
    while (n--)
    {
        std::string opt, index;
        int value; 
        std::cin >> opt >> index;
        Opt tmp = transfer[opt];
        switch (tmp)
        {
            case Opt::Insert : std::cin >> value; Insert(index, value); break;
            case Opt::Delete : std::cin >> value; Delete(index, value); break;
            case Opt::Find :  Find(index); break;
        }
    }

    return 0;
}

bool Empty() 
{
    int tmp;
    head.get_info(tmp, 1);
    if (tmp == 0) return true;
    return false;
}
bool Cmp(const Record& first, const Record& second)
{
    int tmp = std::strcmp(first.index, second.index);
    if (tmp < 0) return true;
    if (tmp > 0) return false;
    if (first.value < second.value) return true;
    return false;
}
Information LowerBound(const Record& record)
{
    int tmp;
    head.get_info(tmp, 1);
    if (Empty()) return Information{0, 0};
    NodeHead tag;
    head.read(tag, tmp);
    NodeBody item;
    while (true)
    {
        //debug :是record > tail才跳过这个NodeBody
        bool cmp_tail = Cmp(tag.tail_record, record);
        if (cmp_tail) 
        {
            if (tag.next_position == -1) return Information{tag.current_position, tag.record_cnt};
            head.read(tag, tag.next_position);
            continue;
        }
        body.read(item, tag.NodeBody_position);
        auto it = std::lower_bound(item.records, item.records + tag.record_cnt, record, Cmp);
        return Information{tag.current_position, static_cast<int>(it - item.records)};
    }
}
void Split(NodeHead& tag)
{
    NodeHead newNH;
    NodeBody oldNB, newNB;
    body.read(oldNB, tag.NodeBody_position);
    std::move_backward(oldNB.records + 170, oldNB.records + MAXCAPACITY, newNB.records);
    for (size_t i = 0; i < 170; ++i) oldNB.records[i] = {};

    newNH.NodeBody_position = body.get_end();
    newNH.current_position = head.get_end();
    newNH.next_position = tag.next_position;
    newNH.last_position = tag.current_position;
    newNH.head_record = newNB.records[0];
    newNH.tail_record = newNB.records[170];
    newNH.record_cnt = 171;

    NodeHead nextNH;
    head.read(nextNH, newNH.next_position);
    nextNH.last_position = newNH.current_position;

    tag.next_position = newNH.current_position;

    head.update(tag, tag.current_position);
    head.update(newNH, newNH.current_position);
    head.update(nextNH, nextNH.current_position);
    body.update(oldNB, tag.NodeBody_position);
    body.update(newNB, newNH.NodeBody_position);
}
void DeleteBlock(NodeHead &tag)
{
    bool is_head = (tag.last_position == 0);
    bool is_tail = (tag.next_position == -1);
    NodeHead lastNH, nextNH;
    if (!is_head) head.read(lastNH, tag.last_position);
    if (!is_tail) head.read(nextNH, tag.next_position);

    if (is_head)
    {
        if (is_tail) 
        {
            head.write_info(0, 1);
            return;
        }
        head.write_info(nextNH.current_position, 1);
        nextNH.last_position = 0;
        head.update(nextNH, nextNH.current_position);
        return;
    }
    if (is_tail)
    {
        lastNH.next_position = -1;
        head.update(lastNH, lastNH.current_position);
        return;
    }

    lastNH.next_position = nextNH.current_position;
    nextNH.last_position = lastNH.current_position;
    head.update(lastNH, lastNH.current_position);
    head.update(nextNH, nextNH.current_position);
}
void Merge(NodeHead& tag)
{
    bool is_head = (tag.last_position == 0);
    bool is_tail = (tag.next_position == -1);
    NodeHead lastNH, nextNH;
    if (!is_head) head.read(lastNH, tag.last_position);
    if (!is_tail) head.read(nextNH, tag.next_position);

    if (tag.record_cnt == 0) 
    {
        DeleteBlock(tag);
        return;
    }
    NodeBody this_bar;
    body.read(this_bar, tag.NodeBody_position);
    if (!is_head)
    {
        NodeBody last_bar;
        body.read(last_bar, lastNH.NodeBody_position);
        if (tag.record_cnt + lastNH.record_cnt <= MERGELIMIT) 
        {
            std::move(this_bar.records, this_bar.records + tag.record_cnt, last_bar.records + lastNH.record_cnt);
            lastNH.record_cnt += tag.record_cnt;
            lastNH.tail_record = tag.tail_record;
            DeleteBlock(tag);
            body.update(last_bar, lastNH.NodeBody_position);
            head.update(lastNH, lastNH.current_position);
            return;
        }
    }
    if (!is_tail)
    {
        NodeBody next_bar;
        body.read(next_bar, nextNH.NodeBody_position);
        if (tag.record_cnt + nextNH.record_cnt <= MERGELIMIT) 
        {
            std::move(this_bar.records, this_bar.records + tag.record_cnt, next_bar.records + nextNH.record_cnt);
            nextNH.record_cnt += tag.record_cnt;
            nextNH.tail_record = tag.tail_record;
            DeleteBlock(tag);
            body.update(next_bar, nextNH.NodeBody_position);
            head.update(nextNH, nextNH.current_position);
            return;
        }
    }
}
void Insert(const std::string& index, int value)
{
    Record record(index, value);
    
    if (Empty())
    {
        //debug：写反了
        NodeHead newNH{0, sizeof(int), -1, 0, record, record, 1};
        head.update(newNH, sizeof(int));
        //debug: refresh first int
        head.write_info(newNH.current_position, 1);
        NodeBody records{{record}};
        body.update(records, 0);
        return;
    }

    Information position = LowerBound(record);    
    NodeHead tag;
    head.read(tag, position.tag_position);
    int insert_tag = position.tag_position;
    int insert_num = position.record_num;//插在LowerBound的对应位置，后面的Record movebackwards

    //更新NodeHead
    if (insert_num == 0) tag.head_record = record;
    if (insert_num == tag.record_cnt - 1) tag.tail_record = record;
    tag.record_cnt++;
    head.update(tag, insert_tag);

    //更新NodeBody
    NodeBody bar;
    body.read(bar, tag.NodeBody_position);
    std::move_backward(bar.records + insert_num, bar.records + tag.record_cnt, bar.records + tag.record_cnt + 1);
    bar.records[insert_num] = record;
    body.update(bar, tag.NodeBody_position);
    // int end = tag.NodeBody_position + tag.record_cnt * sizeof(Record);
    // for (int i = end; i > insert_position; i -= sizeof(Record))
    // {
    //     Record tmp;
    //     body.read(tmp, i - sizeof(Record));
    //     body.update(tmp, i);
    // }
    // body.update(record, insert_position);
    
    if (tag.record_cnt == MAXCAPACITY) Split(tag);//保证所有的NodeBody容量触及达到上限
}
void Delete(const std::string& index, int value)
{
    Record record(index, value);

    if (Empty()) return;

    Information position = LowerBound(record);
    NodeHead tag;
    NodeBody bar;
    head.read(tag, position.tag_position);
    body.read(bar, tag.NodeBody_position);

    Record to_delete = bar.records[position.record_num];
    if (std::strcmp(to_delete.index, record.index) != 0 || to_delete.value != record.value) return;

    std::move(bar.records + position.record_num + 1, bar.records + tag.record_cnt, bar.records + position.record_num);
    bar.records[position.record_num - 1] = {};
    
    tag.record_cnt--;
    tag.head_record = bar.records[0];
    tag.tail_record = bar.records[tag.record_cnt - 1];
    
    head.update(tag, tag.current_position);
    body.update(bar, tag.NodeBody_position);

    Merge(tag);
}
void Find(const std::string& index)
{
    Record record(index, 0);
    Information position = LowerBound(record);

    if (position.tag_position == 0) 
    {
        std::cout << "null" << '\n';
        return;
    }

    NodeHead tag;
    NodeBody bar;
    head.read(tag, position.tag_position);
    body.read(bar, tag.NodeBody_position);
    Record begin(bar.records[position.record_num]);
    if (std::strcmp(begin.index, record.index) != 0) 
    {
        std::cout << "null" << '\n';
        return;
    }

    while (true)
    {
        for (int i = position.record_num; i < tag.record_cnt; ++i)
        {
            if (std::strcmp(bar.records[i].index, record.index) != 0) {std::cout << '\n'; return;}
            std::cout << bar.records[i].value << ' ';
        }
        if (tag.next_position == -1) break;
        position.record_num = 0;
        head.read(tag, tag.next_position);
        body.read(bar, tag.NodeBody_position);
    }
    std::cout << '\n';
}