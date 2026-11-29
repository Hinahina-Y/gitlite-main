#include "../include/Status.h"
#include "../include/GitliteIgnore.h"
#include "../include/Utils.h"
#include "../include/Text.h"
#include "../include/BranchNames.h"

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
    std::vector<std::string> branches = ListRefFiles("./.gitlite/refs/heads/"); // 递归枚举，支持形如 R1/master 的远程跟踪分支
    for (const auto &branch_name : branches)
    {
        if (repository.GetHeadName() == branch_name)
            Utils::message("*" + branch_name);
        else
            Utils::message(branch_name);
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

    for (const auto& [file_name,blob_id]:tracking_files) // 对于已跟踪的所有文件
    {
        auto storage_it = storaged_files.find(file_name);
        if (storage_it != storaged_files.end())
        {
            if (storage_it->second == "NULL") // 暂存区标记为待删除
            {
                removed_files.push_back(file_name); // 待删除始终属于 Removed
                if (IsExist(file_name))             // 若工作区中被重建，则同时是未跟踪文件
                    untracked_files.push_back(file_name);
            }
            else // 文件被 add：与 HEAD 不同即视为已暂存，不因工作区再次修改而消失
            {
                if (storage_it->second != blob_id)
                    staged_files.push_back(file_name);
                if (!IsExist(file_name)) // 暂存后又被删除
                    deleted_files.push_back(file_name);
                else if (storage_it->second != Utils::sha1(Utils::readContents(file_name))) // 暂存后又被修改
                    modified_files.push_back(file_name);
            }
        }
        else // 文件没有被 add
        {
            if (!IsExist(file_name)) // 不知情下被删除
                deleted_files.push_back(file_name);
            else if (blob_id != Utils::sha1(Utils::readContents(file_name))) // 文件被再次修改
                modified_files.push_back(file_name);
        }
        classified_files.insert(file_name);
    }

    for (const auto& [file_name,blob_id]:storaged_files) // 新增且尚未被跟踪的文件
    {
        if (classified_files.find(file_name) != classified_files.end())
            continue;
        if (blob_id == "NULL") // 未跟踪文件不应有待删除标记，防御性处理
        {
            removed_files.push_back(file_name);
            classified_files.insert(file_name);
            continue;
        }
        staged_files.push_back(file_name); // 新文件进入暂存区即视为已暂存
        if (!IsExist(file_name))           // 暂存后被删除
            deleted_files.push_back(file_name);
        else if (blob_id != Utils::sha1(Utils::readContents(file_name))) // 暂存后又被修改
            modified_files.push_back(file_name);
        classified_files.insert(file_name);
    }

    for (const auto &work_file : work_files) // 工作区
    {
        if (classified_files.find(work_file) != classified_files.end())
            continue;
        if (!GitliteIgnore::IsIgnored(work_file)) // 若没有被忽略
            untracked_files.push_back(work_file);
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

void Status::LogStatus(const std::vector<LogEntry> &commits) // 输出log（按遍历顺序，用于 log 命令）
{
    for (const auto &log_status : commits)
    {
        Utils::message("===");
        Utils::message("commit " + log_status.commit_id);
        if (log_status.log_msg.vice_parent != "NULL")
            Utils::message("Merge: " + log_status.log_msg.parent.substr(0, 7) + " " + log_status.log_msg.vice_parent.substr(0, 7));
        Utils::message("Date: " + TextHandle::TransformTimeTag(log_status.time_tag));
        Utils::message(log_status.log_msg.msg);
        Utils::message("");
    }
}

void Status::LogStatus(const std::map<std::pair<std::time_t, std::string>, LogMessage, Sorting::TimeStringComparator> &commits) // 输出log（按 (-时间, id) 排序，用于 global-log）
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

std::string Status::MergeConflictFile(const std::string &file1_id, const std::string &file2_id) // 通过两个文件的blob id，返回合并后结果
{
    std::string file1_content = "";
    if (file1_id != "NULL")
    {
        file1_content = Utils::readContentsAsString(TextHandle::SHAToObjectPath("blob", file1_id));
        file1_content = TextHandle::AddEndl(file1_content);
    }

    std::string file2_content = "";
    if (file2_id != "NULL")
    {
        file2_content = Utils::readContentsAsString(TextHandle::SHAToObjectPath("blob", file2_id));
        file2_content = TextHandle::AddEndl(file2_content);
    }

    return std::string("<<<<<<< HEAD\n") + file1_content + "=======\n" + file2_content + ">>>>>>>\n";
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
    std::string file_id = Utils::sha1(file_content);                  // 获得合并后的blob id

    Utils::writeContents(file_name, file_content); // 存入工作区文件
    repository.WriteBlobs(file_name, file_id);     // 存入blob
    repository.Add(file_name, file_id);            // add
}

void Status::Reset(const std::string commit_id) // 用目标提交+当前提交+当前仓库重置当前的工作区，推进分支头，不切换分支
{
    Repository repository;
    Commit current_commit(repository.GetCommitId());
    Commit target_commit(commit_id);
    if (target_commit.ImproperRecover(current_commit, repository.GetStorage()))
        Utils::exitWithMessage("There is an untracked file in the way; delete it, or add and commit it first.");
    repository.Clear();                         // 清空暂存区
    target_commit.RecoverFiles(current_commit); // 覆盖文件
    repository.RenewBranchHead(commit_id);      // 推动分支，记录最新的头指针
}

void Status::Merge(const std::string current_commit_id,
                   const std::string target_commit_id,
                   const std::string forked_commit_id,
                   Repository &repository) // 依照 README 普通合并文件规则 1-8 实现
{
    Commit current_commit(current_commit_id);
    Commit target_commit(target_commit_id);
    Commit forked_commit(forked_commit_id);

    const std::map<std::string, std::string> &current_files = current_commit.GetTrackingFiles();
    const std::map<std::string, std::string> &target_files = target_commit.GetTrackingFiles();
    const std::map<std::string, std::string> &forked_files = forked_commit.GetTrackingFiles();
    const std::map<std::string, std::string> &storage = repository.GetStorage();

    std::set<std::string> files;
    for (const auto &[file_name,blob_id] : forked_files)
        files.insert(file_name);
    for (const auto &[file_name,blob_id] : current_files)
        files.insert(file_name);
    for (const auto &[file_name,blob_id] : target_files)
        files.insert(file_name);

    //GetVersion是返回m中file_name blob id的表达式,m中无file_name没有则返回空串
    auto GetVersion = [](const std::map<std::string, std::string> &m, const std::string &file_name) -> std::string
    {
        auto it = m.find(file_name);
        return it == m.end() ? std::string() : it->second; // 空串表示该提交中不存在该路径
    };

    std::map<std::string, std::string> write_files; // 需要写工作区并暂存：路径 -> 给定分支中的 blob id
    std::vector<std::string> delete_files;          // 需要删除工作区并从提交中移除
    std::vector<std::string> conflict_files;        // 冲突文件
    std::set<std::string> touched_files;            // 本次合并实际会写入/删除的文件

    for (const auto &file_name : files)
    {
        std::string base = GetVersion(forked_files, file_name);
        std::string current = GetVersion(current_files, file_name);
        std::string target = GetVersion(target_files, file_name);

        if (current == base) // 当前分支相对分割点未修改
        {
            if (target == base)
                continue;       // 两边都未修改
            if (target.empty()) // rule 6：给定分支删除
            {
                delete_files.push_back(file_name);
                touched_files.insert(file_name);
            }
            else // rule 1 / rule 5：取给定分支版本并自动暂存
            {
                write_files[file_name] = target;
                touched_files.insert(file_name);
            }
        }
        else if (target == base)
        {
            continue; // rule 2 / rule 4 / rule 7：保持当前分支状态（含删除）
        }
        else if (current == target)
        {
            continue; // rule 3：两边以相同方式修改
        }
        else // rule 8：冲突
        {
            conflict_files.push_back(file_name);
            touched_files.insert(file_name);
        }
    }

    // 未跟踪文件检查：只针对本次 merge 实际会写入或删除的工作路径
    for (const auto &file_name : touched_files)
    {
        if (!current_commit.IsTracking(file_name))
        {
            auto storage_it = storage.find(file_name);
            bool staged_add = (storage_it != storage.end() && storage_it->second != "NULL");
            if (!staged_add && Status::IsExist(file_name) && !GitliteIgnore::IsIgnored(file_name))
                Utils::exitWithMessage("There is an untracked file in the way; delete it, or add and commit it first.");
        }
    }

    bool has_conflict = false;
    for (const auto &[file_name,blob_id] : write_files)
    {
        Utils::writeContents(file_name, Utils::readContents(TextHandle::SHAToObjectPath("blob", blob_id)));
        repository.WriteBlobs(file_name, blob_id);
        repository.Add(file_name, blob_id);
    }
    for (const auto &file_name : delete_files)
    {
        if (Status::IsExist(file_name))
            Utils::restrictedDelete(file_name);
        repository.FileRemoved(file_name); // 标记为不再跟踪
    }
    for (const auto &file_name : conflict_files)
    {
        has_conflict = true;
        MergeConflict(current_files, target_files, repository, file_name); // 写冲突内容并暂存
    }
    if (has_conflict)
        Utils::message("Encountered a merge conflict.");
    return;
}
