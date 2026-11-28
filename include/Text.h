#ifndef TEXT_H
#define TEXT_H

#include <string>
#include <vector>

class TextHandle // 一个用来辅助处理文本输出和地址的类,因为能处理文本地址，也辅助处理文件内容
{
public:
    static std::string JoinWithNewline(const std::string &s1, const std::string &s2);
    static std::string JoinWithNewline(const std::string &s1, const std::string &s2, const std::string &s3);
    static std::string JoinWithNewline(const std::string &s1, const std::string &s2, const std::string &s3, const std::string &s4, const std::string &s5, const std::string &s6);
    static std::vector<std::string> EraseEndl(const std::vector<std::string> &s);                                                                                         // 消除每个字符串末尾的所有\r和\n，
    static std::vector<std::string> DivideString(const std::string &s, unsigned char c);                                                                                  // 根据c将s划分成字符串
    static std::vector<std::string> MergeSortedStrings(const std::vector<std::string> &s1, const std::vector<std::string> &s2, std::string b1 = "", std::string b2 = ""); // s1,s2是两个按字典序排序的字符串集，将s1与s2按字典序合并（不去重）,并在对应元素后面加上后缀b1,b2
    static std::string GetFileName(const std::string &file_path);                                                                                                         // 通过file_path，截取处在末端的file_name,如果是文件夹返回
    static std::string SHAToObjectPath(const std::string &s1, const std::string &s2);                                                                                     // s1为object类型,s2为id
    static std::string NameToTagPath(const std::string &s);                                                                                                               // 将tag_name转为tag文件的地址
    static std::string NameToHeadPath(const std::string &s);                                                                                                              // 将branch名转化为branch头文件的地址
    static std::string GetCommitIdFromBranchHead(const std::string branch_name);                                                                                          // 通过branch名得到头指向的commit_id
    static bool EmptyMessage(const std::string &msg);                                                                                                                     // 判断消息是否为空
    static bool IsExists(const std::string &file_name);                                                                                                                   // 判断文件是否存在于工作区.这个可以用Utils里的函数直接实现，写这个函数仅仅是为了和Commit和Repository里的存在函数对齐
    static std::string TransformTimeTag(time_t timetag);                                                                                                                  // 将时间转化为对应时区的时间串
    static std::string ParsingRevision(const std::string &revision);                                                                                                      // 将revision分析，返回对应的commit_id,开头为'/r'时表示无法解析
};

#endif // TEXT_H