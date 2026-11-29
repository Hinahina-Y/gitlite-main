#include "../include/Remote.h"
#include "../include/Status.h"
#include "../include/Text.h"
#include "../include/Utils.h"
#include "../include/GitliteException.h"

Remote::Remote(const std::string &remote_name)
{
    name = remote_name;
}

void Remote::ReadRemotePath() // 从本地文件中获得remote仓库地址,需保证remote文件存在
{
    if (!RemoteExist(name))
        throw GitliteException("Failed when trying to read an unexisting remote file.");
    path = Utils::readContentsAsString(TextHandle::NameToRemotePath(name));
    if (!path.empty() && path.back() != '/') // 内部统一补全尾斜杠；保存的内容保持原样
        path += '/';
}

bool Remote::NamespaceConfilt()
{
    return Utils::isFile(TextHandle::NameToBranchPath(name)) || Utils::isFile(TextHandle::NameToRemotePath(name));
}

bool Remote::RemoteExist(const std::string &remote_name)
{
    return Utils::isFile(TextHandle::NameToRemotePath(remote_name));
}

bool Remote::RemoteGitliteExist() // 判断remote仓库是否存在,需要先存储好path
{
    return TextHandle::IsGitlite(path) && Utils::isDirectory(path);
}

void Remote::SaveRemotePath(const std::string &gitlitepath)
{
    Utils::writeContents(TextHandle::NameToRemotePath(name), gitlitepath);
}

void Remote::RemoveRemote() // 删除本地的该remote指针
{
    remove(TextHandle::NameToRemotePath(name).c_str());
}

void Remote::UploadAll() // 将本地对象库中的全部对象复制到远程对象库，不覆盖远程已有对象
{
    const char *types[] = {"blob", "commit", "snapshot"};
    for (int t = 0; t < 3; ++t)
    {
        std::vector<std::string> files = Utils::plainFilenamesIn(TextHandle::SHAToObjectPath(types[t], ""));
        for (size_t i = 0; i < files.size(); ++i)
        {
            std::string file_id = TextHandle::SHAToObjectPath(types[t], files[i], path);
            if (!Utils::isFile(file_id))
                Utils::writeContents(file_id, Utils::readContents(TextHandle::SHAToObjectPath(types[t], files[i])));
        }
    }
}

void Remote::DownloadAll() // 将远程对象库中的全部对象复制到本地对象库，不覆盖本地已有对象
{
    const char *types[] = {"blob", "commit", "snapshot"};
    for (int t = 0; t < 3; ++t)
    {
        std::vector<std::string> files = Utils::plainFilenamesIn(TextHandle::SHAToObjectPath(types[t], "", path));
        for (size_t i = 0; i < files.size(); ++i)
        {
            std::string file_id = TextHandle::SHAToObjectPath(types[t], files[i]);
            if (!Utils::isFile(file_id))
                Utils::writeContents(file_id, Utils::readContents(TextHandle::SHAToObjectPath(types[t], files[i], path)));
        }
    }
}

void Remote::Push(const std::string &remote_branch_name)
{
    ReadRemotePath();
    if (!RemoteGitliteExist()) // 远程仓库不存在
        Utils::exitWithMessage("Remote directory not found.");
    Branch local_branch;
    Commit current_commit(local_branch.GetCommitId());
    if (Branch::BranchExist(remote_branch_name, path))
    {
        Branch remote_branch(path, remote_branch_name);
        if (!Commit::CommitExist(remote_branch.GetCommitId())) // 对应commit不存在于本地
            Utils::exitWithMessage("Please pull down remote changes before pushing.");

        Commit target_commit(remote_branch.GetCommitId());
        std::map<std::pair<std::time_t, std::string>, LogMessage, Sorting::TimeStringComparator> commits;
        current_commit.FollowingParents(local_branch.GetCommitId(), commits); // 收集所有祖先

        if (commits.find({target_commit.GetTimeTag(), remote_branch.GetCommitId()}) == commits.end())
            Utils::exitWithMessage("Please pull down remote changes before pushing.");

        // 对应提交确实是祖先
        UploadAll();
        remote_branch.SaveBranchHead(local_branch.GetCommitId(), path);
    }
    else // 没有对应分支
    {
        UploadAll();
        Branch::CreateNewBranch(remote_branch_name, local_branch.GetCommitId(), path);
    }
}

void Remote::Fetch(const std::string &remote_branch_name)
{
    ReadRemotePath();
    if (!RemoteGitliteExist())
        Utils::exitWithMessage("Remote directory not found.");
    if (!Branch::BranchExist(remote_branch_name, path)) // 远程没有对应分支
        Utils::exitWithMessage("That remote does not have that branch.");
    Branch remote_branch(path, remote_branch_name);
    DownloadAll(); // 先复制对象，再更新远程跟踪分支
    Branch::CreateNewBranch(name + "/" + remote_branch_name, remote_branch.GetCommitId());
}
