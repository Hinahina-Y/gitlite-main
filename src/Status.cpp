#include "../include/Status.h"
#include "../include/GitliteIgnore.h"
#include "../include/Utils.h"
#include "../include/Text.h"

#include <vector>
#include <set>

void Status::Output(const std::string &title, const std::vector<std::string> &strings, bool newline)
{
    Utils::message("=== " + title + " ===");
    for (auto i = 0; i < strings.size(); i++)
        Utils::message(strings[i]);
    if (newline)
        Utils::message("");
}

void Status::OutputBranches(const Repository &repository)
{
    Utils::message("=== Branches ===");
    std::vector<std::string> branches = Utils::plainFilenamesIn("./.gitlite/refs/heads/");
    for (auto i = 0; i < branches.size(); i++)
    {
        if (repository.GetHeadName() == branches[i])
            Utils::message("*" + branches[i]);
        else
            Utils::message(branches[i]);
    }
    Utils::message("");
}

bool Status::IsUntracked(const Commit &commit, const std::map<std::string, std::string> &storage, const std::string &file_name)
{
    const std::map<std::string, std::string> &tracking_files = commit.GetTrackingFiles();
    if (tracking_files.find(file_name) != tracking_files.end())
        return false;
    if (storage.find(file_name) != storage.end() && storage.at(file_name) != "NULL")
        return false;
    return true;
}
bool Status::IsUntracked(const Commit &commit, const Repository &repository, const std::string &file_name)
{
    return IsUntracked(commit, repository.GetStorage(), file_name);
}

void Status::ListStatus(const Commit &commit, const Repository &repository)
{
    OutputBranches(repository);
    const std::map<std::string, std::string> &tracking_files = commit.GetTrackingFiles();
    const std::map<std::string, std::string> &storaged_files = repository.GetStorage();
    const std::vector<std::string> work_files = Utils::plainFilenamesIn("./");
    std::vector<std::string> staged_files, removed_files, untracked_files; // 进行分类
    std::vector<std::string> modified_files, deleted_files;
    std::set<std::string> classified_files;                                  // 避免重复分类
    for (auto it = tracking_files.begin(); it != tracking_files.end(); ++it) // 对于已跟踪的所有文件
    {
        if (storaged_files.find(it->first) != storaged_files.end())
        {
            if (storaged_files.at(it->first) == "NULL") // 文件待删除
            {
                if (TextHandle::IsExists(it->first)) // 若不知情地情况下被重建
                    untracked_files.push_back(it->first);
                else
                    removed_files.push_back(it->first);
            }
            else // 文件被add
            {
                if (!TextHandle::IsExists(it->first)) // 不知情下被删除
                    deleted_files.push_back(it->first);
                else if (storaged_files.at(it->first) == Utils::sha1(Utils::readContents(it->first))) // 文件没有被再次修改
                    staged_files.push_back(it->first);
                else
                    modified_files.push_back(it->first);
            }
        }
        else // 文件没有被add
        {
            if (!TextHandle::IsExists(it->first)) // 不知情下被删除
                deleted_files.push_back(it->first);
            else if (it->second == Utils::sha1(Utils::readContents(it->first))) // 文件没有被再次修改
                staged_files.push_back(it->first);
            else
                modified_files.push_back(it->first);
        }
        classified_files.insert(it->first);
    }
    for (auto it = storaged_files.begin(); it != storaged_files.end(); ++it)
    {
        if (classified_files.find(it->first) != classified_files.end())
            continue;
        if (!TextHandle::IsExists(it->first)) // 不知情下被删除
            deleted_files.push_back(it->first);
        else if (storaged_files.at(it->first) == Utils::sha1(Utils::readContents(it->first))) // 文件没有被再次修改
            staged_files.push_back(it->first);
        else
            modified_files.push_back(it->first);
        // 不会有待删除标记
        classified_files.insert(it->first);
    }
    for (size_t i = 0; i < work_files.size(); i++) // 工作区
    {
        if (classified_files.find(work_files[i]) != classified_files.end())
            continue;
        if (!GitliteIgnore::IsIgnored(work_files[i])) // 若没有被忽略
            untracked_files.push_back(work_files[i]);
    }
    std::sort(staged_files.begin(), staged_files.end());
    std::sort(removed_files.begin(), removed_files.end());
    std::sort(untracked_files.begin(), untracked_files.end());
    std::sort(modified_files.begin(), modified_files.end());
    std::sort(deleted_files.begin(), deleted_files.end());
    std::vector<std::string> modifications_files = TextHandle::MergeSortedStrings(modified_files, deleted_files, " (modified)", " (deleted)");
    Output("Staged Files", staged_files, true);
    Output("Removed Files", removed_files, true);
    Output("Modifications Not Staged For Commit", modifications_files, true);
    Output("Untracked Files", untracked_files);
}

void Status::LogStatus(const std::map<std::pair<std::time_t, std::string>, LogMessage, Sorting::TimeStringComparator> &commits) // 输出log
{
    for (auto it = commits.begin(); it != commits.end(); ++it)
    {
        Utils::message("===");
        Utils::message("commit " + it->first.second);
        if(it->second.vice_parent!="NULL")
            Utils::message("Merge: "+it->second.parent.substr(0,7)+" "+it->second.vice_parent.substr(0,7));
        Utils::message("Date: " + TextHandle::TransformTimeTag(it->first.first));
        Utils::message(it->second.msg);
        Utils::message("");
    }
}