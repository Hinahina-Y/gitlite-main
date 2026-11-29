#include "../include/Branch.h"
#include "../include/Commit.h"
#include "../include/Utils.h"
#include "../include/Text.h"
#include "../include/GitliteException.h"

#include <vector>

Branch::Branch()
{
    std::vector<std::string> branch_path = TextHandle::DivideString(Utils::readContentsAsString("./.gitlite/HEAD"), '/'); // 读取branch的路径并切分,我们确保路径是可以按/切分的
    if (branch_path.size() < 2)                                                                                           // 不知名错误，防止用户手动删除了.gitlite里文件
        throw GitliteException("There is unknown modifies in File:HEAD");
    if (branch_path[branch_path.size() - 2] != "heads") // 复杂路径
        name = Utils::join(branch_path[branch_path.size() - 2], branch_path[branch_path.size() - 1]);
    else
        name = branch_path[branch_path.size() - 1];
    head_commit_id = Utils::readContentsAsString(TextHandle::NameToBranchPath(name));
}

Branch::Branch(const std::string &branch_name)
{
    SetBranch(branch_name);
}

Branch::Branch(const std::string &remote_gitlite_path, const std::string &branch_name) // 通过远程分支仓库地址和分支名创建分支
{
    if (Utils::isFile(TextHandle::NameToBranchPath(branch_name, remote_gitlite_path)))
    {
        name = branch_name;
        head_commit_id = Utils::readContentsAsString(TextHandle::NameToBranchPath(name, remote_gitlite_path));
    }
    else
        throw GitliteException("Failed when Trying to read an unexisting branch file.");
}

void Branch::SetBranch(const std::string &branch_name) // 将分支指针转移到branch-name对应分支上
{
    if (Utils::isFile(TextHandle::NameToBranchPath(branch_name)))
    {
        name = branch_name;
        head_commit_id = Utils::readContentsAsString(TextHandle::NameToBranchPath(name));
    }
    else
        throw GitliteException("Failed when Trying to read an unexisting branch file.");
}

void Branch::SaveBranchHead(const std::string &commit_id, const std::string &gitlite_path) // 将分支头设置为commit_id，并改写分支头的存储文件,默认保存在本地
{
    Utils::writeContents(TextHandle::NameToBranchPath(name, gitlite_path), commit_id);
}

void Branch::RemoveBranch() // 删除存储分支头的文件
{
    remove(TextHandle::NameToBranchPath(name).c_str());
}

const std::string &Branch::GetBranchName() const
{
    return name;
}

std::string Branch::GetCommitId() const
{
    return head_commit_id;
}

std::string Branch::FindForkedPoint(Branch merging_branch)
{
    std::map<std::pair<std::time_t, std::string>, LogMessage, Sorting::TimeStringComparator> commits;
    Commit commit;
    commit.FollowingParents(head_commit_id, commits);
    return commit.BreadthFindAncestor(merging_branch.head_commit_id, commits);
}

bool Branch::NamespaceConfilt(const std::string &simple_name) // 判断一个简单名字是否有命名空间冲突
{
    return Utils::isFile(TextHandle::NameToBranchPath(simple_name)) || Utils::isFile(TextHandle::NameToRemotePath(simple_name));
}

bool Branch::BranchExist(const std::string &branch_name, const std::string &gitlite_path) // 判断是否有同名branch
{
    return Utils::isFile(TextHandle::NameToBranchPath(branch_name, gitlite_path)); // 无论是否是简单名称，都可以按这个方式判断
}

bool Branch::IsBranchHead(const std::string &branch_name, const std::string &commit_id)
{
    Branch branch(branch_name);
    return branch.head_commit_id == commit_id;
}

void Branch::CreateNewBranch(const std::string &branch_name, const std::string &commit_id, const std::string &gitlite_path)
{
    Utils::writeContents(TextHandle::NameToBranchPath(branch_name, gitlite_path), commit_id);
}
