#include "../include/Repository.h"
#include "../include/Utils.h"
#include "../include/Text.h"

#include <set>

// main.cpp 的 checkCWD 依赖此方法，请保留。
std::string Repository::getGitliteDir()
{
    return ".gitlite";
}

Repository::Repository() // 初始化自动读入目前的暂存区
{
    head_name = GetHeadName();
    std::vector<std::string> repository_strings = TextHandle::DivideString(Utils::readContentsAsString("./.gitlite/refs/index"), '\r');
    size_t i = 1;
    while (i < repository_strings.size())
    {
        storage[repository_strings[i]] = {static_cast<Status>(repository_strings[i + 1][0] - '0'), repository_strings[i + 1].substr(1)};
        i += 2;
    }
}

Repository::operator bool() const // 判断暂存区是否为空
{
    return !storage.empty();
}

const std::string &Repository::GetHeadPath()
{
    return TextHandle::NameToHeadPath(head_name);
}

const std::string &Repository::GetHeadName()
{
    return TextHandle::GetFileName(Utils::readContentsAsString("./.gitlite/HEAD"));
}

std::string Repository::GetCommitId()
{
    if (head_name.empty())
        head_name = GetHeadName();
    return Utils::readContentsAsString(GetHeadPath());
}

const std::map<std::string, std::string> &Repository::GetStorage()
{
    std::map<std::string, std::string> return_storage;
    for (auto it = storage.begin(); it != storage.end(); ++it)
        return_storage[it->first] = it->second.second;
    return return_storage;
}

void Repository::WriteBlogs(std::string file_name, std::string file_id) const
{
    if (Utils::isFile(TextHandle::SHAToObjectPath("blog", file_id))) // 已经有blog,则不重复保存
        return;
    Utils::writeContents(TextHandle::SHAToObjectPath("blog", file_id), Utils::readContents(file_name)); // 写入
}

bool Repository::IsStorage(const std::string &file_name)
{
    return storage.find(file_name) != storage.end();
}

void Repository::CancelAdd(const std::string &file_name)
{
    storage.erase(file_name);
}

void Repository::Add(const std::string &file_name, const std::string &file_id)
{
    storage[file_name] = {Status::Staged, file_id};
}

void Repository::FileRemoved(const std::string &file_name)
{
    storage[file_name] = {Status::Removed, "NULL"};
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
        repository_string += '\r' + TextHandle::JoinWithNewline(it->first, std::to_string(static_cast<int>(it->second.first)) + it->second.second);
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
        tag_strings = TextHandle::DivideString(Utils::readContentsAsString(TextHandle::NameToTagPath(tags[i])), '\r');
        Utils::message(tag_strings[0] + " " + tag_strings[1]);
    }
}

void Repository::ListStatus(const std::vector<std::pair<std::string, std::string>> &tracking_files)//查看仓库区的状态，比较单纯的一个实现方式
{
    // 列举branches
    Utils::message("=== Branches ===");
    std::vector<std::string> branches = Utils::plainFilenamesIn("./.gitlite/refs/heads/");
    for (auto i = 0; i < branches.size(); i++)
    {
        if (head_name == branches[i])
            Utils::message("*" + branches[i]);
        else
            Utils::message(branches[i]);
    }
    Utils::message("");
    std::vector<std::string> work_files = Utils::plainFilenamesIn("./");
    std::vector<std::string> staged_files, removed_files, untracked_files; // 进行分类
    std::vector<std::pair<Status, std::string>> modified_files;
    std::set<std::string> classified_files;          // 避免重复分类
    for (auto i = 0; i < tracking_files.size(); i++) // 先检查跟踪文件
    {
        if (storage.find(tracking_files[i].first) != storage.end()) // 仓库里有保存，按暂存/删除处理
        {
            if (storage[tracking_files[i].first].first == Status::Staged) // 仓库里暂存
            {
                // 虽然work_files按字典序排序，可以对查询进行优化，但是这里并没有做
                auto it = std::find(work_files.begin(), work_files.end(), tracking_files[i].first);
                if (it == work_files.end()) // 被不知情地删除了
                    modified_files.push_back({Status::Deleted, tracking_files[i].first});
                else if (Utils::sha1(Utils::readContents(work_files[it - work_files.begin()])) == storage[tracking_files[i].first].second) // 内容没有更改
                    staged_files.push_back(tracking_files[i].first);
                else
                    modified_files.push_back({Status::Modified, tracking_files[i].first});
            }
            else if (storage[tracking_files[i].first].first == Status::Removed) // 仓库里删除
            {
                auto it = std::find(work_files.begin(), work_files.end(), tracking_files[i].first);
                if (it == work_files.end())
                    removed_files.push_back(tracking_files[i].first);
                else // 被不知情地重新添加了
                    untracked_files.push_back(tracking_files[i].first);
            }
        }
        else // 仓库里没有保存
        {
            auto it = std::find(work_files.begin(), work_files.end(), tracking_files[i].first);
            if (Utils::sha1(Utils::readContents(work_files[it - work_files.begin()])) != tracking_files[i].second) // 更改了但没保存
                modified_files.push_back({Status::Modified, tracking_files[i].first});
        }
        classified_files.insert(tracking_files[i].first);
    }
    for (auto it = storage.begin(); it != storage.end(); ++it) // 没有被跟踪，但是该轮被暂存的文件
    {
        if (classified_files.find(it->first) != classified_files.end()) // 去重
            continue;
        if (it->second.first == Status::Staged) // 仓库里暂存
        {
            auto it2 = std::find(work_files.begin(), work_files.end(), it->first);
            if (it2 == work_files.end()) // 被不知情地删除了
                modified_files.push_back({Status::Deleted, it->first});
            else if (Utils::sha1(Utils::readContents(work_files[it2 - work_files.begin()])) == it->second.second) // 内容没有更改
                staged_files.push_back(it->first);
            else
                modified_files.push_back({Status::Modified, it->first});
        }
        // Removed肯定是已经被跟踪的文件，所以这里没有这种情况
        classified_files.insert(it->first);
    }
    for (auto i = 0; i < work_files.size(); i++) // 未跟踪的文件
    {
        if (classified_files.find(work_files[i]) != classified_files.end()) // 去重
            continue;
        untracked_files.push_back(work_files[i]);
        classified_files.insert(work_files[i]);
    }
    std::sort(staged_files.begin(), staged_files.end());
    std::sort(removed_files.begin(), removed_files.end());
    std::sort(modified_files.begin(), modified_files.end());
    std::sort(untracked_files.begin(), untracked_files.end());
    Utils::message("=== Staged Files ===");
    for (auto i = 0; i < staged_files.size(); i++)
        Utils::message(staged_files[i]);
    Utils::message("");
    Utils::message("=== Removed Files ===");
    for (auto i = 0; i < removed_files.size(); i++)
        Utils::message(staged_files[i]);
    Utils::message("");
    Utils::message("=== Modifications Not Staged For Commit ===");
    for (auto i = 0; i < modified_files.size(); i++)
    {
        if (modified_files[i].first == Status::Modified)
            Utils::message(modified_files[i].second + " (modified)");
        else
            Utils::message(modified_files[i].second + " (deleted)");
    }
    Utils::message("");
    Utils::message("=== Untracked Files ===");
    for (auto i = 0; i < untracked_files.size(); i++)
        Utils::message(untracked_files[i]);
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

void Repository::SwitchBranch(const std::string& branch_name)
{
    Utils::writeContents("./.gitlite/HEAD","ref:"+TextHandle::NameToHeadPath(branch_name));
    head_name=branch_name;
}