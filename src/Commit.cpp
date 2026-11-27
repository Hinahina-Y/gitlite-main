#include "../include/Utils.h"
#include "../include/Status.h"
#include "../include/GitliteIgnore.h"
#include "../include/Text.h"

// 建议类 Commit 的实现文件，可按需使用或删除。

Commit::Commit()
{
    msg = "initial commit";
    snapshot_id = "NULL"; // 存储snapshot的sha1 id
    time_tag = 0;
    parent = "NULL";
    vice_parent = "NULL";
}

Commit::Commit(const std::string &commit_id) // 根据commit_id获得commit
{
    ReadCommit(commit_id);
    ReadSnapshot(snapshot_id);
}

void Commit::ReadCommit(const std::string &commit_id)
{
    if (commit_id == "NULL")
        return;
    std::vector<std::string> commit_strings = TextHandle::DivideString(Utils::readContentsAsString(TextHandle::SHAToObjectPath("commit", commit_id)), '\n'); // 读取commit串并划分
    msg = commit_strings[1];                                                                                                                                 // 截取msg
    snapshot_id = commit_strings[2];                                                                                                                         // 截取snapshot_id
    time_tag = std::stoi(commit_strings[3]);                                                                                                                 // 截取timetag
    parent = commit_strings[4];                                                                                                                              // 截取parent
    vice_parent = commit_strings[5];                                                                                                                         // 截取vice_parent
}

void Commit::ReadSnapshot(const std::string &snapshot_id)
{
    std::vector<std::string> snapshot_strings = TextHandle::DivideString(Utils::readContentsAsString(TextHandle::SHAToObjectPath("snapshot", snapshot_id)), '\n'); // 读取snapshot并划分
    size_t i = 1;
    while (i < snapshot_strings.size())
    {
        snapshot[snapshot_strings[i]] = snapshot_strings[i + 1];
        i += 2;
    }
}

std::string Commit::PiecingSnapshot() const
{
    std::string snapshot_string = "Snapshot:" + std::to_string(snapshot.size());
    for (auto it = snapshot.begin(); it != snapshot.end(); ++it)
    {
        snapshot_string += 'r' + TextHandle::JoinWithNewline(it->first, it->second);
    }
    return snapshot_string;
}

std::string Commit::GetCommitId() const
{
    std::string piecing_string = TextHandle::JoinWithNewline((std::string) "Commit:", msg, snapshot_id, std::to_string(time_tag), parent, vice_parent);
    return Utils::sha1(piecing_string);
}

void Commit::RenewSnapshot(const std::map<std::string, std::string> &storage)
{
    for (auto it = storage.begin(); it != storage.end(); ++it)
    {
        if (it->second == "NULL")
            if (snapshot.find(it->first) != snapshot.end())
                snapshot.erase(it->first);
            else
                snapshot[it->first] = it->second;
    }
    return;
}

void Commit::RenewParent(const std::string &parent_id)
{
    parent = parent_id;
}

std::string Commit::Committing(std::string commit_msg, std::time_t commit_time)
{
    std::string piecing_snapshot_string = PiecingSnapshot();
    snapshot_id = Utils::sha1(piecing_snapshot_string);
    std::string piecing_string = TextHandle::JoinWithNewline((std::string) "Commit:", commit_msg, snapshot_id, std::to_string(time_tag), parent, vice_parent);
    std::string commit_id = Utils::sha1(piecing_string);
    Utils::writeContents(TextHandle::SHAToObjectPath("commit", commit_id), piecing_string);              // 写commit文件
    Utils::writeContents(TextHandle::SHAToObjectPath("snapshot", snapshot_id), piecing_snapshot_string); // 写snapshot文件
    return commit_id;
}

bool Commit::SameWithCurrentVersion(const std::string &FileName, const std::string &FileId)
{
    return snapshot.find(FileName) != snapshot.end() && snapshot[FileName] == FileId;
}

bool Commit::IsTracking(const std::string &FileName)
{
    return snapshot.find(FileName) != snapshot.end();
}

const std::map<std::string, std::string> &Commit::GetTrackingFiles() const
{
    return snapshot;
}

void Commit::Following_parent(const std::string &commit_id, std::map<std::pair<std::time_t, std::string>, std::string, Sorting::TimeStringComparator> &commits)
{
    parent = commit_id;
    std::string current_id = commit_id;
    do
    {
        ReadCommit(current_id);
        commits[{time_tag, current_id}] = msg;
        current_id = parent;
    } while (current_id != "NULL");
}
void Commit::Following_parents(const std::string &commit_id, std::map<std::pair<std::time_t, std::string>, std::string, Sorting::TimeStringComparator> &commits)
{
    parent = commit_id;
    std::string current_id = commit_id;
    do
    {
        ReadCommit(current_id);
        if (commits.find({time_tag, current_id}) != commits.end()) // 防止重复遍历
            return;
        commits[{time_tag, current_id}] = msg;
        current_id = parent;
        if (vice_parent != "NULL")
            Following_parents(vice_parent, commits); // 跟随副parent向上
        // 主枝干仍然是主parent
    } while (current_id != "NULL");
}

void Commit::Log(const std::string &commit_id)
{
    std::map<std::pair<std::time_t, std::string>, std::string, Sorting::TimeStringComparator> commits;
    Following_parent(commit_id, commits);
    for (auto it = commits.begin(); it != commits.end(); ++it)
    {
        Utils::message("===");
        Utils::message("commit");
        Utils::message(it->first.second);
        Utils::message(TextHandle::TransformTimeTag(it->first.first));
        Utils::message(it->second);
        Utils::message("");
    }
}

void Commit::LogAll()
{
    std::map<std::pair<std::time_t, std::string>, std::string, Sorting::TimeStringComparator> commits;
    std::vector<std::string> heads = Utils::plainFilenamesIn("./.gitlite/refs/heads/"); // 沿头节点遍历
    for (auto i = 0; i < heads.size(); ++i)
        Following_parents(Utils::readContentsAsString(Utils::join("./.gitlite/refs/heads/", heads[i])), commits);
    heads = Utils::plainFilenamesIn("./.gitlite/ref/tags/"); // 沿标签
    for (auto i = 0; i < heads.size(); ++i)
        Following_parents(TextHandle::DivideString(Utils::readContentsAsString(Utils::join("./.gitlite/refs/heads/", heads[i])), '/r')[1], commits);
    for (auto it = commits.begin(); it != commits.end(); ++it)
    {
        Utils::message("===");
        Utils::message("commit");
        Utils::message(it->first.second);
        Utils::message(TextHandle::TransformTimeTag(it->first.first));
        Utils::message(it->second);
        Utils::message("");
    }
}

void Commit::RecoverFile(const std::string &file_name)
{
    // 先读取该提交文件对应的blog，用其中的内容覆盖工作区
    Utils::writeContents(file_name, Utils::readContents(TextHandle::SHAToObjectPath("blog", snapshot[file_name])));
}

void Commit::RecoverFiles(const Commit &current_commit)
{
    for (auto it = snapshot.begin(); it != snapshot.end(); ++it) // 目标提交的文件
    {
        Utils::writeContents(it->first, Utils::readContents(TextHandle::SHAToObjectPath("blog", it->second)));
    }
    for (auto it = current_commit.snapshot.begin(); it != current_commit.snapshot.end(); ++it)
    {
        if (snapshot.find(it->first) == snapshot.end()) // 当前提交有，目标提交无
        {
            Utils::restrictedDelete(it->first);
        }
    }
}

bool Commit::ImproperRecover(const Commit &current_commit, const std::map<std::string, std::string> &storage)
{
    for (auto it = snapshot.begin(); it != snapshot.end(); ++it)
        if (TextHandle::IsExists(it->first) && Status::IsUntracked(current_commit, storage, it->first)) // 存在且未被跟踪
            if (!GitliteIgnore::IsIgnored(it->first))                                                   // 且没有被忽略
                return true;
    return false;
    // untracked;
}