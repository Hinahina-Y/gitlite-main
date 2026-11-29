#ifndef REMOTE_H
#define REMOTE_H

#include "Branch.h"

#include <string>
// 一个处理远程相关逻辑的简单类

class Remote
{
private:
    std::string name; // remote的名字
    std::string path; // remote仓库的地址

    void ReadRemotePath(); // 从本地文件中获得remote仓库地址
    bool RemoteGitliteExist();//判断remote仓库是否存在
    void UploadAll(); // 将本地所有对象传到对应远程仓库中
    void DownloadAll(); // 将远程仓库所有对象传到对应本地仓库中
public:
    Remote(const std::string &remote_name);
    bool NamespaceConfilt(); // 判断这个简单名字是否有命名空间冲突,效果完全与branch里的函数相同，只是为了对称性设置的

    static bool RemoteExist(const std::string &remote_name); // 判断是否存在该名称的remote

    void SaveRemotePath(const std::string &gitlitepath); // 保存远程的仓库地址

    void RemoveRemote(); // 删除操作，调用前需确保存在

    void Push(const std::string &remote_branch_name); // 负责push操作的函数

    void Fetch(const std::string &remote_branch_name); // 负责push操作的函数
};

#endif