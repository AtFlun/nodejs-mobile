已在 `sudo-commands.md` 中添加第 11 节 **“使用 ACL 为特定用户/组设置独立权限”**，并更新了目录。以下是整合后的完整文件：

```markdown
### 🛡️ 常见需要管理员权限（sudo）的 Linux 命令速查表

以下命令均在 **WSL 终端**（或任何 Linux 环境）中执行。
**核心原则**：
- **当你需要修改系统级别的文件/目录**（如 `/etc/`、`/usr/`、`/var/`、根目录 `/` 等）时，通常需要 `sudo`。
- **操作自己的家目录 `/home/你的用户名` 下的文件时，不需要 `sudo`**（除非你修改了权限导致无法写入）。

---

## 📋 目录
1. [软件包管理（apt）](#1-软件包管理apt)
2. [文件与目录操作（重点澄清）](#2-文件与目录操作重点澄清)
3. [系统配置与编辑](#3-系统配置与编辑)
4. [服务管理（systemctl）](#4-服务管理systemctl)
5. [用户与权限管理](#5-用户与权限管理)
6. [磁盘与挂载](#6-磁盘与挂载)
7. [网络管理](#7-网络管理)
8. [日志查看](#8-日志查看)
9. [在 WSL 中复制文件到根目录的特殊说明](#9-在-wsl-中复制文件到根目录的特殊说明)
10. [修改文件权限详解（chmod 和 chown）](#10-修改文件权限详解chmod-和-chown)
11. [使用 ACL 为特定用户/组设置独立权限](#11-使用-acl-为特定用户组设置独立权限)

---

### 1. 软件包管理（apt）
| 命令 | 说明 | 示例 |
|------|------|------|
| `sudo apt update` | 更新软件源列表 | `sudo apt update` |
| `sudo apt upgrade -y` | 升级所有已安装软件 | `sudo apt upgrade -y` |
| `sudo apt install <包名>` | 安装软件包 | `sudo apt install git -y` |
| `sudo apt remove <包名>` | 卸载软件包 | `sudo apt remove nginx` |
| `sudo apt autoremove` | 自动卸载不需要的依赖 | `sudo apt autoremove` |

---

### 2. 文件与目录操作（重点澄清）
| 场景 | 命令示例 | 说明 |
|------|----------|------|
| **复制文件到家目录**（无需 `sudo`） | `cp /mnt/c/Users/.../文件 ~/` | 目标位置 `/home/你` 你有完整权限 |
| **复制文件到系统目录**（如 `/etc`） | `sudo cp ~/my.conf /etc/` | 目标位置 `/etc/` 属于系统，需要提权 |
| **复制文件到根目录**（需要 `sudo`） | `sudo cp ~/my.conf /` | 根目录 `/` 是系统区域，也需要提权 |
| **从系统目录复制文件到家目录**（无需 `sudo`） | `cp /etc/skel/.bashrc ~/` | 源文件只需读权限（通常所有用户可读） |
| **在系统目录下创建文件夹** | `sudo mkdir /opt/myapp` | 系统目录无写权限，需提权 |
| **删除自己家目录的文件** | `rm ~/旧文件.txt` | 无需 `sudo` |
| **删除系统日志文件** | `sudo rm /var/log/syslog.1` | 系统文件，需提权 |
| **修改文件权限（针对系统文件）** | `sudo chmod 644 /etc/config` | 系统文件，需提权 |
| **修改文件所有者** | `sudo chown flun:flun ~/文件` | 即使是家目录文件，改所有者也可能需要 `sudo` |

> **注意**：若文件名包含空格，请使用引号包裹，例如 `sudo cp "~/my file.conf" /etc/`。

---

### 3. 系统配置与编辑
| 命令 | 说明 | 示例 |
|------|------|------|
| `sudo nano <文件>` | 用 nano 编辑器修改系统文件 | `sudo nano /etc/hosts` |
| `sudo vim <文件>` | 用 vim 编辑器修改系统文件 | `sudo vim /etc/apt/sources.list` |
| `sudo tee <文件>` | 将标准输入写入文件（常用于脚本） | `echo "配置" \| sudo tee /etc/配置` |

---

### 4. 服务管理（systemctl）
| 命令 | 说明 | 示例 |
|------|------|------|
| `sudo systemctl start <服务>` | 启动服务 | `sudo systemctl start nginx` |
| `sudo systemctl stop <服务>` | 停止服务 | `sudo systemctl stop mysql` |
| `sudo systemctl restart <服务>` | 重启服务 | `sudo systemctl restart docker` |
| `sudo systemctl enable <服务>` | 设置服务开机自启 | `sudo systemctl enable ssh` |
| `sudo systemctl status <服务>` | 查看服务状态（可不加 sudo） | `systemctl status docker` |

---

### 5. 用户与权限管理
| 命令 | 说明 | 示例 |
|------|------|------|
| `sudo adduser <用户名>` | 添加新用户 | `sudo adduser john` |
| `sudo passwd <用户名>` | 修改用户密码 | `sudo passwd root` |
| `sudo usermod -aG <组> <用户>` | 将用户添加到附加组 | `sudo usermod -aG docker flun` |
| `sudo visudo` | 编辑 sudoers 文件 | `sudo visudo` |

---

### 6. 磁盘与挂载
| 命令 | 说明 | 示例 |
|------|------|------|
| `sudo fdisk -l` | 查看磁盘分区 | `sudo fdisk -l` |
| `sudo mount <设备> <挂载点>` | 挂载设备 | `sudo mount /dev/sdb1 /mnt/data` |
| `sudo umount <挂载点>` | 卸载设备 | `sudo umount /mnt/data` |

---

### 7. 网络管理
| 命令 | 说明 | 示例 |
|------|------|------|
| `sudo systemctl restart networking` | 重启网络服务 | `sudo systemctl restart networking` |
| `sudo netplan apply` | 应用 netplan 配置 | `sudo netplan apply` |
| `sudo iptables -L` | 查看防火墙规则 | `sudo iptables -L` |

---

### 8. 日志查看
| 命令 | 说明 | 示例 |
|------|------|------|
| `sudo journalctl -xe` | 查看系统日志 | `sudo journalctl -xe` |
| `sudo journalctl -u <服务>` | 查看特定服务日志 | `sudo journalctl -u docker` |
| `sudo tail -f /var/log/syslog` | 实时监控系统日志 | `sudo tail -f /var/log/syslog` |

---

### 9. 在 WSL 中复制文件到根目录的特殊说明

**根目录 `/` 是系统目录，需要管理员权限才能写入**。
如果你想将 Windows 桌面文件复制到 WSL 根目录（即 `\\wsl$\Ubuntu\` 对应位置）：

#### ✅ 正确方法（WSL 终端内）：
```bash
# 将文件从 OneDrive 桌面复制到根目录（需要 sudo）
sudo cp "/mnt/c/Users/flun/OneDrive/桌面/win-file.md" /
```
之后文件位于 `/文件名`，可通过 `\\wsl$\Ubuntu\文件名` 在 Windows 资源管理器访问。

#### ✅ 正确方法（Windows 资源管理器）：
1. **以管理员身份运行资源管理器**：
   按 `Win + R`，输入 `explorer.exe`，按 `Ctrl+Shift+Enter`。
2. 在地址栏输入 `\\wsl$\Ubuntu`，粘贴文件。

#### ❌ 错误尝试（会失败）：
直接在普通资源管理器窗口粘贴到 `\\wsl$\Ubuntu\` → 权限被拒。

---

### 10. 修改文件权限详解（chmod 和 chown）

在 Linux 中，每个文件都有**所有者（owner）**、**所属组（group）** 和**其他用户（others）** 的读（r）、写（w）、执行（x）权限。使用 `chmod` 和 `chown` 命令可以修改这些权限。

#### 10.1 使用 `chmod` 修改文件权限

`chmod` 有两种表达方式：**数字法** 和 **符号法**。

##### 数字法（推荐，简洁）
权限用三位数字表示，每位数字是以下值的和：
- 读（r）= 4
- 写（w）= 2
- 执行（x）= 1

例如：
- `7` = 4+2+1 = 读+写+执行
- `6` = 4+2 = 读+写
- `5` = 4+1 = 读+执行
- `4` = 4 = 只读

三位数字分别代表：**所有者**、**所属组**、**其他用户**。

| 权限 | 数字 | 含义 |
|------|------|------|
| `chmod 644 文件` | 644 | 所有者可读写，组和其他用户只读（常用） |
| `chmod 755 文件` | 755 | 所有者可读写执行，组和其他用户只读执行（常用） |
| `chmod 600 文件` | 600 | 所有者可读写，组和其他用户无权限（如私钥） |
| `chmod 777 文件` | 777 | 所有用户都可读写执行（危险，谨慎使用） |

##### 符号法
使用 `u`（所有者）、`g`（组）、`o`（其他）、`a`（所有），加上 `+`（添加）、`-`（移除）、`=`（设置）权限。

| 命令 | 说明 |
|------|------|
| `chmod u+x 脚本.sh` | 为所有者添加执行权限 |
| `chmod g-w 文件` | 移除组的写权限 |
| `chmod o=r 文件` | 设置其他用户只有读权限 |
| `chmod a+x 文件` | 所有用户添加执行权限 |

#### 10.2 使用 `chown` 修改文件所有者

`chown` 可以改变文件的所有者和所属组。

| 命令 | 说明 |
|------|------|
| `sudo chown 新所有者 文件` | 改变文件所有者（需要 sudo） |
| `sudo chown :新组 文件` | 改变文件所属组 |
| `sudo chown 新所有者:新组 文件` | 同时改变所有者和所属组 |
| `sudo chown -R 新所有者 目录` | 递归修改目录及其内部所有文件 |

**示例：**
```bash
# 将文件所有者改为 flun（当前用户）
sudo chown flun:flun "/Windows + WSL2.md"

# 将 /var/www 目录及其内容全部改为 flun 所有
sudo chown -R flun:flun /var/www

# 将脚本权限设为所有者可读写执行，组和其他只读执行
chmod 755 脚本.sh
```

#### 10.3 查看文件权限

使用 `ls -l` 可以查看文件权限：
```bash
ls -l 文件名
```
输出示例：`-rw-r--r-- 1 flun flun 1234 Mar 4 10:00 文件`
- 第一列：`-` 表示普通文件，`d` 表示目录，`l` 表示链接，后面九个字符 `rw-r--r--` 依次表示所有者、组、其他用户的权限。
- 第三列：所有者（flun）
- 第四列：所属组（flun）

#### 10.4 常见场景速查

| 目标 | 命令示例 | 说明 |
|------|----------|------|
| 让脚本可执行 | `chmod +x 脚本.sh` | 常用，为所有用户添加执行权限 |
| 私钥文件安全 | `chmod 600 ~/.ssh/id_rsa` | 仅所有者可读写 |
| 目录权限（需要执行权限才能进入） | `chmod 755 目录` | 所有者可读写执行，其他可读执行 |
| 修改系统文件权限 | `sudo chmod 644 /etc/配置` | 需要 sudo，通常 644 或 640 |
| 递归修改目录权限 | `chmod -R 755 目录` | 谨慎使用，可能影响可执行文件 |

#### ⚠️ 安全提醒
- 不要随意将文件权限设为 `777`，这会允许任何用户修改，存在安全隐患。
- 修改系统文件（如 `/etc/` 下）前，最好备份原文件。
- 使用 `sudo chown` 修改系统文件所有者后，务必确认不会破坏依赖该文件的服务。

---

### 11. 使用 ACL 为特定用户/组设置独立权限

**ACL（Access Control List，访问控制列表）** 允许你为任意用户或组单独设置权限，而不改变文件的所有者或所属组。这在需要精细控制权限且不想使用共享组时非常有用。

#### 11.1 安装 ACL 工具

大多数 Linux 发行版默认已安装 ACL 工具。若未安装，执行：
```bash
sudo apt install acl
```

#### 11.2 设置 ACL 权限（`setfacl`）

基本语法：
```bash
setfacl [选项] 规则 文件/目录
```
常用规则格式：
- `u:用户名:权限`：为指定用户设置权限（如 `u:flun:rwx`）
- `g:组名:权限`：为指定组设置权限（如 `g:developers:rw`）
- `o:权限`：为其他用户设置权限（覆盖传统 other 权限）
- `m:权限`：设置权限掩码（限制最大有效权限）

**示例：**
```bash
# 为用户 flun 赋予读写执行权限（保留原有权限）
sudo setfacl -m u:flun:rwx /path/to/file

# 为组 developers 赋予读写权限
sudo setfacl -m g:developers:rw /path/to/file

# 同时设置多个规则（用逗号分隔）
sudo setfacl -m u:flun:rwx,g:developers:r /path/to/file

# 递归设置目录及其内容（-R）
sudo setfacl -Rm u:flun:rwx /path/to/dir
```

#### 11.3 查看 ACL 权限（`getfacl`）

使用 `getfacl` 查看文件或目录的完整 ACL 信息：
```bash
getfacl /path/to/file
```
输出示例：
```
# file: Windows + WSL2.md
# owner: root
# group: root
user::rw-
user:flun:rwx
group::r--
mask::rwx
other::r--
```
- `user::rw-`：传统所有者权限（对应 `chmod` 中的所有者）
- `user:flun:rwx`：为用户 flun 单独设置的权限
- `group::r--`：传统所属组权限
- `mask::rwx`：权限掩码，限制了 ACL 用户/组能获得的最大权限
- `other::r--`：传统其他用户权限

#### 11.4 删除 ACL 权限

删除特定用户的 ACL 条目：
```bash
sudo setfacl -x u:flun /path/to/file
```
删除特定组的 ACL 条目：
```bash
sudo setfacl -x g:developers /path/to/file
```
删除所有 ACL 条目（恢复到传统权限）：
```bash
sudo setfacl -b /path/to/file
```

#### 11.5 权限掩码（mask）说明

`mask` 限制了 ACL 用户/组能获得的最大有效权限。例如，如果文件 mask 为 `r--`，则 ACL 中设置的 `rwx` 实际只有 `r--` 生效。查看当前 mask：
```bash
getfacl /path/to/file | grep mask
```
设置 mask：
```bash
sudo setfacl -m m::rx /path/to/file   # mask 设为只读执行
```

#### 11.6 注意事项

- **文件系统支持**：ACL 需要文件系统挂载时启用 `acl` 选项（现代 Linux 默认已启用）。可通过 `mount | grep acl` 确认。
- **与 chmod 的关系**：使用 `chmod` 修改传统权限时，可能会影响 ACL 的 mask。建议优先使用 `setfacl` 管理精细权限。
- **备份与恢复**：`getfacl` 可以递归导出 ACL 规则，方便备份和恢复：
  ```bash
  getfacl -R /path/to/dir > acl_backup.txt
  setfacl --restore=acl_backup.txt
  ```

#### 11.7 实际应用场景

| 场景 | 命令示例 | 说明 |
|------|----------|------|
| 为特定用户（如 flun）赋予全部权限，保留 root 所有权 | `sudo setfacl -m u:flun:rwx /系统文件` | 无需改变文件所有者，即可让 flun 读写执行 |
| 为开发者组添加读权限，同时保留其他用户无权限 | `sudo setfacl -m g:developers:r /项目文件` | 便于多人协作 |
| 让用户 alice 对某个目录有全部权限，但新建文件自动继承 ACL | `sudo setfacl -Rm u:alice:rwx /共享目录`<br>`sudo setfacl -Rm d:u:alice:rwx /共享目录` | `d:` 表示默认 ACL，新文件将继承 |

---

### ⚠️ 使用 `sudo` 的安全提示
- `sudo` 仅用于需要提升权限的操作，日常编辑家目录文件**不要加 `sudo`**，以免产生 root 拥有的文件导致后续无法修改。
- 执行 `sudo rm -rf` 前务必确认路径无误。
- 建议定期更新系统：`sudo apt update && sudo apt upgrade -y`
```

文件已更新，现在包含了完整的 ACL 操作指南。你可以将此内容复制回你的 `sudo-commands.md` 文件中。