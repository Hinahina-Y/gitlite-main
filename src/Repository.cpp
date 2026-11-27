#include "../include/Repository.h"
#include "../include/Utils.h"
#include "../include/Text.h"

// main.cpp 的 checkCWD 依赖此方法，请保留。
std::string Repository::getGitliteDir()
{
    return ".gitlite";
}

Repository::Repository() // 初始化自动读入目前的暂存区
{
    head_name = GetHeadName();
    std::vector<std::string> repository_strings = TextHandle::DivideString(Utils::readContentsAsString("./.gitlite/refs/index"), '\n');
    size_t i = 1;
    while (i < repository_strings.size())
    {
        storage[repository_strings[i]] = repository_strings[i + 1];
        i += 2;
    }
}

Repository::operator bool() const // 判断暂存区是否为空
{
    return !storage.empty();
}

const std::string &Repository::GetHeadPath() const
{
    return TextHandle::NameToHeadPath(head_name);
}

const std::string &Repository::GetHeadName() const
{
    return TextHandle::GetFileName(Utils::readContentsAsString("./.gitlite/HEAD"));
}

std::string Repository::GetCommitId() 
{
    if (head_name.empty())
        head_name = GetHeadName();
    return Utils::readContentsAsString(GetHeadPath());
}

const std::map<std::string, std::string> &Repository::GetStorage() const
{
    return storage;
}

void Repository::WriteBlogs(std::string file_name, std::string file_id) const
{
    if (Utils::isFile(TextHandle::SHAToObjectPath("blog", file_id))) // 已经有blog,则不重复保存
        return;
    Utils::writeContents(TextHandle::SHAToObjectPath("blog", file_id), Utils::readContents(file_name)); // 写入
}

bool Repository::IsStoraged(const std::string &file_name)
{
    return storage.find(file_name) != storage.end();
}

void Repository::CancelAdd(const std::string &file_name)
{
    storage.erase(file_name);
}

void Repository::Add(const std::string &file_name, const std::string &file_id)
{
    storage[file_name] = file_id;
}

void Repository::FileRemoved(const std::string &file_name)
{
    storage[file_name] = "NULL";
}

void Repository::Clear() // 清空暂存区
{
    Utils::writeContents("./.gitlite/index", "Index:");
}

void Repository::RenewStorage()
{
    std::string repository_string = "Index:";
    for (auto it = storage.begin(); it != storage.end(); ++it)
    {
        repository_string += '\n' + TextHandle::JoinWithNewline(it->first, it->second);
    }
    Utils::writeContents("./.gitlite/index", repository_string);
}

void Repository::CreateTag(const std::string &tag_name, const std::string &commit_id)
{
    std::string tag_string = TextHandle::JoinWithNewline(tag_name, commit_id);
    Utils::writeContents(TextHandle::NameToTagPath(tag_name), tag_string);
}

bool Repository::TagExist(const std::string &tag_name)
{
    std::vector<std::string> tags = Utils::plainFilenamesIn("./.gitlite/refs/tags/");
    for (auto i = 0; i < tags.size(); i++)
        if (tag_name == tags[i])
            return true;
    return false;
}

void Repository::ListTag()
{
    std::vector<std::string> tags = Utils::plainFilenamesIn("./.gitlite/refs/tags/");
    std::vector<std::string> tag_strings;
    for (auto i = 0; i < tags.size(); i++)
    {
        tag_strings = TextHandle::DivideString(Utils::readContentsAsString(TextHandle::NameToTagPath(tags[i])), '\n');
        Utils::message(tag_strings[0] + " " + tag_strings[1]);
    }
}

bool Repository::BranchExist(const std::string &branch_name)
{
    std::vector<std::string> branches = Utils::plainFilenamesIn("./.gitlite/refs/heads/");
    for (auto i = 0; i < branches.size(); i++)
        if (branch_name == branches[i])
            return true;
    return false;
}

void Repository::CreateBranch(const std::string &branch_name, const std::string &commit_id)
{
    Utils::writeContents(TextHandle::NameToHeadPath(branch_name), commit_id);
}

void Repository::SwitchBranch(const std::string &branch_name)
{
    Utils::writeContents("./.gitlite/HEAD", "ref:" + TextHandle::NameToHeadPath(branch_name));
    head_name = branch_name;
}