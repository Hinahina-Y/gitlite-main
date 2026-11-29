## 一.类：   

* **提交类Commit**:管理一次提交.    
                实例变量：存储文件名->id映射的snapshot;时间戳;第一第二父亲的信息;提交信息   
* **仓库类Repository**:管理当前仓库的状态.    
                实例变量：存储当前分支信息的branch，存储暂存区文件名->id/状态的storage   
* **分支类Branch**:管理某条分支的信息.  
                实例变量：当前分支的名字name,分支头提交id    
* **状态类Status**:管理工作区的状态，以及处理工作区某个文件的状态。只提供静态工具。   
* **GitliteIgnore类**:解析.gitliteignore   
* **远程类Remote**:管理某个远程的信息.   
            实例变量：remote名name,remote仓库地址path   
* **辅助类Text**:提供辅助处理字符串/地址相关的方法，只提供静态工具  


## 二.工作原理：   
* **工作流程**:   
        main.cpp（参数个数/名字校验，命令类型确认）     
        → SomeObj（命令级错误检查，对于简单命令直接分发给Repository类和Commit类处理）    
        → Remote/Status（算法）    
        →Repository/Branch/Commit(负责与存储在./gitlite文件夹内的内容相关的操作)     
        → TextHandle/Utils（序列化、文件 IO、SHA-1）→Repository/Branch/Commit(完成暂存区，工作区的修改)        
        GitliteIgnore负责解析.gitliteignore

* **边界情况**:  add 的内容被 ignore 且未跟踪时，静默成功但不进入暂存区。暂存后再改/删，会在status里多个状态显示.对于同秒多次提交，global-log 按 id 升序；log 始终按第一父链     

* **复杂函数**:status:按照要求，依次遍历跟踪的文件，暂存且本轮未跟踪跟踪的文件，以及未跟踪的文件（按跟踪情况从高到低），对于每个文件进行状态判断，是状态则存入对应状态的文件列表里。为便利，modified和deleted作为两个不同的状态分类，最后对所有列表进行字典序排序，并将modified和deleted合并，然后对最终的列表进行状态输出.     
    merge:先依次判断前三条error，然后按给定的方法找出分割点（利用处理log时的收集祖先方法），处理特殊的两类merge,fast-forward复用reset的方法。一般merge交由Status下的Merge函数统一处理，参数为三个提交节点。   

    一般merge的处理规则： 

    |  情况   | 处理方法  | 依据 |
    |  ----  | ----  | ---- |
    | target=base |  保持当前（含当前删除） | 规则 2 / 4 / 7 |
    | current=base, target 删除  | 删除工作区 + 标记不再跟踪 | 规则 6 |
    | current=base, target 有新版本 | 写工作区 + 暂存 | 规则 1 / 5 |
    | current=target 两边同改（含两边同删） | 跳过 | 规则 3 |
    | 其余 | 冲突 | 规则 8 |

    根据以上规则，先记录每个会处理的文件和其处理方法。再进行未跟踪文件覆盖检查。如果没有未跟踪错误，再进行统一的处理（包括写工作区/暂存）
    		

## 三.持久化实现:

.gitlite文件夹实现目录:     
.gitlite/      
├── HEAD                     # 当前分支引用文件的路径，如 ./.gitlite/refs/heads/master      
├── index                    # 暂存区       
├── refs/     
│   ├── heads/<branch>       # 分支头：40 位 commit id     
│   ├── heads/<remote>/<branch>  # 远程跟踪分支，如 R1/master（名字含 / → 真实子目录）      
│   ├── tags/<tag>           # 标签名和对应的提交      
│   └── remote/<remote>      # remote 名 → 远程 .gitlite 路径（add-remote 原样保存）     
└── objects/     
    ├── blog/<sha1>          # 文件原始字节    
    ├── snapshot/<sha1>      # 文件名 → blob id   
    └── commit/<sha1>        # 提交中含有的信息   

    序列化:对于管理多个内容的commit，采用每个内容转为文本，内容之间加\n分割的方式，存储到一个对应id的文件之中（id采用该内容的sha1）   
    工作区文件存储时，id为其内容的sha1值，直接将内容移交给对应id的blob文件，若已有该blob文件，则不重复存储    
    对于管理目录的snapshot和repository,将每个文件名+id转为字符串，中间用\n分割，每对之间也用\n分割。采用std::map保证序列化的唯一性    
    暂存区里用字符串"NULL"表明其对应的跟踪文件处于待删除状态   
    反序列化，通过截断\n，来反序列化，获得内容。由于我们序列化的内容保证没有\n在内部，因此可以实现反序列化    