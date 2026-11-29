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

void Remote::UploadAll()
{
    std::vector<std::string> files = Utils::plainFilenamesIn(TextHandle::SHAToObjectPath("blog", ""));
    for (size_t i = 0; i < files.size(); i++)
    {
        if (!Utils::isFile(TextHandle::SHAToObjectPath("blog", files[i], path)))
            Utils::writeContents(TextHandle::SHAToObjectPath("blog", files[i], path), Utils::readContents(TextHandle::SHAToObjectPath("blog", files[i])));
    }

    files = Utils::plainFilenamesIn(TextHandle::SHAToObjectPath("commit", ""));
    for (size_t i = 0; i < files.size(); i++)
    {
        if (!Utils::isFile(TextHandle::SHAToObjectPath("commit", files[i], path)))
            Utils::writeContents(TextHandle::SHAToObjectPath("commit", files[i], path), Utils::readContents(TextHandle::SHAToObjectPath("blog", files[i])));
    }
}

void Remote::DownloadAll()
{
    std::vector<std::string> files = Utils::plainFilenamesIn(TextHandle::SHAToObjectPath("blog", "", path));
    for (size_t i = 0; i < files.size(); i++)
    {
        if (!Utils::isFile(TextHandle::SHAToObjectPath("blog", files[i])))
            Utils::writeContents(TextHandle::SHAToObjectPath("blog", files[i]), Utils::readContents(TextHandle::SHAToObjectPath("blog", files[i], path)));
    }

    files = Utils::plainFilenamesIn(TextHandle::SHAToObjectPath("commit", "", path));
    for (size_t i = 0; i < files.size(); i++)
    {
        if (!Utils::isFile(TextHandle::SHAToObjectPath("commit", files[i])))
            Utils::writeContents(TextHandle::SHAToObjectPath("commit", files[i]), Utils::readContents(TextHandle::SHAToObjectPath("blog", files[i], path)));
    }
}

void Remote::Push(const std::string &remote_branch_name)
{
    ReadRemotePath();
    if (!RemoteGitliteExist())//远程仓库不存在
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
    else//没有对应分支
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
    if(!Branch::BranchExist(remote_branch_name,path))//没有对应分支
        Utils::exitWithMessage("That remote does not have that branch.");
    Branch local_branch;
    Branch remote_branch(path, remote_branch_name);
    DownloadAll();
    local_branch.CreateNewBranch(name+"/"+remote_branch_name,remote_branch.GetCommitId());
}