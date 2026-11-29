#ifndef BRANCH_H
#define BRANCH_H

#include <string>
class Branch
{
private:
    std::string name;           // 分支名字,可能是形如[remote name]/branch name
    std::string head_commit_id; // 分支头提交的id

public:
    Branch();                                                                       // 默认初始化
    Branch(const std::string &branch_name);                                         // 通过分支名创建分支
    Branch(const std::string &remote_gitlite_path, const std::string &branch_name); // 通过远程分支仓库地址和分支名创建分支

    void SetBranch(const std::string &branch_name);
    void SaveBranchHead(const std::string &commit_id, const std::string &gitlite_path = "./.gitlite/"); // 将分支头文件保存为commit_id,默认保存在本地分支

    void RemoveBranch(); // 删除该branch

    const std::string &GetBranchName() const;
    std::string GetBranchPath() const;
    std::string GetCommitId() const; // 返回当前分支指向头节点的Commit_id

    static bool IsSimpleName(const std::string &branch_name);                                                 // 判断是否是简单名称
    static bool NamespaceConfilt(const std::string &simple_name);                                             // 判断一个简单名字是否有命名空间冲突
    static bool BranchExist(const std::string &branch_name, const std::string &gitlite_path = "./.gitlite/"); // 判断是否有同名branch
    static bool IsBranchHead(const std::string &branch_name, const std::string &commit_id);                   // 判断commit_id是否是该本地分支的头
    static void CreateNewBranch(const std::string &branch_name, const std::string &commit_id,
                                const std::string &gitlite_path = "./.gitlite/"); // 创键新分支，若有重名，则会覆盖先前的

    std::string FindForkedPoint(Branch merging_branch); // 返回本分支和待合并分支的分割点commit_id
};

#endif