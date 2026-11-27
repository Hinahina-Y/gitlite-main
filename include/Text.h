#ifndef TEXT_H
#define TEXT_H

#include <string>

class TextHandle // 一个用来辅助处理文本输出和地址的类
{
public:
    static std::string JoinWithNewline(const std::string &s1, const std::string &s2);
    static std::string JoinWithNewline(const std::string &s1, const std::string &s2, const std::string &s3);
    static std::string JoinWithNewline(const std::string &s1, const std::string &s2, const std::string &s3, const std::string &s4, const std::string &s5, const std::string &s6);
    static std::vector<std::string> DivideString(const std::string &s, unsigned char c); // 根据c将s划分成字符串
    static std::string GetFileName(const std::string &file_path);                        // 通过file_path，截取处在末端的file_name,如果是文件夹返回
    static std::string SHAToObjectPath(const std::string &s1, const std::string &s2);
    static std::string NameToTagPath(const std::string &s);
    static std::string NameToHeadPath(const std::string &s);
    static std::string GetCommitIdFromBranchHead(const std::string branch_name);
    static bool EmptyMessage(const std::string &msg);
    static std::string TransformTimeTag(time_t timetag);             // 将时间转化为对应时区的时间串
    static std::string ParsingRevision(const std::string &revision); // 将revision分析，返回对应的commit_id,开头为'/r'时表示无法解析
};

#endif // TEXY_H