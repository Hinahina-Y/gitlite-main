#include "../include/SomeObj.h"
#include "../include/Utils.h"
#include "../include/Status.h"
#include "../include/Remote.h"
#include "../include/GitliteIgnore.h"
#include "../include/Text.h"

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
    Utils::writeContents("./.gitlite/HEAD", "refs/heads/master");     // 创建管理当前头文件的HEAD并将master写入其中
    Utils::writeContents("./.gitlite/index", "Index:\n");             // 创造管理暂存区的index文件并置空
    // 此处不设置repository是因为repository初始化时默认读取上述文件，因此手动创建
    return;
}

void SomeObj::add(const std::string &file_name)
{
    // TODO: 将文件的当前内容加入暂存区
    Repository repository;
    Commit current_commit(repository.GetCommitId()); // 获得上一轮的commit信息
    if (!Status::IsExist(file_name))                 // 错误处理
        Utils::exitWithMessage("File does not exist.");
    // 未被跟踪且被忽略，静默处理
    if (Status::IsUntracked(current_commit, repository, file_name) && GitliteIgnore::IsIgnored(file_name))
        return;

    std::string file_id = Utils::sha1(Utils::readContents(file_name));
    if (current_commit.IsSameWithCurrentVersion(file_name, file_id))
        repository.CancelAdd(file_name);
    else
    {
        repository.Add(file_name, file_id);        // 加入索引表
        repository.WriteBlobs(file_name, file_id); // 存储blob文件
    }
    repository.RenewStorage();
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
    repository.RenewBranchHead(commit_id);                                      // 推动分支，记录最新的头指针
}

void SomeObj::rm(const std::string &file_name)
{
    // TODO: 将文件取消暂存，或标记为待删除
    Repository repository;
    Commit current_commit(repository.GetCommitId()); // 获得上一轮的commit信息
    if (current_commit.IsTracking(file_name))        // 跟踪中，直接删除文件
    {
        if (!Status::IsExist(file_name) || Utils::restrictedDelete(file_name)) // 已经消失或者成功删除
            repository.FileRemoved(file_name);
    }
    else if (repository.IsStoraged(file_name)) // 添加，未被提交跟踪
        repository.CancelAdd(file_name);
    else // 错误处理
        Utils::exitWithMessage("No reason to remove the file.");
    repository.RenewStorage();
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
    // 从所有本地分支、远程跟踪分支和标签出发，输出全部可达提交并按规范排序
    Commit loging_commit;
    loging_commit.LogAll(); // 远程跟踪分支 R1/xxx 与合并提交的第二父均已纳入可达遍历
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
    Branch branch;
    if (Branch::NamespaceConfilt(branch_name))
        Utils::exitWithMessage("A branch with that name already exists.");
    Branch::CreateNewBranch(branch_name, branch.GetCommitId());
}

void SomeObj::rmBranch(const std::string &branch_name)
{
    // TODO: 删除分支指针，不删除其提交
    Branch branch;
    if (!Branch::BranchExist(branch_name))
        Utils::exitWithMessage("A branch with that name does not exist.");
    if (branch_name == branch.GetBranchName())
        Utils::exitWithMessage("Cannot remove the current branch.");
    Branch remove_branch(branch_name);
    remove_branch.RemoveBranch(); // 删除分支指针文件
}

// ---------------- Subtask 4：checkout / reset ----------------

void SomeObj::checkoutBranch(const std::string &branch_name)
{
    // TODO: 切换到指定分支
    Repository repository;
    // 错误检查
    if (!Branch::BranchExist(branch_name))
        Utils::exitWithMessage("No such branch exists.");
    if (repository.GetHeadName() == branch_name)
        Utils::exitWithMessage("No need to checkout the current branch.");

    Commit current_commit(repository.GetCommitId());
    Commit checkout_commit(TextHandle::GetCommitIdFromBranchHead(branch_name));
    // 未跟踪文件检查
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
    Status::Reset(commit_id);
}

// ---------------- Subtask 5：merge ----------------

void SomeObj::merge(const std::string &branch_name)
{
    // TODO: 将指定分支合并到当前分支
    Repository repository;
    if (repository) // 暂存区不为空
        Utils::exitWithMessage("You have uncommitted changes.");
    if (!Branch::BranchExist(branch_name)) // 错误判断2
        Utils::exitWithMessage("A branch with that name does not exist.");
    if (repository.GetHeadName() == branch_name) // 错误判断3
        Utils::exitWithMessage("Cannot merge a branch with itself.");
    // 寻找分割点,fork_point记录commit_id
    std::string fork_point = repository.FindForkedPoint(branch_name);
    // 若分割点是给定分支的头，说明给定分支是当前分支的祖先
    if (Branch::IsBranchHead(branch_name, fork_point))
        Utils::exitWithMessage("Given branch is an ancestor of the current branch.");
    // 若分割点是当前分支的头，则是 fast-forward
    if (Branch::IsBranchHead(repository.GetHeadName(), fork_point))
    {
        Status::Reset(TextHandle::GetCommitIdFromBranchHead(branch_name)); // reset,自带未跟踪检查处理
        Utils::exitWithMessage("Current branch fast-forwarded.");
    }
    // 普通合并：先应用文件规则，再创建带两个父提交的合并提交
    std::string current_head = repository.GetCommitId();
    std::string target_head = TextHandle::GetCommitIdFromBranchHead(branch_name);
    std::string current_branch_name = repository.GetHeadName();
    Status::Merge(current_head, target_head, fork_point, repository);

    Commit merged_commit(current_head);                        // 以当前提交为基准
    merged_commit.RenewSnapshot(repository.GetStorage());      // 应用合并后的暂存区
    merged_commit.RenewParent(current_head, target_head);      // 第一父为当前头，第二父为给定分支头
    repository.Clear();                                        // 合并提交后清空暂存区
    std::string merged_id = merged_commit.Committing(
        "Merged " + branch_name + " into " + current_branch_name + ".", std::time(nullptr));
    repository.RenewBranchHead(merged_id);
}

// ---------------- Bonus-1：add-remote / rm-remote / push / fetch / pull ----------------

void SomeObj::addRemote(const std::string &remote_name, const std::string &gitlite_path)
{
    // TODO: 保存远程仓库地址
    Remote remote(remote_name);
    if (remote.NamespaceConfilt())
        Utils::exitWithMessage("A remote with that name already exists.");
    remote.SaveRemotePath(gitlite_path);
}

void SomeObj::rmRemote(const std::string &remote_name)
{
    // TODO: 删除远程仓库信息
    if (!Remote::RemoteExist(remote_name))
        Utils::exitWithMessage("A remote with that name does not exist.");
    Remote remote(remote_name);
    remote.RemoveRemote();
}

void SomeObj::push(const std::string &remote_name, const std::string &remote_branch_name)
{
    if (!Remote::RemoteExist(remote_name)) // 未 add-remote 的远程名统一报 Remote directory not found.
        Utils::exitWithMessage("Remote directory not found.");
    Remote remote(remote_name);
    remote.Push(remote_branch_name);
}

void SomeObj::fetch(const std::string &remote_name, const std::string &remote_branch_name)
{
    if (!Remote::RemoteExist(remote_name)) // 未 add-remote 的远程名统一报 Remote directory not found.
        Utils::exitWithMessage("Remote directory not found.");
    Remote remote(remote_name);
    remote.Fetch(remote_branch_name);
}

void SomeObj::pull(const std::string &remote_name, const std::string &remote_branch_name)
{
    fetch(remote_name, remote_branch_name); // 先 fetch，成功后才检查并执行 merge
    merge(remote_name + "/" + remote_branch_name);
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
