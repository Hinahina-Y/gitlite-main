#include "../include/GitliteIgnore.h"
#include "../include/Text.h"
#include "../include/Utils.h"

int GitliteIgnore::NarrowFrontEqual(std::string s, std::string rule) // s是标准字符串，rule是规则语法中的一段，保证r中没有匹配义的*，返回i，表示s[0~i]能与r匹配,没有返回-1.Narrow意思是不管*
{
    int i = 0, j = 0;
    while (i < s.size() && j < rule.size())
    {
        if (rule[j] == '?')
        {
            i += 1;
            j += 1;
        }
        else if (rule[j] == '\\')
        {
            if (j + 1 >= rule.size() || s[i] != rule[j + 1])
                return -2;
            i += 1;
            j += 2;
        }
        else
        {
            if (s[i] != rule[j])
                return -2;
            i += 1;
            j += 1;
        }
    }
    if (j < rule.size())
        return -2;
    return i - 1;
}

int GitliteIgnore::NarrowBackEqual(std::string s, std::string rule) // 同上,但匹配的是s的后缀s[i~s.size()-1],没有返回-2
{
    std::vector<std::pair<bool, char>> v; // 处理之后的结果。分别表示，是否是字母，实值.不是字母只可能是?
    for (size_t i = 0; i < rule.size(); i++)
    {
        if (rule[i] == '?')
            v.push_back({false, '?'});
        else if (rule[i] == '\\')
        {
            if (i + 1 < rule.size())
                v.push_back({true, rule[i + 1]});
            i += 1;
        }
        else
            v.push_back({true, rule[i]});
    }
    if (s.size() < v.size())
        return -2;
    for (size_t i = 0; i < v.size(); i++)
    {
        if (v[v.size() - 1 - i].first)
            if (v[v.size() - 1 - i].second != s[s.size() - 1 - i])
                return -2;
    }
    return s.size() - v.size();
}

bool GitliteIgnore::NarrowEqual(std::string s, std::string rule) // s是标准字符串，rule是规则语法中的一段，保证r中没有匹配义的*，返回s是否能与r匹配.
{
    return NarrowFrontEqual(s, rule) == (int)s.size() - 1;
}

int GitliteIgnore::NarrowFind(std::string s, std::string rule) // s是标准字符串，rule是规则语法中的一段，保证r中没有匹配义的*,返回r在s中最早出现的一段在s中的末端下标，没有则返回-2
{
    // 此处选择朴素的枚举
    for (size_t i = 0; i < s.size(); i++)
    {
        int j = NarrowFrontEqual(s.substr(i), rule);
        if (j != -2)
            return i + j;
    }
    return -2;
}

bool GitliteIgnore::IsMatched(std::string s, std::string rule)
{
    if (rule.empty())
        return s.empty();
    if (rule[0] == '/') // 开头/，由于文件名不会有/
        return IsMatched(s, rule.substr(1));
    if (rule == "*") // 全匹配
        return true;
    std::vector<int> v; // 存放所有*的下标，因为*的长度不定，依靠*将字符串划分为若干串,开头和结尾段必须位置对应，中间段可以调配位置
    for (size_t i = 0; i < rule.size(); i++)
    {
        if (rule[i] == '\\')
            i++;
        else if (rule[i] == '*')
            v.push_back(i);
    }
    // 没有*
    if (v.empty())
        return NarrowEqual(s, rule);
    // 开头结尾有必选段
    auto l = 0, r = 0;
    if (v[0] != 0 || v[v.size() - 1] != rule.size() - 1)
    {
        if (v[0] != 0)
        {
            l = NarrowFrontEqual(s, rule.substr(0, v[0]));
            if (l == -2)
                return false;
        }
        if (v[v.size() - 1] != rule.size() - 1)
        {
            r = NarrowBackEqual(s, rule.substr(v[v.size() - 1] + 1));
            if (r == -2)
                return false;
        }
        if (v[0] != 0 && v[v.size() - 1] != rule.size() - 1)
        {
            if (l >= r)
                return false;
            return IsMatched(s.substr(l + 1, r - l - 1), rule.substr(v[0], v[v.size() - 1] - v[0] + 1));
        }
        else if (v[0] != 0)
            return IsMatched(s.substr(l + 1), rule.substr(v[0]));
        else
            return IsMatched(s.substr(0, r), rule.substr(0, v[v.size() - 1] + 1));
    }
    // 开头结尾都是*的情形，可知至少有两个*
    l = 0;
    r = 0;
    for (size_t i = 1; i < v.size(); i++)
    {
        r = NarrowFind(s.substr(l), rule.substr(v[i - 1] + 1, v[i] - v[i - 1] - 1));
        if (r == -2)
            return false;
        l = r + l + 1;
    }
    return true;
}

bool GitliteIgnore::IsIgnored(const std::string &file_name)
{
    if (!TextHandle::IsExists(".gitliteignore"))
        return false;
    std::vector<std::string> ignore_rules = TextHandle::EraseEndl(TextHandle::DivideString(Utils::readContentsAsString(".gitliteignore"), '\n'));
    bool is_ignored = false;
    for (size_t i = 0; i < ignore_rules.size(); i++)
    {
        if (ignore_rules[i].empty() || ignore_rules[i][0] == '#')
            continue;
        if (ignore_rules[i][0] == '!' && IsMatched(file_name, ignore_rules[i].substr(1)))
            is_ignored = false;
        else if (ignore_rules[i][0] != '!' && IsMatched(file_name, ignore_rules[i]))
            is_ignored = true;
    }
    return is_ignored;
}