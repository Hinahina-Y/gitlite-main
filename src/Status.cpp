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

bool Status::IsExist(const std::string &file_name) // 判断文件是否存在于工作区.这个可以用Utils里的函数直接实现，写这个函数仅仅是为了和Commit和Repository里的存在函数对齐
{
    return Utils::isFile(file_name);
}

bool Status::IsSameStatus(const Commit &commit1, const Commit &commit2, std::string file_name) // 查看对应文件在两个提交中是否一致
{
    if (commit1.IsTracking(file_name))
    {
        if (commit2.IsTracking(file_name))
        {
            const std::map<std::string, std::string> &tracking_files = commit1.GetTrackingFiles();
            return commit2.IsSameWithCurrentVersion(file_name, tracking_files.at(file_name));
        }
        return false;
    }
    else
    {
        if (commit2.IsTracking(file_name))
            return false;
        return true;
    }
}

void Status::ListStatus(const Commit &commit, const Repository &repository)
{
    //=== Branches ====
    OutputBranches(repository);

    const std::map<std::string, std::string> &tracking_files = commit.GetTrackingFiles();
    const std::map<std::string, std::string> &storaged_files = repository.GetStorage();

    const std::vector<std::string> work_files = Utils::plainFilenamesIn("./");
    std::vector<std::string> staged_files, removed_files, untracked_files; // 进行分类
    std::vector<std::string> modified_files, deleted_files;
    std::set<std::string> classified_files; // 避免重复分类

    for (auto it = tracking_files.begin(); it != tracking_files.end(); ++it) // 对于已跟踪的所有文件
    {
        if (storaged_files.find(it->first) != storaged_files.end())
        {
            if (storaged_files.at(it->first) == "NULL") // 文件待删除
            {
                if (IsExist(it->first)) // 若不知情地情况下被重建
                    untracked_files.push_back(it->first);
                else
                    removed_files.push_back(it->first);
            }
            else // 文件被add
            {
                if (!IsExist(it->first)) // 不知情下被删除
                    deleted_files.push_back(it->first);
                else if (storaged_files.at(it->first) == Utils::sha1(Utils::readContents(it->first))) // 文件没有被再次修改
                    staged_files.push_back(it->first);
                else
                    modified_files.push_back(it->first);
            }
        }
        else // 文件没有被add
        {
            if (!IsExist(it->first)) // 不知情下被删除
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
        if (!IsExist(it->first)) // 不知情下被删除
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
        if (it->second.vice_parent != "NULL")
            Utils::message("Merge: " + it->second.parent.substr(0, 7) + " " + it->second.vice_parent.substr(0, 7));
        Utils::message("Date: " + TextHandle::TransformTimeTag(it->first.first));
        Utils::message(it->second.msg);
        Utils::message("");
    }
}

std::string Status::MergeConflictFile(const std::string &file1_id, const std::string &file2_id) // 通过两个文件的blog id，返回合并后结果
{
    std::string file1_content = "";
    if (file1_id != "NULL")
    {
        file1_content = Utils::readContentsAsString(TextHandle::SHAToObjectPath("blog", file1_id));
        file1_content = TextHandle::AddEndl(file1_content);
    }

    std::string file2_content = "";
    if (file2_id != "NULL")
    {
        file2_content = Utils::readContentsAsString(TextHandle::SHAToObjectPath("blog", file2_id));
        file2_content = TextHandle::AddEndl(file2_content);
    }

    return "<<<<<<< HEAD" + '\n' + file1_content + "=======" + '\n' + file2_content + ">>>>>>>" + '\n';
}

void Status::MergeConflict(const std::map<std::string, std::string> &tracking_files1,
                           const std::map<std::string, std::string> &tracking_files2,
                           Repository &repository, const std::string &file_name) // 遇到冲突的处理函数
{
    std::string file1_id = "NULL";
    if (tracking_files1.find(file_name) != tracking_files1.end())
        file1_id = tracking_files1.at(file_name);
    std::string file2_id = "NULL";
    if (tracking_files2.find(file_name) != tracking_files2.end())
        file2_id = tracking_files2.at(file_name);

    std::string file_content = MergeConflictFile(file1_id, file2_id); // 获得合并后的文件内容
    std::string file_id = Utils::sha1(file_content);                  // 获得合并后的blog id

    Utils::writeContents(file_name, file_content); // 存入工作区文件
    repository.WriteBlogs(file_name, file_id);     // 存入blog
    repository.Add(file_name, file_id);            // add
}

void Status::Reset(const std::string commit_id) // 用目标提交+当前提交+当前仓库重置当前的工作区，推进分支头，不切换分支
{
    Repository repository;
    Commit current_commit(repository.GetCommitId());
    Commit target_commit(commit_id);
    if (current_commit.ImproperRecover(current_commit, repository.GetStorage()))
        Utils::exitWithMessage("There is an untracked file in the way; delete it, or add and commit it first.");
    repository.Clear();                         // 清空暂存区
    target_commit.RecoverFiles(current_commit); // 覆盖文件
    repository.RenewBranchHead(commit_id);      // 推动分支，记录最新的头指针
}

bool Status::ImproperMerge(const std::string current_commit_id,
                           const std::string target_commit_id,
                           const std::string forked_commit_id) // 判断合并时是否会有未跟踪文件错误
{
    Commit current_commit(current_commit_id);
    Commit target_commit(target_commit_id);
    Commit forked_commit(forked_commit_id);
    const std::map<std::string, std::string> &target_tracking_files = target_commit.GetTrackingFiles();
    for (auto it = target_tracking_files.begin(); it != target_tracking_files.end(); ++it)
    {
        if (!current_commit.IsTracking(it->first))
        {
            if (!forked_commit.IsTracking(it->first)) // rule 5:仅在给定分支中有
            {
                if (IsExist(it->first))
                    return true;
            }
            else
            {
                if (!forked_commit.IsSameWithCurrentVersion(it->first, it->second)) // rule 8:以不同方式修改，且当前分支是删除
                    return true;
            }
        }
    }
    return false;
}

void Status::Merge(const std::string current_commit_id,
                   const std::string target_commit_id,
                   const std::string forked_commit_id,
                   Repository &repository) // 合并操作，利用如上的三个commit，和工作区，还有暂存区完成合并（对工作区和暂存区的工作)
{
    if (ImproperMerge(current_commit_id, target_commit_id, forked_commit_id))
        Utils::exitWithMessage("There is an untracked file in the way; delete it, or add and commit it first.");
    // 开始处理，初始时storage为空
    Commit current_commit(current_commit_id);
    Commit target_commit(target_commit_id);
    Commit forked_commit(forked_commit_id);

    const std::map<std::string, std::string> &current_tracking_files = current_commit.GetTrackingFiles();
    const std::map<std::string, std::string> &target_tracking_files = target_commit.GetTrackingFiles();
    const std::map<std::string, std::string> &forked_tracking_files = forked_commit.GetTrackingFiles();

    std::set<std::string> classified_files; // 避免重复分类
    bool has_conflict = false;              // 记录有无冲突

    for (auto it = forked_tracking_files.begin(); it != forked_tracking_files.end(); ++it)
    {
        if (!target_commit.IsSameWithCurrentVersion(it->first, it->second)) // 在给定分支中修改
        {
            if (current_commit.IsSameWithCurrentVersion(it->first, it->second)) // rule1:给定修改，当前未修改
            {
                repository.Add(it->first, target_tracking_files.at(it->first)); // 修改为给定分支的版本
            }
            else // 两个都修改
            {
                if (!IsSameStatus(current_commit, target_commit, it->first)) // 不同修改方式
                {
                    has_conflict = true;
                    MergeConflict(current_tracking_files, target_tracking_files, repository, it->first);
                }
                // else是相同修改方式，则状态不变
            }
        }
        // 给定分支未修改，则始终按当前分支走
        classified_files.insert(it->first);
    }

    for (auto it = target_tracking_files.begin(); it != target_tracking_files.end(); ++it)
    {
        if (classified_files.find(it->first) != classified_files.end())
            continue;
        if (!current_commit.IsTracking(it->first)) // rule5:仅存在于给定分支，需要checkout
        {
            Utils::writeContents(it->first, Utils::readContents(TextHandle::SHAToObjectPath("blog", target_tracking_files.at(it->second)))); // checkout操作
            repository.Add(it->first, it->second);
        }
        else if (!IsSameStatus(current_commit, target_commit, it->first)) // 仍然是不同修改方式
        {
            has_conflict = true;
            MergeConflict(current_tracking_files, target_tracking_files, repository, it->first);
        }
        classified_files.insert(it->first);
    }
    // 剩余内容都保持原样，也不需add
    if (has_conflict)
        Utils::message("Encountered a merge conflict.");
    return;
}
