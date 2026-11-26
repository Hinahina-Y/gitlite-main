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
    };
    std::string head_name;
    std::map<std::string, std::pair<Status, std::string>> storage; // 暂存区的文件->(状态,blog sha值),状态0

public:
    // 元数据目录名，即 ".gitlite"
    static std::string getGitliteDir();
    Repository();                                                     // 默认构造函数，直接读取当前的仓库信息
    explicit operator bool() const;                                   // 判断暂存区是否为空
    void ReadHead();                                                  // 读取当前的头指针，更改自身分支名
    const std::string &GetHeadPath();                                 // 返回记录当前分支头指针的文件地址
    std::string GetCommitId();                                        // 通过分支名返回当前的commit id
    const std::map<std::string, std::string> &GetStorage();           // 将暂存区的storage转成文件->blog id的对并返回
    void WriteBlogs(std::string FileName, std::string FileId) const;  // 将文件转为blogs写入暂存区,name为原文件名，id为sha1 id
    bool IsStorage(const std::string &FileName);                      // 判断某文件是否暂存
    void CancelAdd(const std::string &FileName);                      // 移除暂存区里的文件
    void Add(const std::string &FileName, const std::string &FileId); // 添加文件至暂存区
    void RemoveTag(const std::string &FileName);                      // 添加待删除标记，并且将暂存区里的文件内容清空
    void Clear();                                                     // 清空暂存区
    void RenewStorage();
};

#endif // REPOSITORY_H
