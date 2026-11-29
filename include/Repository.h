#ifndef REPOSITORY_H
#define REPOSITORY_H

#include "Branch.h"

#include <string>
#include <vector>
#include <map>

// 建议类：抽象仓库的持久化状态，包括 HEAD、分支、标签、暂存区与对象库；
// 可自由扩充或重新设计。
// 注意：main.cpp 的 checkCWD 依赖 getGitliteDir()，请保留该方法。

class Repository
{
private:
    Branch branch;                              // 当前所指的分支,管理特定的分支信息.仓库对应状态必然是某个分支的头
    std::map<std::string, std::string> storage; // 暂存区的文件名->blog sha值,待删除则blog id为NULL

public:
    // 元数据目录名，即 ".gitlite"
    static std::string getGitliteDir();

    Repository();                                                              // 默认构造函数，直接读取当前的仓库信息

    explicit operator bool() const;                                            // 判断暂存区是否为空

    std::string GetHeadName() const;                                           // 读取HEAD中记录当前的头指针名字并返回
    std::string GetHeadPath() const;                                           // 返回记录当前分支头指针的文件地址
    std::string GetCommitId() const;                                           // 通过分支名返回当前的commit id
    Branch GetBranch() const;                                                  // 返回当前Branch
    const std::map<std::string, std::string> &GetStorage() const;              // 将暂存区的storage转成文件->blog id的对并返回

    bool IsStoraged(const std::string &file_name);                             // 判断某文件是否暂存

    void WriteBlogs(std::string file_name, std::string file_id) const;         // 将文件转为blogs写入暂存区,name为原文件名，id为sha1 id
    void Add(const std::string &file_name, const std::string &file_id);        // 添加文件至暂存区
    void CancelAdd(const std::string &file_name);                              // 移除暂存区里的文件
    void FileRemoved(const std::string &file_name);                            // 添加待删除标记，并且将暂存区里的该文件id设置为NULL

    void Clear();                                                              // 清空暂存区
    static void ClearIndex();                                                  // 一个只与类有关的置空索引文件的函数，似乎暂时没用到
    void RenewStorage();                                                       // 更新一下暂存区索引文件,写入index

    void CreateTag(const std::string &tag_name, const std::string &commit_id); // 创造标签,需提前保证不重名，且commit_id正确
    bool TagExist(const std::string &tag_name);                                // 检查标签是否重名
    void ListTag();                                                            // 将标签全部列出
    
    void SwitchBranch(const std::string &branch_name);                         // 切换当前分支
    void RenewBranchHead(const std::string &commit_id);                        // 将当前头推进至commit_id
    std::string FindForkedPoint(const std::string &branch_name);               // 找到当前branch和branch_name分支的分割点
};

#endif // REPOSITORY_H
