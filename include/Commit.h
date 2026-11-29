#ifndef COMMIT_H
#define COMMIT_H

#include <string>
#include <map>
#include <vector>
#include <ctime>

// 建议类：抽象一次提交（消息、时间戳、父提交、文件快照），可自由设计或删除。
// tag 是指向提交的仓库引用，不属于 Commit 对象自身。

namespace Sorting
{
    struct TimeStringComparator
    {
        bool operator()(const std::pair<std::time_t, std::string> &a,
                        const std::pair<std::time_t, std::string> &b) const
        {
            // 时间戳从大到小
            if (a.first != b.first)
            {
                return a.first > b.first;
            }
            // 时间戳相同时，字符串按字典序从小到大
            return a.second < b.second;
        }
    };
};

struct LogMessage // 显示Log需要的额外信息
{
    std::string msg;
    std::string parent;
    std::string vice_parent;
};

struct LogEntry // log 输出的一条记录
{
    std::string commit_id;
    std::time_t time_tag;
    LogMessage log_msg;
};

class Commit
{
private:
    std::string msg;                             // 储存消息的实值
    std::map<std::string, std::string> snapshot; // 储存文件名->blob id的对
    std::string snapshot_id;                     // 存储snapshot的sha1 id
    std::time_t time_tag;
    std::string parent;      // 储存父亲节点的commit id，没有时为NULL
    std::string vice_parent; // 储存第二个父亲节点的commit id，没有为NULL

    std::string PiecingSnapshot() const;
    std::string GetCommitId() const; // 通过commit内容计算commit_id

    void ReadCommit(const std::string &commit_id);     // 读取commit信息
    void ReadSnapshot(const std::string &snapshot_id); // 读取快照信息

public:
    Commit(const std::string &commit_id); // 根据地址读取commit信息
    Commit();                             // 默认初始化

    static bool CommitExist(const std::string &commit_id);//根据id判断对应Id的commit是否存在

    void RenewSnapshot(const std::map<std::string, std::string> &storage);          // 根据暂存区更新快照
    void RenewParent(const std::string &parent_id);                                 // 更新父节点
    void RenewParent(const std::string &parent1_id, const std::string &parent2_id); // 更新父节点
    std::string Committing(std::string commit_msg, std::time_t commit_time = 0);    // 将暂存区的更新存入快照区,并返回本轮的commit id

    bool IsSameWithCurrentVersion(const std::string &file_name, const std::string &file_id) const; // 判断文件是否与当前版本相同
    bool IsTracking(const std::string &file_name) const;                                           // 判断是否跟踪
    const std::map<std::string, std::string> &GetTrackingFiles() const;                            // 返回当前跟踪的所有文件,即snapshot

    std::time_t GetTimeTag() const;//返回提交时间戳

    void FollowingParent(const std::string &commit_id,
                         std::vector<LogEntry> &commits); // 从commit_id起沿第一父提交向上，按遍历顺序记录
    void FollowingParents(const std::string &commit_id,
                          std::map<std::pair<std::time_t, std::string>, LogMessage, Sorting::TimeStringComparator> &commits); // 跟随两个parents向上,会按时间排序
    std::string BreadthFindAncestor(const std::string &commit_id,
                                    const std::map<std::pair<std::time_t, std::string>, LogMessage, Sorting::TimeStringComparator> &commits); // 广度优先搜索,从commit_id起找第一个出现在commits里的祖先

    void Log(const std::string &commit_id); // 进行log的操作
    void LogAll();                          // 进行log的操作

    void RecoverFile(const std::string &file_name);                                                        // 用该提交中的内容覆盖工作区文件，需保证该提交中存在该文件
    void RecoverFiles(const Commit &current_commit);                                                       // 用目标提交覆盖当前提交在工作区的文件
    bool ImproperRecover(const Commit &current_commit, const std::map<std::string, std::string> &storage); // 检查分支覆盖是否有未跟踪文件被覆盖
};
#endif // COMMIT_H
