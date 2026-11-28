#include "../include/Branch.h"
#include "../include/Commit.h"
#include "../include/Utils.h"
#include "../include/Text.h"
#include "../include/GitliteException.h"

#include <vector>

Branch::Branch()
{
    name = TextHandle::GetFileName(Utils::readContentsAsString("./.gitlite/HEAD"));
    head_commit_id = Utils::readContentsAsString(TextHandle::NameToHeadPath(name));
}

Branch::Branch(const std::string &branch_name)
{
    SetBranch(branch_name);
}

void Branch::SetBranch(const std::string &branch_name)//将分支指针转移到branch-name对应分支上
{
    if (Utils::isFile(TextHandle::NameToHeadPath(branch_name)))
    {
        name = branch_name;
        head_commit_id = Utils::readContentsAsString(TextHandle::NameToHeadPath(name));
    }
}

void Branch::SetBranchHead(const std::string &commit_id)//将分支头设置为commit_id
{
    Utils::writeContents(TextHandle::NameToHeadPath(name),commit_id);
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

bool Branch::BranchExist(const std::string &branch_name)
{
    std::vector<std::string> branches = Utils::plainFilenamesIn("./.gitlite/refs/heads/");
    for (auto i = 0; i < branches.size(); i++)
        if (branch_name == branches[i])
            return true;
    return false;
}

bool Branch::IsBranchHead(const std::string &branch_name, const std::string &commit_id)
{
    Branch branch(branch_name);
    return branch.head_commit_id == commit_id;
}

void Branch::CreateNewBranch(const std::string &branch_name, const std::string &commit_id)
{
    Utils::writeContents(TextHandle::NameToHeadPath(branch_name), commit_id);
}
