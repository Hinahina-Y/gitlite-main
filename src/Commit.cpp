#include "../include/Utils.h"
#include "../include/Status.h"
#include "../include/GitliteIgnore.h"
#include "../include/Text.h"

#include <queue>
#include <set>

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
    if (!CommitExist(commit_id))//对应commit不存在
    {
        msg = "NULL";
        snapshot_id = "NULL"; // 存储snapshot的sha1 id
        time_tag = 0;
        parent = "NULL";
        vice_parent = "NULL";
        return;
    }
    ReadCommit(commit_id);
    ReadSnapshot(snapshot_id);
}

bool Commit::CommitExist(const std::string &commit_id)
{
    if(commit_id=="NULL"||!Utils::isFile(TextHandle::SHAToObjectPath("commit", commit_id)))
        return false;
    return true;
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
    if (snapshot_id == "NULL")
        return;

    std::vector<std::string> snapshot_strings = TextHandle::DivideString(Utils::readContentsAsString(TextHandle::SHAToObjectPath("snapshot", snapshot_id)), '\n'); // 读取snapshot并划分
    size_t i = 1;
    while (i < snapshot_strings.size())
    {
        snapshot[snapshot_strings[i]] = snapshot_strings[i + 1];
        i += 2;
    }
}

std::string Commit::PiecingSnapshot() const // snapshot存储规则:Snapshot:+文件数+'\n'+（文件名+\n+文件id)
{
    std::string snapshot_string = "Snapshot:" + std::to_string(snapshot.size()) + '\n';
    for (auto it = snapshot.begin(); it != snapshot.end(); ++it)
    {
        snapshot_string += TextHandle::JoinWithNewline(it->first, it->second);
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
        {
            if (snapshot.find(it->first) != snapshot.end())
                snapshot.erase(it->first);
        }
        else
            snapshot[it->first] = it->second;
    }
    return;
}

void Commit::RenewParent(const std::string &parent_id)
{
    parent = parent_id;
}

void Commit::RenewParent(const std::string &parent1_id, const std::string &parent2_id)
{
    parent = parent1_id;
    vice_parent = parent2_id;
}

std::string Commit::Committing(std::string commit_msg, std::time_t commit_time) // 依照commit_time写新提交而非内部的time_tag
{
    std::string piecing_snapshot_string = PiecingSnapshot();
    snapshot_id = Utils::sha1(piecing_snapshot_string);
    std::string piecing_string = TextHandle::JoinWithNewline((std::string) "Commit:", commit_msg, snapshot_id, std::to_string(commit_time), parent, vice_parent);
    std::string commit_id = Utils::sha1(piecing_string);
    Utils::writeContents(TextHandle::SHAToObjectPath("commit", commit_id), piecing_string);              // 写commit文件
    Utils::writeContents(TextHandle::SHAToObjectPath("snapshot", snapshot_id), piecing_snapshot_string); // 写snapshot文件
    return commit_id;
}

bool Commit::IsSameWithCurrentVersion(const std::string &FileName, const std::string &FileId) const
{
    return snapshot.find(FileName) != snapshot.end() && snapshot.at(FileName) == FileId;
}

bool Commit::IsTracking(const std::string &FileName) const
{
    return snapshot.find(FileName) != snapshot.end();
}

const std::map<std::string, std::string> &Commit::GetTrackingFiles() const
{
    return snapshot;
}

std::time_t Commit::GetTimeTag() const
{
    return time_tag;
}

void Commit::FollowingParent(const std::string &commit_id, std::map<std::pair<std::time_t, std::string>, LogMessage, Sorting::TimeStringComparator> &commits) // 从commit_id起，跟着主parent向上,并将内容存入commits中，commits存储时间+id->message的映射,过程会改变该对象
{
    parent = commit_id;
    std::string current_id = commit_id;
    do
    {
        ReadCommit(current_id);
        commits[{time_tag, current_id}] = {msg, parent, vice_parent};
        current_id = parent;
    } while (current_id != "NULL");
}

void Commit::FollowingParents(const std::string &commit_id, std::map<std::pair<std::time_t, std::string>, LogMessage, Sorting::TimeStringComparator> &commits) // 沿双亲向上，会改变自身
{
    parent = commit_id;
    std::string current_id = commit_id;
    do
    {
        ReadCommit(current_id);
        if (commits.find({time_tag, current_id}) != commits.end()) // 防止重复遍历
            return;

        commits[{time_tag, current_id}] = {msg, parent, vice_parent};
        current_id = parent;
        if (vice_parent != "NULL")
            FollowingParents(vice_parent, commits); // 跟随副parent向上
        // 主枝干仍然是主parent
    } while (current_id != "NULL");
}

std::string Commit::BreadthFindAncestor(const std::string &commit_id,
                                        const std::map<std::pair<std::time_t, std::string>, LogMessage, Sorting::TimeStringComparator> &commits) // 广度优先搜索,从commit_id起找第一个出现在commits里的祖先
{
    std::string current_id = commit_id;
    ReadCommit(current_id);
    if (commits.find({time_tag, current_id}) != commits.end())
        return current_id;

    std::queue<std::string> commit_queue;
    Commit temp_commit;
    std::string temp_commit_id;
    commit_queue.push(current_id);

    while (!commit_queue.empty())
    {
        current_id = commit_queue.front();
        commit_queue.pop();
        ReadCommit(current_id);
        // parent一定非空，因为初始提交不会进入到这个环节
        if (vice_parent != "NULL") // 有第二个父亲
        {
            current_id = parent;
            temp_commit_id = vice_parent;
            ReadCommit(current_id);
            temp_commit.ReadCommit(temp_commit_id);
            if (commits.find({time_tag, current_id}) != commits.end())
                return current_id;
            if (commits.find({temp_commit.time_tag, temp_commit_id}) != commits.end())
                return temp_commit_id;
            commit_queue.push(current_id);
            commit_queue.push(temp_commit_id);
        }
        else
        {
            current_id = parent;
            ReadCommit(current_id);
            if (commits.find({time_tag, current_id}) != commits.end())
                return current_id;
            commit_queue.push(current_id);
        }
    }
    return "NULL";
}

void Commit::Log(const std::string &commit_id)
{
    std::map<std::pair<std::time_t, std::string>, LogMessage, Sorting::TimeStringComparator> commits;
    FollowingParent(commit_id, commits);
    Status::LogStatus(commits);
}

void Commit::LogAll() // 沿所有向上，目前没有实现远程
{
    std::map<std::pair<std::time_t, std::string>, LogMessage, Sorting::TimeStringComparator> commits;
    std::vector<std::string> heads = Utils::plainFilenamesIn("./.gitlite/refs/heads/"); // 沿头节点遍历
    for (size_t i = 0; i < heads.size(); ++i)
        FollowingParents(Utils::readContentsAsString(Utils::join("./.gitlite/refs/heads/", heads[i])), commits);

    heads = Utils::plainFilenamesIn("./.gitlite/ref/tags/"); // 沿标签
    for (size_t i = 0; i < heads.size(); ++i)
        FollowingParents(TextHandle::DivideString(Utils::readContentsAsString(Utils::join("./.gitlite/refs/heads/", heads[i])), '\r')[1], commits);

    Status::LogStatus(commits);
}

void Commit::RecoverFile(const std::string &file_name)
{
    // 先读取该提交文件对应的blog，用其中的内容覆盖工作区
    Utils::writeContents(file_name, Utils::readContents(TextHandle::SHAToObjectPath("blog", snapshot[file_name])));
}

void Commit::RecoverFiles(const Commit &current_commit)
{
    for (auto it = snapshot.begin(); it != snapshot.end(); ++it) // 目标提交的文件,重写
        Utils::writeContents(it->first, Utils::readContents(TextHandle::SHAToObjectPath("blog", it->second)));

    for (auto it = current_commit.snapshot.begin(); it != current_commit.snapshot.end(); ++it)
        if (snapshot.find(it->first) == snapshot.end()) // 当前提交有，目标提交无的文件，删除
            Utils::restrictedDelete(it->first);
}

bool Commit::ImproperRecover(const Commit &current_commit, const std::map<std::string, std::string> &storage)
{
    for (auto it = snapshot.begin(); it != snapshot.end(); ++it)
        if (Status::IsExist(it->first) && Status::IsUntracked(current_commit, storage, it->first)) // 存在且未被跟踪
            if (!GitliteIgnore::IsIgnored(it->first))                                              // 且没有被忽略
                return true;
    return false;
    // untracked;
}
