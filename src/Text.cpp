#include "../include/Utils.h"
#include "../include/Text.h"

std::string TextHandle::JoinWithNewline(const std::string &s1, const std::string &s2)
{
    return s1 + "/r" + s2;
}
std::string TextHandle::JoinWithNewline(const std::string &s1, const std::string &s2, const std::string &s3)
{
    return s1 + "/r" + s2 + "/r" + s3;
}
std::string TextHandle::JoinWithNewline(const std::string &s1, const std::string &s2, const std::string &s3, const std::string &s4, const std::string &s5, const std::string &s6)
{
    return s1 + "/r" + s2 + "/r" + s3 + "/r" + s4 + "/r" + s5 + "/r" + s6;
}
std::string TextHandle::SHA_toObjectPath(const std::string& s1,const std::string& s2)
{
    return Utils::join(Utils::join("./.gitlite/objects/",s1), s2.substr(0, 2), s2.substr(2));
}
bool TextHandle::EmptyMessage(const std::string &msg)
{
    for (auto i = 0; i < msg.size(); ++i)
    {
        if (msg[i] != ' ' && msg[i] != '\0' && msg[i] != '\r')
        {
            return false;
        }
    }
    return true;
}
std::string TextHandle::TransformTimeTag(time_t timetag) // 将时间转化为对应时区的时间串
{
    // 这个函数我在ai的帮助下完成
    // 转换为本地时间的 tm 结构体
    std::tm local_tm;
    localtime_r(&timetag, &local_tm); 
    // 使用 strftime 格式化
    char buffer[64];
    std::strftime(buffer, sizeof(buffer), "%a %b %d %H:%M:%S %Y %z", &local_tm);//需要注意的是，缩写在中文环境下可能输出中文
    return std::string(buffer);
}