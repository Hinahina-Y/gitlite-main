#ifndef BRANCHNAMES_H
#define BRANCHNAMES_H

#include <algorithm>
#include <dirent.h>
#include <string>
#include <vector>

// 递归枚举 refs 目录下的所有引用文件，返回相对路径（按字典序升序）。
// 分支名允许包含 '/'，例如 fetch 生成的远程跟踪分支 "R1/master"，
// 其引用文件位于 refs/heads/R1/master，因此不能只列顶层文件。
inline std::vector<std::string> ListRefFiles(const std::string &dir_path)
{
    std::vector<std::string> files;
    DIR *dir = opendir(dir_path.c_str());
    if (dir == nullptr)
        return files;

    std::vector<std::string> sub_dirs;
    struct dirent *entry;
    while ((entry = readdir(dir)) != nullptr)
    {
        std::string name(entry->d_name);
        if (name == "." || name == "..")
            continue;
        if (entry->d_type == DT_DIR)
            sub_dirs.push_back(name);
        else if (entry->d_type == DT_REG)
            files.push_back(name);
    }
    closedir(dir);

    for (size_t i = 0; i < sub_dirs.size(); ++i)
    {
        std::vector<std::string> inner = ListRefFiles(dir_path + sub_dirs[i] + "/");
        for (size_t j = 0; j < inner.size(); ++j)
            files.push_back(sub_dirs[i] + "/" + inner[j]);
    }
    std::sort(files.begin(), files.end());
    return files;
}

#endif // BRANCHNAMES_H
