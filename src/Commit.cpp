#include "../include/Utils.h"
#include "../include/Commit.h"
#include "../include/Commit.h"
#include "../include/Text.h"

// 建议类 Commit 的实现文件，可按需使用或删除。

Commit::Commit()
{
    msg = "initial commit";
    snapshot_id = "EMPTY"; // 存储snapshot的sha1 id
    time_tag = 0;
    parent = "EMPTY";
    vice_parent = "EMPTY";
}

Commit::Commit(const std::string &commit_id) // 根据commit_id获得commit
{
    ReadCommit(commit_id);
    ReadSnapshot(snapshot_id);
}

void Commit::ReadCommit(const std::string &commit_id)
{
    if(commit_id=="EMPTY")
        return;
    std::string commit_string = Utils::readContentsAsString(TextHandle::SHA_toObjectPath("commit",commit_id));
    size_t index_left = 8, index_right = 0;
    // 截取msg
    index_right = commit_string.find('\r', index_left);
    msg = commit_string.substr(index_left, index_right - index_left);
    // 截取snapshot_id
    index_left = index_right + 1;
    index_right = commit_string.find('\r', index_left);
    snapshot_id = commit_string.substr(index_left, index_right - index_left);
    // 截取timetag
    index_left = index_right + 1;
    index_right = commit_string.find('\r', index_left);
    time_tag = std::stoi(commit_string.substr(index_left, index_right - index_left));
    // 截取parent
    index_left = index_right + 1;
    index_right = commit_string.find('\r', index_left);
    parent = commit_string.substr(index_left, index_right - index_left);
    // 截取vice_parent
    index_left = index_right + 1;
    index_right = commit_string.find('\r', index_left);
    vice_parent = commit_string.substr(index_left, index_right - index_left);
}

void Commit::ReadSnapshot(const std::string &snapshot_id)
{
    std::string snapshot_string = Utils::readContentsAsString(TextHandle::SHA_toObjectPath("snapshot",snapshot_id)); // 开始截取snapshot
    size_t index_left = 10;
    size_t index_right = snapshot_string.find('\r', index_left);
    while (index_right != std::string::npos)
    {
        std::string key_string;
        key_string = snapshot_string.substr(index_left, index_right - index_left);
        index_left = index_right + 1;
        index_right = snapshot_string.find('\r', index_left);
        snapshot[key_string] = snapshot_string.substr(index_left, index_right - index_left);
        index_left = index_right + 1;
        index_right = snapshot_string.find('\r', index_left);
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
        if (it->second == "EMPTY")
            if (snapshot.find(it->first) != snapshot.end())
                snapshot.erase(it->first);
            else
                snapshot[it->first] = it->second;
    }
    return;
}

void Commit::RenewParent(const std::string& parent_id)
{
    parent=parent_id;
}


std::string Commit::Committing(std::string commit_msg,std::time_t commit_time)
{
    std::string piecing_snapshot_string = PiecingSnapshot();
    snapshot_id = Utils::sha1(piecing_snapshot_string);
    std::string piecing_string = TextHandle::JoinWithNewline((std::string) "Commit:", commit_msg, snapshot_id, std::to_string(time_tag), parent, vice_parent);
    std::string commit_id = Utils::sha1(piecing_string);
    Utils::writeContents(TextHandle::SHA_toObjectPath("commit",commit_id), piecing_string);            // 写commit文件
    Utils::writeContents(TextHandle::SHA_toObjectPath("snapshot",snapshot_id), piecing_snapshot_string); // 写snapshot文件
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

void Commit::Following_parent(const std::string &commit_id,std::map<std::pair<std::time_t,std::string>,std::string,TimeStringComparator>& commits)
{
    parent=commit_id;
    std::string current_id=commit_id;
    do
    {
        ReadCommit(current_id);
        commits[{time_tag,current_id}]=msg;
        current_id=parent;
    } while (current_id!="EMPTY");
}
void Commit::Following_parents(const std::string &commit_id,std::map<std::pair<std::time_t,std::string>,std::string,TimeStringComparator>& commits)
{
    parent=commit_id;
    std::string current_id=commit_id;
    do
    {
        ReadCommit(current_id);
        if(commits.find({time_tag,current_id})!=commits.end())//防止重复遍历
            return;
        commits[{time_tag,current_id}]=msg;
        current_id=parent;
        if(vice_parent!="EMPTY")
            Following_parents(vice_parent,commits);//跟随副parent向上
        //主枝干仍然是主parent
    } while (current_id!="EMPTY");
}

void Commit::Log(const std::string& commit_id)
{
    std::map<std::pair<std::time_t,std::string>,std::string,TimeStringComparator> commits;
    Following_parent(commit_id,commits);
    for(auto it=commits.begin();it!=commits.end();++it)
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
    std::map<std::pair<std::time_t,std::string>,std::string,TimeStringComparator> commits;
    std::vector<std::string> heads=Utils::plainFilenamesIn("./.gitlite/refs/heads/");
    for(auto i=0;i<heads.size();++i)
        Following_parents(Utils::readContentsAsString(Utils::join("./.gitlite/refs/heads/",heads[i])),commits);
    for(auto it=commits.begin();it!=commits.end();++it)
    {
        Utils::message("===");
        Utils::message("commit");
        Utils::message(it->first.second);
        Utils::message(TextHandle::TransformTimeTag(it->first.first));
        Utils::message(it->second);
        Utils::message("");
    }
}