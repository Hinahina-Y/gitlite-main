#ifndef TEXT_H
#define TEXT_H

#include <string>

class TextHandle//一个用来辅助处理文本输出和地址的类
{
public:
    static std::string JoinWithNewline(const std::string& s1,const std::string& s2);
    static std::string JoinWithNewline(const std::string& s1,const std::string& s2,const std::string& s3);
    static std::string JoinWithNewline(const std::string& s1,const std::string& s2,const std::string& s3,const std::string& s4,const std::string& s5,const std::string& s6);
    static std::string SHA_toObjectPath(const std::string& s1,const std::string& s2);
    static bool EmptyMessage(const std::string& msg);
    static std::string TransformTimeTag(time_t timetag);//将时间转化为对应时区的时间串
};

#endif // TEXY_H