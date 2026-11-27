#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>
#include <map>

// 建议类：抽象仓库的持久化状态，包括 HEAD、分支、标签、暂存区与对象库；
// 可自由扩充或重新设计。
// 注意：main.cpp 的 checkCWD 依赖 getGitliteDir()，请保留该方法。

class Repository
{
private:
    enum class Status
    {
        Staged = 1,
        Removed = 2,
        Modified = 3,
        Deleted = 4,
    };
    std::string head_name;//头指向分支的名称
    std::map<std::string, std::pair<Status, std::string>> storage; // 暂存区的文件名->blog sha值,待删除则blog id为NULL

public:
    // 元数据目录名，即 ".gitlite"
    static std::string getGitliteDir();
    Repository();                                                                            // 默认构造函数，直接读取当前的仓库信息
    explicit operator bool() const;                                                          // 判断暂存区是否为空
    const std::string &GetHeadName();                                                        // 读取HEAD中记录当前的头指针名字并返回
    const std::string &GetHeadPath();                                                        // 返回记录当前分支头指针的文件地址
    std::string GetCommitId();                                                               // 通过分支名返回当前的commit id
    const std::map<std::string, std::string> &GetStorage();                                  // 将暂存区的storage转成文件->blog id的对并返回
    void WriteBlogs(std::string file_name, std::string file_id) const;                       // 将文件转为blogs写入暂存区,name为原文件名，id为sha1 id
    bool IsStorage(const std::string &file_name);                                            // 判断某文件是否暂存
    void CancelAdd(const std::string &file_name);                                            // 移除暂存区里的文件
    void Add(const std::string &file_name, const std::string &file_id);                      // 添加文件至暂存区
    void FileRemoved(const std::string &file_name);                                          // 添加待删除标记，并且将暂存区里的文件内容清空
    void Clear();                                                                            // 清空暂存区
    void RenewStorage();                                                                     // 重新更新一下暂存区索引文件
    void CreateTag(const std::string &tag_name, const std::string &commit_id);               // 创造标签,需提前保证不重名，且commit_id正确
    bool TagExist(const std::string &tag_name);                                              // 检查标签是否重名
    void ListTag();                                                                          // 将标签全部列出
    void ListStatus(const std::vector<std::pair<std::string, std::string>> &tracking_files); // 根据跟踪文件列举status
    bool BranchExist(const std::string &branch_name);                                        // 检查标签名是否存在
    void CreateBranch(const std::string &branch_name, const std::string &commit_id);         // 创造分支,需提前保证不重名
    void SwitchBranch(const std::string &branch_name);         // 切换当前分支
};

#endif // REPOSITORY_H
