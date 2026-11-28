#pragma once
#include <string>

// 以 TrustedInstaller 权限、System 上下文创建子进程。
// - 子进程不最小化；
// - 若调用线程有控制台，子进程会共用该控制台；
// - 等待子进程退出，返回其退出码；
// - 工具自身失败返回 -(1000000 + errCode)，errCode 与 superUser 一致：
//     2 = SeDebugPrivilege 获取失败
//     3 = TrustedInstaller 服务/进程打开失败
//     5 = 其它致命错误（System 上下文、子进程 token 创建失败等）
//     6 = 无法获取子进程退出码
int superUserTrIns(std::string command = "cmd.exe");
