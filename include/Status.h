#ifndef STATUS_H
#define STATUS_H

#include "Commit.h"
#include "Repository.h"

// 处理文件当前状态的类
class Status
{
private:
    static void Output(const std::string &title, const std::vector<std::string>& strings,bool newline=false);      // 一个通用的输出函数,newline表示末尾是否额外加一行分行
    static void OutputBranches(const Repository &repository); // 输出分支信息

public:
    static bool IsUntracked(const Commit &commit, const Repository &repository, const std::string &file_name);                      // 若文件未被当前提交跟踪&未被add，则返回True
    static bool IsUntracked(const Commit &commit, const std::map<std::string, std::string> &storage, const std::string &file_name); // 同上，但是参数可以是仓库
    static void ListStatus(const Commit &commit, const Repository &repository);                                                     // 根据当前提交和暂存区例举所有文件的状态
    static void LogStatus(const std::map<std::pair<std::time_t, std::string>, LogMessage, Sorting::TimeStringComparator>& commits);//输出log
};

#endif