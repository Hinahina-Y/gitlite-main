#include "../include/SomeObj.h"
#include "../include/Utils.h"
#include "../include/Status.h"
#include "../include/Text.h"
#include "../include/GitliteIgnore.h"

SomeObj::SomeObj() {}

// ---------------- Subtask 1：init / add / commit / rm ----------------

void SomeObj::init()
{
    // TODO: 创建 .gitlite 目录、initial commit 与 master 分支
    if (Utils::isDirectory("./.gitlite"))
    {
        Utils::exitWithMessage("A Gitlite version-control system already exists in the current directory.");
    }
    Utils::createDirectories("./.gitlite");
    Commit init_commit;                                               // 创建初始提交
    std::string commit_id = init_commit.Committing("initial commit"); // 完成初始提交并获得初始commit id
    Utils::writeContents("./.gitlite/refs/heads/master", commit_id);  // 创建branch-master并将初始commit id写入其中
    Utils::writeContents("./.gitlite/HEAD", "ref:refs/heads/master"); // 创建管理当前头文件的HEAD并将master写入其中
    Utils::writeContents("./.gitlite/index", "Index:\n");             // 创造管理暂存区的index文件并置空
    return;
}

void SomeObj::add(const std::string &file_name)
{
    // TODO: 将文件的当前内容加入暂存区
    Repository repository;
    Commit current_commit(repository.GetCommitId()); // 获得上一轮的commit信息
    if (!TextHandle::IsExists(file_name))            // 错误处理
        Utils::exitWithMessage("File does not exist.");
    if (Status::IsUntracked(current_commit, repository, file_name) && GitliteIgnore::IsIgnored(file_name)) // 未被跟踪且被忽略，静默处理
        return;
    std::string file_id = Utils::sha1(Utils::readContents(file_name));
    if (current_commit.SameWithCurrentVersion(file_name, file_id))
        repository.CancelAdd(file_name);
    else
    {
        repository.Add(file_name, file_id);        // 加入索引表
        repository.WriteBlogs(file_name, file_id); // 存储blog文件
    }
    repository.RenewStorage();
    // 还没有完成标记处理和删除处理
}

void SomeObj::commit(const std::string &msg)
{
    // TODO: 将暂存区保存为新提交，并推进当前分支
    if (TextHandle::EmptyMessage(msg)) // 消息为空
        Utils::exitWithMessage("Please enter a commit message.");
    Repository repository;
    Commit current_commit(repository.GetCommitId()); // 获得上一轮的commit信息
    if (!repository)                                 // 暂存区为空
        Utils::exitWithMessage("No changes added to the commit.");
    current_commit.RenewSnapshot(repository.GetStorage());                      // 更新快照区
    repository.Clear();                                                         // 清空暂存区
    current_commit.RenewParent(repository.GetCommitId());                       // 更新父节点
    std::string commit_id = current_commit.Committing(msg, std::time(nullptr)); // 完成提交并获得id
    Utils::writeContents(repository.GetHeadPath(), commit_id);                  // 推动分支，记录最新的头指针
}

void SomeObj::rm(const std::string &file_name)
{
    // TODO: 将文件取消暂存，或标记为待删除
    Repository repository;
    Commit current_commit(repository.GetCommitId()); // 获得上一轮的commit信息
    if (current_commit.IsTracking(file_name))        // 跟踪中，直接删除文件
    {
        if (Utils::restrictedDelete(file_name)) // 成功删除
            repository.FileRemoved(file_name);
    }
    else if (repository.IsStoraged(file_name)) // 添加，未被提交跟踪
        repository.CancelAdd(file_name);
    else // 错误处理
        Utils::exitWithMessage("No reason to remove the file.");
}

// ---------------- Subtask 2：log / global-log / tag ----------------

void SomeObj::log()
{
    // TODO: 从当前提交沿第一个父提交打印日志
    Repository repository;
    Commit loging_commit;
    loging_commit.Log(repository.GetCommitId());
}

void SomeObj::globalLog()
{
    // TODO: 从所有本地分支、远程跟踪分支和标签出发，输出全部可达提交并按规范排序
    Commit loging_commit;
    loging_commit.LogAll();
    // 远程分支先没完成
}

void SomeObj::listTags()
{
    // TODO: 按字典序打印所有标签及其目标提交 id
    Repository repository;
    repository.ListTag();
}

void SomeObj::tag(const std::string &tag_name)
{
    // TODO: 为当前提交创建轻量标签
    Repository repository;
    if (repository.TagExist(tag_name))
        Utils::exitWithMessage("A tag with that name already exists.");
    repository.CreateTag(tag_name, repository.GetCommitId());
}

void SomeObj::tag(const std::string &tag_name, const std::string &revision)
{
    // TODO: 为指定提交或标签所指提交创建轻量标签
    Repository repository;
    if (repository.TagExist(tag_name))
        Utils::exitWithMessage("A tag with that name already exists.");
    std::string commit_id = TextHandle::ParsingRevision(revision);
    if (commit_id[0] == '\n')
        Utils::exitWithMessage("No commit with that id exists.");
    repository.CreateTag(tag_name, commit_id);
}

// ---------------- Subtask 3：status / branch / rm-branch ----------------

void SomeObj::status()
{
    // TODO: 显示分支、暂存区、未暂存修改与未跟踪文件
    Repository repository;
    Commit current_commit(repository.GetCommitId());
    Status::ListStatus(current_commit, repository);
}

void SomeObj::branch(const std::string &branch_name)
{
    // TODO: 新建指向当前提交的分支，不切换
    Repository repository;
    if (repository.BranchExist(branch_name))
        Utils::exitWithMessage("A branch with that name already exists.");
    repository.CreateBranch(branch_name, repository.GetCommitId());
}

void SomeObj::rmBranch(const std::string &branch_name)
{
    // TODO: 删除分支指针，不删除其提交
    Repository repository;
    if (!repository.BranchExist(branch_name))
        Utils::exitWithMessage("A branch with that name does not exist.");
    if (branch_name == repository.GetHeadName())
        Utils::exitWithMessage("Cannot remove the current branch.");
    remove(TextHandle::NameToHeadPath(branch_name).c_str()); // 删除存储分支头的文件
}

// ---------------- Subtask 4：checkout / reset ----------------

void SomeObj::checkoutBranch(const std::string &branch_name)
{
    // TODO: 切换到指定分支
    Repository repository;
    if (!repository.BranchExist(branch_name))
        Utils::exitWithMessage("No such branch exists.");
    if (repository.GetHeadName() == branch_name)
        Utils::exitWithMessage("No need to checkout the current branch.");
    Commit current_commit(repository.GetCommitId());
    Commit checkout_commit(TextHandle::GetCommitIdFromBranchHead(branch_name));
    if (checkout_commit.ImproperRecover(current_commit, repository.GetStorage()))
        Utils::exitWithMessage("There is an untracked file in the way; delete it, or add and commit it first.");
    repository.Clear();                           // 清空暂存区
    repository.SwitchBranch(branch_name);         // 切换分支
    checkout_commit.RecoverFiles(current_commit); // 覆盖文件
}

void SomeObj::checkoutFile(const std::string &file_name)
{
    // TODO: 用当前提交中的版本覆盖工作目录中的文件
    Repository repository;
    Commit current_commit(repository.GetCommitId());
    if (!current_commit.IsTracking(file_name))
        Utils::exitWithMessage("File does not exist in that commit.");
    current_commit.RecoverFile(file_name);
}

void SomeObj::checkoutFileInCommit(const std::string &revision, const std::string &file_name)
{
    // TODO: 用指定 revision 的版本覆盖工作文件，支持标签与 id 缩写
    Repository repository;
    std::string commit_id = TextHandle::ParsingRevision(revision);
    if (commit_id[0] == '\n')
        Utils::exitWithMessage("No commit with that id exists.");
    Commit checkout_commit(commit_id);
    if (!checkout_commit.IsTracking(file_name))
        Utils::exitWithMessage("File does not exist in that commit.");
    checkout_commit.RecoverFile(file_name);
}

void SomeObj::reset(const std::string &revision)
{
    // TODO: 解析 revision，检出指定提交并移动当前分支头
    std::string commit_id = TextHandle::ParsingRevision(revision);
    if (commit_id[0] == '\n')
        Utils::exitWithMessage("No commit with that id exists.");
    Repository repository;
    Commit current_commit(repository.GetCommitId());
    Commit checkout_commit(commit_id);
    if (checkout_commit.ImproperRecover(current_commit, repository.GetStorage()))
        Utils::exitWithMessage("There is an untracked file in the way; delete it, or add and commit it first.");
    repository.Clear();                                        // 清空暂存区
    checkout_commit.RecoverFiles(current_commit);              // 覆盖文件
    Utils::writeContents(repository.GetHeadPath(), commit_id); // 推动分支，记录最新的头指针
}

// ---------------- Subtask 5：merge ----------------

void SomeObj::merge(const std::string &branch_name)
{
    // TODO: 将指定分支合并到当前分支
}

// ---------------- Bonus-1：add-remote / rm-remote / push / fetch / pull ----------------

void SomeObj::addRemote(const std::string &, const std::string &)
{
    // TODO: 保存远程仓库地址
}

void SomeObj::rmRemote(const std::string &)
{
    // TODO: 删除远程仓库信息
}

void SomeObj::push(const std::string &, const std::string &)
{
    // TODO: 将当前分支的提交推送到远程分支
}

void SomeObj::fetch(const std::string &, const std::string &)
{
    // TODO: 将远程分支的提交与 blob 复制到本地
}

void SomeObj::pull(const std::string &, const std::string &)
{
    // TODO: fetch 后将取回的分支合并到当前分支
}

// ---------------- Bonus-2：diff / show ----------------

void SomeObj::diff()
{
    // TODO: 比较当前提交与工作目录并输出差异，无差异时不输出
}

void SomeObj::diffWithCommit(const std::string &)
{
    // TODO: 解析 revision，比较指定提交与工作目录，无差异时不输出
}

void SomeObj::diffBetween(const std::string &, const std::string &)
{
    // TODO: 解析两个 revision 并比较对应提交，无差异时不输出
}

void SomeObj::show()
{
    // TODO: 显示当前提交及其相对第一父提交的差异
}

void SomeObj::show(const std::string &)
{
    // TODO: 显示指定提交或标签及其相对第一父提交的差异
}
