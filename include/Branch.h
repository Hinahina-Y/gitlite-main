#ifndef BRANCH_H
#define BRANCH_H

#include <string>
class Branch
{
private:
    std::string name;
    std::string head_commit_id; // 分支头提交的id

public:
    Branch();
    Branch(const std::string &branch_name);
    void SetBranch(const std::string &branch_name);
    void SetBranchHead(const std::string &commit_id); // 将分支头设置为commit_id
    const std::string &GetBranchName() const;
    std::string GetCommitId() const;                    // 返回当前分支指向头节点的Commit_id
    std::string FindForkedPoint(Branch merging_branch); // 返回本分支和待合并分支的分割点commit_id
    static bool BranchExist(const std::string &branch_name);
    static bool IsBranchHead(const std::string &branch_name, const std::string &commit_id);    // 判断commit_id是否是该分支的头
    static void CreateNewBranch(const std::string &branch_name, const std::string &commit_id); // 创造新分支，若有重名，则会覆盖先前的
};

#endif