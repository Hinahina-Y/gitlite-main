#include "../include/Utils.h"
#include "../include/Text.h"
#include "../include/GitliteException.h"

std::string TextHandle::JoinWithNewline(const std::string &s1, const std::string &s2)
{
    return s1 + "\n" + s2 + "\n";
}

std::string TextHandle::JoinWithNewline(const std::string &s1, const std::string &s2, const std::string &s3)
{
    return s1 + "\n" + s2 + "\n" + s3 + "\n";
}

std::string TextHandle::JoinWithNewline(const std::string &s1, const std::string &s2, const std::string &s3, const std::string &s4, const std::string &s5, const std::string &s6)
{
    return s1 + "\n" + s2 + "\n" + s3 + "\n" + s4 + "\n" + s5 + "\n" + s6 + "\n";
}

std::string TextHandle::AddEndl(std::string s) // 在s末尾没有换行时添加换行并返回
{
    if (!s.empty() && s[s.size() - 1] != '\n')
        return s + '\n';
    return s;
}

std::vector<std::string> TextHandle::EraseEndl(const std::vector<std::string> &s)
{
    std::vector<std::string> strings;
    for (size_t i = 0; i < s.size(); i++)
    {
        size_t j = s[i].size();
        while (j > 0 && (s[i][j - 1] == '\r' || s[i][j - 1] == '\n'))
            j--;
        strings.push_back(s[i].substr(0, j));
    }
    return strings;
}

std::vector<std::string> TextHandle::DivideString(const std::string &s, unsigned char c) // 根据c将s划分成若干字符串
{
    std::vector<std::string> strings;
    size_t l = 0, r = 0;
    r = s.find(c, l);
    while (r != std::string::npos && r < s.size())
    {
        strings.push_back(s.substr(l, r - l));
        l = r + 1;
        r = s.find(c, l);
    }
    if (l < s.size())
        strings.push_back(s.substr(l));
    return strings;
}

std::vector<std::string> TextHandle::MergeSortedStrings(const std::vector<std::string> &s1, const std::vector<std::string> &s2, std::string b1, std::string b2) // s1,s2是两个按字典序排序的字符串集，将s1与s2按字典序合并（不去重）,并在对应元素后面加上后缀
{
    std::vector<std::string> strings;
    int i = 0, j = 0;
    while (i < s1.size() && j < s2.size())
    {
        if (s1[i] < s2[j])
        {
            strings.push_back(s1[i] + b1);
            i++;
        }
        else
        {
            strings.push_back(s2[j] + b2);
            j++;
        }
    }
    while (i < s1.size())
    {
        strings.push_back(s1[i] + b1);
        i++;
    }
    while (j < s2.size())
    {
        strings.push_back(s2[j] + b2);
        j++;
    }
    return strings;
}

bool TextHandle::IsGitlite(const std::string &path)
{
    std::vector<std::string> divided_path = DivideString(path, '/');
    if (path.empty() || path[path.size() - 1] != '/' || divided_path.empty() || divided_path[divided_path.size() - 1] != ".gitlite")
        return false;
    return true;
}

std::string TextHandle::SHAToObjectPath(const std::string &s1, const std::string &s2, const std::string &gitlite_path) // 由sha值到文件目录.
{
    if (!IsGitlite(gitlite_path))
        throw GitliteException("Not a gitlite path");
    return Utils::join(Utils::join(gitlite_path, "objects/", s1), s2);
}

std::string TextHandle::NameToTagPath(const std::string &s, const std::string &gitlite_path)
{
    if (!IsGitlite(gitlite_path))
        throw GitliteException("Not a gitlite path");
    return Utils::join(gitlite_path, "refs/tags/", s);
}

std::string TextHandle::NameToBranchPath(const std::string &s, const std::string &gitlite_path)
{
    if (!IsGitlite(gitlite_path))
        throw GitliteException("Not a gitlite path");
    return Utils::join(gitlite_path, "refs/heads/", s);
}

std::string TextHandle::NameToRemotePath(const std::string &s)
{
    return Utils::join("./.gitlite/refs/remote/", s);
}

std::string TextHandle::GetCommitIdFromBranchHead(const std::string branch_name, const std::string &gitlite_path)
{
    return Utils::readContentsAsString(TextHandle::NameToBranchPath(branch_name, gitlite_path));
}

// 递归枚举 refs 目录下的所有引用文件，返回相对路径（按字典序升序）。
// 分支名允许包含 '/'，例如 fetch 生成的远程跟踪分支 "R1/master"，
// 其引用文件位于 refs/heads/R1/master，因此不能只列顶层文件。
std::vector<std::string> TextHandle::ListRefFiles(const std::string &dir_path)
{
    std::vector<std::string> files;
    DIR *dir = opendir(dir_path.c_str());
    if (dir == nullptr)
        return files;

    std::vector<std::string> sub_dirs;
    struct dirent *entry;
    while ((entry = readdir(dir)) != nullptr)
    {
        std::string name(entry->d_name);
        if (name == "." || name == "..")
            continue;
        if (entry->d_type == DT_DIR)
            sub_dirs.push_back(name);
        else if (entry->d_type == DT_REG)
            files.push_back(name);
    }
    closedir(dir);

    for (size_t i = 0; i < sub_dirs.size(); ++i)
    {
        std::vector<std::string> inner = ListRefFiles(dir_path + sub_dirs[i] + "/");
        for (size_t j = 0; j < inner.size(); ++j)
            files.push_back(sub_dirs[i] + "/" + inner[j]);
    }
    std::sort(files.begin(), files.end());
    return files;
}

bool TextHandle::EmptyMessage(const std::string &msg)
{
    for (size_t i = 0; i < msg.size(); ++i)
        if (msg[i] != ' ' && msg[i] != '\0' && msg[i] != '\n')
            return false;
    return true;
}

std::string TextHandle::TransformTimeTag(time_t time_tag) // 将时间转化为对应时区的时间串
{
    // 这个函数我在ai的帮助下完成
    // 转换为本地时间的 tm 结构体
    std::tm local_tm;
    localtime_r(&time_tag, &local_tm);
    // 使用 strftime 格式化
    char buffer[64];
    std::strftime(buffer, sizeof(buffer), "%a %b %d %H:%M:%S %Y %z", &local_tm); // 需要注意的是，缩写在中文环境下可能输出中文
    return std::string(buffer);
}

std::string TextHandle::ParsingRevision(const std::string &revision)
{
    std::vector<std::string> tags = Utils::plainFilenamesIn("./.gitlite/refs/tags/");
    for (const auto &tag : tags) // 处理是tag名称的情况
        if (revision == tag)
            return DivideString(Utils::readContentsAsString(NameToTagPath(tag)), '\n')[1]; // 返回commit_id

    std::vector<std::string> files = Utils::plainFilenamesIn("./.gitlite/objects/commit/");
    for (const auto &file : files)
        if (revision == file.substr(0, revision.size()))
            return file;
    return "\n";
}