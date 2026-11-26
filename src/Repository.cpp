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
    ReadHead();
    std::string repository_string = Utils::readContentsAsString("./.gitlite/refs/index");
    size_t index_left = 7, index_right;
    index_right = repository_string.find('\r', index_left);
    while (index_right != std::string::npos)
    {
        std::string key_string;
        std::string value_string;
        key_string = repository_string.substr(index_left, index_right - index_left);
        index_left = index_right + 1;
        index_right = repository_string.find('\r', index_left);
        value_string = repository_string.substr(index_left, index_right - index_left);
        storage[key_string] = {static_cast<Status>(value_string[0] - '0'), value_string.substr(1)};
        index_left = index_right + 1;
        index_right = repository_string.find('\r', index_left);
    }
}

Repository::operator bool() const  // 判断暂存区是否为空
{
    return !storage.empty();
}                                   

const std::string& Repository::GetHeadPath()
{
    return Utils::readContentsAsString(Utils::join("./.gitlite/refs/heads/", head_name));
}

void Repository::ReadHead()
{
    std::string path_string = Utils::readContentsAsString("./.gitlite/HEAD");
    head_name = path_string.substr(15);
}

std::string Repository::GetCommitId()
{
    if (head_name.empty())
        ReadHead();
    return Utils::readContentsAsString(GetHeadPath());
}

const std::map<std::string, std::string>& Repository::GetStorage()
{
    std::map<std::string, std::string> return_storage;
    for(auto it=storage.begin();it!=storage.end();++it)
    {
        return_storage[it->first]=it->second.second;
    }
    return return_storage;
}

void Repository::WriteBlogs(std::string FileName, std::string FileId) const
{
    if (Utils::isFile(TextHandle::SHA_toObjectPath("blog",FileId))) // 已经有blog,则不重复保存
        return;
    Utils::writeContents(TextHandle::SHA_toObjectPath("blog",FileId), Utils::readContents(FileName)); // 写入
}

bool Repository::IsStorage(const std::string &FileName)
{
    return storage.find(FileName) != storage.end();
}

void Repository::CancelAdd(const std::string &FileName)
{
    storage.erase(FileName);
}

void Repository::Add(const std::string &FileName, const std::string &FileId)
{
    storage[FileName] = {Status::Staged, FileId};
}

void Repository::RemoveTag(const std::string &FileName)
{
    storage[FileName] = {Status::Removed, "EMPTY"};
}

void Repository::Clear()//清空暂存区
{
    Utils::writeContents("./.gitlite/index","Index:");
}

void Repository::RenewStorage()
{
    std::string repository_string = "Index:";
    for (auto it = storage.begin(); it != storage.end(); ++it)
    {
        repository_string += '\r' + TextHandle::JoinWithNewline(it->first, std::to_string(static_cast<int>(it->second.first)) + it->second.second);
    }
    Utils::writeContents("./.gitlite/index", repository_string);
}