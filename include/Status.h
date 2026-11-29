#ifndef STATUS_H
#define STATUS_H

#include "Commit.h"
#include "Repository.h"

// 处理文件当前状态，附加管理工作区状态的类
class Status
{
private:
    static void Output(const std::string &title, const std::vector<std::string> &strings, bool newline = false); // 一个通用的输出函数,newline表示末尾是否额外加一行分行
    static void OutputBranches(const Repository &repository);                                                    // 输出分支信息

    static std::string MergeConflictFile(const std::string &file1_id, const std::string &file2_id); // 通过两个文件的blog id，返回合并后结果

public:
    static bool IsUntracked(const Commit &commit, const Repository &repository, const std::string &file_name);                      // 若文件未被当前提交跟踪&未被add，则返回True
    static bool IsUntracked(const Commit &commit, const std::map<std::string, std::string> &storage, const std::string &file_name); // 同上，但是参数可以是仓库

    static bool IsExist(const std::string &file_name); // 判断文件是否存在于工作区.这个可以用Utils里的函数直接实现，写这个函数仅仅是为了和Commit和Repository里的存在函数对齐

    static bool IsSameStatus(const Commit &commit1, const Commit &commit2, std::string file_name); // 查看对应文件在两个提交中是否一致

    static void ListStatus(const Commit &commit, const Repository &repository);                                                     // 根据当前提交和暂存区例举所有文件的状态
    static void LogStatus(const std::map<std::pair<std::time_t, std::string>, LogMessage, Sorting::TimeStringComparator> &commits); // 输出log

    static void Reset(const std::string commit_id); // 用目标提交+当前提交+当前仓库重置当前的工作区

    static void MergeConflict(const std::map<std::string, std::string> &tracking_files1,
                              const std::map<std::string, std::string> &tracking_files2,
                              Repository &repository, const std::string &file_name); // 遇到冲突的处理函数

    static bool ImproperMerge(const std::string current_commit_id,
                              const std::string target_commit_id,
                              const std::string forked_commit_id); // 判断合并时是否会有未跟踪文件错误

    static void Merge(const std::string current_commit_id,
                      const std::string target_commit_id,
                      const std::string forked_commit_id,
                      Repository &repository); // 合并操作，利用如上的三个commit，和工作区，还有暂存区完成合并（对工作区和暂存区的工作)
};

#endif