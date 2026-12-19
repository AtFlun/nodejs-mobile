### 🚀 Windows + WSL2 极速开发环境搭建指南

本指南将帮助你从零开始，在 Windows 上通过 WSL2 搭建一套完整的 Linux 开发环境，包括基础工具、VS Code 远程开发以及 Docker 容器支持。所有步骤均已在实践中验证，适用于大多数开发者。

---

## 📋 目录
1. [启用 WSL2 并安装 Ubuntu](#1-启用-wsl2-并安装-ubuntu)
2. [基础开发工具安装](#2-基础开发工具安装)
3. [VS Code 远程连接配置](#3-vs-code-远程连接配置)
4. [Docker 安装与配置](#4-docker-安装与配置)
5. [环境验证与常用命令](#5-环境验证与常用命令)
6. [常见问题与维护建议](#6-常见问题与维护建议)

---

## 1. 启用 WSL2 并安装 Ubuntu

### 1.1 检查 Windows 版本要求
- 需要 Windows 10 版本 2004 及以上，或 Windows 11。
- 在 PowerShell（管理员）中运行 `winver` 查看版本。

### 1.2 一键安装 WSL2 和 Ubuntu
以管理员身份打开 PowerShell 或命令提示符，执行：
```powershell
wsl --install
```
此命令会自动：
- 启用必要的 Windows 功能（WSL、虚拟机平台）
- 设置 WSL 默认版本为 2
- 下载并安装默认的 Ubuntu 发行版

安装完成后**重启电脑**。

### 1.3 设置用户名和密码
重启后，WSL 会自动启动并提示你创建 Unix 用户名和密码（与 Windows 凭据无关）。

### 1.4 确认 WSL 版本
在 PowerShell 中运行：
```powershell
wsl -l -v
```
输出应显示 Ubuntu 的版本为 2。若为 1，可手动升级：
```powershell
wsl --set-version Ubuntu 2
```

---

## 2. 基础开发工具安装

进入 WSL 终端（可直接在 PowerShell 输入 `wsl` 或通过 Ubuntu 快捷方式启动）。以下命令均在 WSL 内执行。

### 2.1 更新软件包
```bash
sudo apt update && sudo apt upgrade -y
```

### 2.2 安装 Git 并配置
```bash
sudo apt install git -y
git config --global user.name "你的名字"
git config --global user.email "你的邮箱"
git config --global init.defaultBranch main
```
验证：`git config --list`

### 2.3 安装 C/C++ 编译工具链
```bash
sudo apt install build-essential -y
```
验证：`gcc --version`

### 2.4 安装 Python 3 及 pip/venv
```bash
sudo apt install python3-pip python3-venv -y
```
验证：`python3 --version` 和 `pip3 --version`

### 2.5 安装 Node.js（使用 nvm）
```bash
# 安装 nvm
curl -o- https://raw.githubusercontent.com/nvm-sh/nvm/master/install.sh | bash
# 重新加载配置
source ~/.bashrc
# 安装最新的 LTS 版本
nvm install --lts
```
验证：`node --version` 和 `npm --version`

---

## 3. VS Code 远程连接配置

### 3.1 安装 VS Code
在 Windows 上下载并安装 [VS Code](https://code.visualstudio.com/)。

### 3.2 安装 Remote - WSL 扩展
- 打开 VS Code，点击左侧扩展图标（或 `Ctrl+Shift+X`）
- 搜索 `Remote - WSL`，选择由 Microsoft 发布的版本，点击安装。

### 3.3 连接到 WSL
**方法一：通过左下角图标**
- 点击 VS Code 左下角的 `><` 图标
- 选择“连接到 WSL”
- 新窗口打开后，左下角显示 `WSL: Ubuntu` 即表示成功。

**方法二：从 WSL 终端直接打开**
- 在 WSL 终端中进入项目目录（如 `cd ~/myproject`）
- 执行 `code .`，VS Code 会自动打开并连接到当前目录。

### 3.4 验证
在 VS Code 的终端（`` Ctrl+` ``）中运行 `uname -a`，应显示 Linux 内核信息。

---

## 4. Docker 安装与配置

### 4.1 下载并安装 Docker Desktop
- 访问 [Docker Desktop for Windows](https://www.docker.com/products/docker-desktop/) 下载页面。
- 根据你的系统架构选择 **AMD64** 版本（绝大多数 Intel/AMD 电脑）。
- 安装时**务必勾选“Use WSL 2 instead of Hyper-V”**（如果没有此选项，可在后续配置中开启）。

### 4.2 配置 WSL2 集成
- 安装完成后，重启电脑（如需）。
- 在 Windows 任务栏托盘找到 Docker 鲸鱼图标，右键 → **Settings**。
- 左侧选择 **Resources** → **WSL Integration**。
- 开启 **“Enable integration with my default WSL distro”**，并在下方列表中勾选你的 Ubuntu 发行版（如 `Ubuntu`）。
- 点击 **Apply & Restart**。

### 4.3 配置镜像加速器（解决网络问题）
由于国内访问 Docker Hub 可能较慢，需配置加速器。推荐使用 **DaoCloud 加速器(上海道客)**（经验证可用）。
- 打开 Docker Desktop 设置 → **Docker Engine**。
- 在 JSON 配置中添加或修改 `registry-mirrors` 字段：
  ```json
  {
    "registry-mirrors": [
      "https://docker.m.daocloud.io"
    ]
  }
  ```
  可同时添加备用源（如南京大学、上海交大源）：
  ```json
  "registry-mirrors": [
    "https://docker.m.daocloud.io",
    "https://docker.nju.edu.cn",
    "https://docker.mirrors.sjtug.sjtu.edu.cn"
  ]
  ```
- 点击 **Apply & Restart** 使配置生效。

### 4.4 验证 Docker
在 WSL 终端中运行：
```bash
docker run hello-world
```
若输出欢迎信息，则安装成功。

---

## 5. 环境验证与常用命令

### 5.1 验证各工具版本
```bash
git --version
gcc --version
python3 --version
node --version
docker --version
```

### 5.2 常用 Docker 命令示例
```bash
# 运行一个 Ubuntu 容器并进入交互式 bash
docker run -it ubuntu bash

# 运行 Nginx 容器并映射端口
docker run -d -p 8080:80 nginx

# 查看运行中的容器
docker ps

# 查看所有容器
docker ps -a

# 停止并删除容器
docker stop <容器ID> && docker rm <容器ID>
```

---

## 6. 常见问题与维护建议

### 6.1 WSL 无法启动或网络异常
- 在 PowerShell（管理员）中执行：`wsl --shutdown`，然后重新打开 WSL 终端。
- 若 DNS 解析异常，可手动修改 `/etc/resolv.conf`（临时）或通过 `/etc/wsl.conf` 禁用自动生成（需重启 WSL）。

### 6.2 Docker 拉取镜像慢或失败
- 检查镜像加速器配置是否正确，可更换为其他可用源（如 `https://docker.m.daocloud.io`）。
- 如果使用代理，需在 Docker Desktop 的 **Resources** → **Proxies** 中配置。
- 在 PowerShell 中运行 `docker run hello-world` 测试 Windows 环境下的 Docker，排除 WSL 网络问题。

### 6.3 VS Code 无法连接到 WSL
- 确保已安装 Remote - WSL 扩展。
- 在 WSL 终端中运行 `code .`，若提示安装必要组件，同意即可。

### 6.4 维护建议
- 定期更新 WSL 内的软件包：`sudo apt update && sudo apt upgrade -y`
- 定期清理 Docker 无用资源：`docker system prune -a`
- 备份 WSL 发行版：`wsl --export Ubuntu <备份路径>`，恢复用 `wsl --import`。

### 6.5 一键恢复脚本（可选）
你可以将常用的安装命令保存为 shell 脚本，方便新环境快速部署。例如 `setup.sh`：
```bash
#!/bin/bash
sudo apt update && sudo apt upgrade -y
sudo apt install -y git build-essential python3-pip python3-venv
curl -o- https://raw.githubusercontent.com/nvm-sh/nvm/master/install.sh | bash
source ~/.bashrc
nvm install --lts
```
执行前赋予权限：`chmod +x setup.sh`，然后 `./setup.sh`。

---

## 🎉 结语
至此，你已经拥有了一套功能完备、与 Windows 无缝集成的 Linux 开发环境。无论是进行后端开发、数据科学还是容器化实践，这套环境都能为你提供高效的支持。如果在后续使用中遇到任何问题，欢迎随时查阅本指南或寻求社区帮助。祝你编码愉快！