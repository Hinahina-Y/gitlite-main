#ifndef GIT_IGNORE_H
#define GIT_IGNORE_H

#include <string>
// 辅助解析ignore文件
class GitliteIgnore
{
private:
    static int NarrowFrontEqual(std::string s, std::string rule);// s是标准字符串，rule是规则语法中的一段，保证r中没有匹配义的*，返回i，表示s[0~i]能与r匹配,没有返回-2.Narrow意思是不管*
    static int NarrowBackEqual(std::string s,std::string rule);//同上,但匹配的是s的后缀s[i~s.size()-1],没有返回-2
    static bool NarrowEqual(std::string s, std::string rule); // s是标准字符串，rule是规则语法中的一段，保证r中没有匹配义的*，返回s是否能与r匹配.
    static int NarrowFind(std::string s, std::string rule);   // s是标准字符串，rule是规则语法中的一段，保证r中没有匹配义的*,返回r在s中最早出现的一段在s中的末端下标，没有则返回-2
public:
    static bool IsMatched(const std::string &s, const std::string &rule); // 检查目标字符串s能否被单条规则(正选)匹配，
    static bool IsIgnored(const std::string &file_name);                  // 检查file_name是否在ignore中
};

#endif