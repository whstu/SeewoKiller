bool testmode = false, cmdmode = false;
/*
███████╗███████╗███████╗██╗    ██╗ ██████╗     ██╗  ██╗██╗██╗     ██╗     ███████╗██████╗
██╔════╝██╔════╝██╔════╝██║    ██║██╔═══██╗    ██║ ██╔╝██║██║     ██║     ██╔════╝██╔══██╗
███████╗█████╗  █████╗  ██║ █╗ ██║██║   ██║    █████╔╝ ██║██║     ██║     █████╗  ██████╔╝
╚════██║██╔══╝  ██╔══╝  ██║███╗██║██║   ██║    ██╔═██╗ ██║██║     ██║     ██╔══╝  ██╔══██╗
███████║███████╗███████╗╚███╔███╔╝╚██████╔╝    ██║  ██╗██║███████╗███████╗███████╗██║  ██║
╚══════╝╚══════╝╚══════╝ ╚══╝╚══╝  ╚═════╝     ╚═╝  ╚═╝╚═╝╚══════╝╚══════╝╚══════╝╚═╝  ╚═╝
by WHSTU
Version 2.0
*/
//[TODO]更新渠道
#include "./main.h"
#include "./SeewoKiller_private.h"
struct About {
	const std::string AppName = "希沃克星";
	const std::string AppNameEn = "SeewoKiller";
	const std::string Version = VER_STRING;
	const long long VersionCodeFull = VER_MAJOR * 10000000000 + VER_MINOR * 100000000 + VER_RELEASE * 1000000 + VER_BUILD;
	const long long VersionCode = VER_MAJOR * 10000 + VER_MINOR * 100 + VER_RELEASE;
	const std::string VersionName = INTERNAL_NAME;

	std::vector<std::string> versionNameWeb;//版本代号
	std::vector<std::string> versionWeb;//版本
	std::vector<std::string> versionCodeWeb = {"0"}; //版本数字代码
} info;

#include "./cmdCtrl.h"
#include "./files.h"
#include "./SplashScreen.h"
#include "./CameraRec.h"
#include "./web.h"
#include "./game.h"
#include "./RunAnTrIns.h"
using namespace GAME;

using namespace std;

char path[MAX_PATH];
size_t position;
string xwbbpath;
int dwMajorInt;
int dwMinorInt;
bool fastboot = false;

/*HWND hwnd = GetConsoleWindow();
void SetColorAndBackground(int ForgC, int BackC) {//单个字的颜色
//1深蓝，2深绿，3深青，4深红，5深紫，6深黄，7灰白（默认），8深灰
//9浅蓝，10浅绿，11浅青，12浅红，13浅紫，14浅黄，15白色，0黑色
	WORD wColor = ((BackC & 0x0F) << 4) + (ForgC & 0x0F);
	SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), wColor);
}
void gotoxy(long long x, long long y) {
	COORD pos;
	pos.X = 2 * x;
	pos.Y = y;
	SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), pos);
}
void setfont(int size) {//字体、大小、粗细
	CONSOLE_FONT_INFOEX cfi;
	cfi.cbSize = sizeof cfi;
	cfi.nFont = 0;
	cfi.dwFontSize.X = 0;
	cfi.dwFontSize.Y = size;//设置字体大小
	cfi.FontFamily = FF_DONTCARE;
	cfi.FontWeight = FW_BOLD;//字体粗细 FW_BOLD,原始为FW_NORMAL
	wcscpy_s(cfi.FaceName, L"System");//设置字体，必须是控制台已有的
	SetCurrentConsoleFontEx(GetStdHandle(STD_OUTPUT_HANDLE), FALSE, &cfi);
	HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
	CONSOLE_FONT_INFO consoleCurrentFont;
	GetCurrentConsoleFont(handle, FALSE, &consoleCurrentFont);
}*/
/*屏蔽关闭按钮*/
void connot_close_button() {
	HMENU hmenu = GetSystemMenu(hwnd, false);
	ifstream file(".\\settings\\enable-close-window-button.seewokiller");
	string value;
	getline(file, value);
	value = UTF8ToGBK(value);
	if (value != "true" and testmode != true) {
		RemoveMenu(hmenu, SC_CLOSE, MF_BYCOMMAND);
		SetWindowLong(hwnd, GWL_STYLE,
		              GetWindowLong(hwnd, GWL_STYLE) | WS_MINIMIZEBOX | WS_THICKFRAME);
	} else {
		SetWindowLong(hwnd, GWL_STYLE,
		              GetWindowLong(hwnd, GWL_STYLE) & ~(WS_MINIMIZEBOX | WS_THICKFRAME));
	}
	ShowWindow(hwnd, SW_MAXIMIZE);//最大化
	SetWindowPos(hwnd, HWND_TOP, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), SWP_FRAMECHANGED);
	DrawMenuBar(hwnd);
	ReleaseDC(hwnd, NULL);
}

//任务栏进度条
//全局或类成员变量
ITaskbarList3* g_pTaskbar = nullptr;
void InitTaskbarInterface() {
	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	CoCreateInstance(
	    CLSID_TaskbarList, nullptr, CLSCTX_ALL,
	    IID_ITaskbarList3, reinterpret_cast<void**>(&g_pTaskbar)
	);
	if (g_pTaskbar) g_pTaskbar->HrInit();
	return;
}
void ReleaseTaskbarInterface() {
	if (g_pTaskbar) g_pTaskbar->Release();
	CoUninitialize();
	return;
}
// 线程函数
void taskbarprocess(TBPFLAG state, int percent = -1) {
	/*
	TBPF_NOPROGRESS无进度条（默认状态）
	TBPF_INDETERMINATE不确定进度（持续动画）
	TBPF_NORMAL正常进度（绿色）
	TBPF_ERROR错误（红色）
	TBPF_PAUSED暂停（黄色）
	*/
	g_pTaskbar->SetProgressState(hwnd, state);
	if (state != TBPF_NOPROGRESS && state != TBPF_INDETERMINATE && (percent >= 0 || percent <= 100)) {
		g_pTaskbar->SetProgressValue(hwnd, percent, 100);
	}
	return;
}

/*注册表*/
#define CHECK_ERROR(func) \
if (ERROR_SUCCESS != (func)) { \
std::cerr << "Error in " << __FUNCTION__ << " at line " << __LINE__ << " with error code " << GetLastError() << std::endl; \
return false; \
}
bool regedit(string root, string regpath, const char* valueName, string form, const char* Value) {
	HKEY hKey = NULL;
	LONG result;
	HKEY hRootKey;
	if (root == "HKEY_CLASSES_ROOT") {
		hRootKey = HKEY_CLASSES_ROOT;
	} else if (root == "HKEY_CURRENT_USER") {
		hRootKey = HKEY_CURRENT_USER;
	} else if (root == "HKEY_LOCAL_MACHINE") {
		hRootKey = HKEY_LOCAL_MACHINE;
	} else if (root == "HKEY_USERS") {
		hRootKey = HKEY_USERS;
	} else if (root == "HKEY_CURRENT_CONFIG") {
		hRootKey = HKEY_CURRENT_CONFIG;
	} else {
		cerr << "Invalid root key." << endl;
		return false;
	}
	result = RegOpenKeyEx(hRootKey, regpath.c_str(), 0, KEY_SET_VALUE, &hKey);
	CHECK_ERROR(result);
	if (form == "REG_SZ" || form == "REG_EXPAND_SZ") {
		result = RegSetValueEx(hKey, valueName, 0, (form == "REG_SZ") ? REG_SZ : REG_EXPAND_SZ, (const BYTE*)Value, strlen(Value) + 1);
	} else if (form == "REG_DWORD") {
		DWORD newValue = static_cast<DWORD>(strtol(Value, nullptr, 10));
		result = RegSetValueEx(hKey, valueName, 0, REG_DWORD, (const BYTE*)&newValue, sizeof(DWORD));
	} else if (form == "REG_BINARY") {
		cerr << "REG_BINARY not implemented correctly." << endl;
		RegCloseKey(hKey);
		return false;
	} else if (form == "REG_QWORD") {
		ULONGLONG newValue = _strtoui64(Value, nullptr, 10);
		result = RegSetValueEx(hKey, valueName, 0, REG_QWORD, (const BYTE*)&newValue, sizeof(ULONGLONG));
	} else if (form == "REG_MULTI_SZ") {
		cerr << "REG_MULTI_SZ not implemented correctly." << endl;
		RegCloseKey(hKey);
		return false;
	} else {
		cerr << "Invalid data type." << endl;
		RegCloseKey(hKey);
		return false;
	}
	CHECK_ERROR(result);
	RegCloseKey(hKey);
	return true;
}
/*重启explorer.exe*/
void restartexp() {
	system("TASKKILL /F /IM explorer.exe");
	cout << "杀进程成功，5秒后尝试重启\n";
	Sleep(5000);
	system("start C:\\Windows\\explorer.exe");
	cout << "恢复中\n";
	Sleep(2000);
	system("start C:\\Windows\\explorer.exe");
}

void checkUpdate(bool IsPoweron = false) {
	if (IsPoweron == false) {
		//初始化
		gotoxy(0, 3);
		SetColorAndBackground(7, 0);
		for (int i = 0; i < 18; i++) {
			cout << "                                               \n";
		}
		gotoxy(0, 3);
		//--------
		cout << "\n版本更新功能还在测试中，请不要使用\n";
		cout << "\n正在获取版本信息...";
	}
	//fetch
	//ReadWebFileVector("https://seewokiller.whstu.dpdns.org/installer/version.txt", info.versionWeb, 1000);
	//ReadWebFileVector("https://seewokiller.whstu.dpdns.org/installer/versionName.txt", info.versionNameWeb, 1000);
	ReadWebFileVector("https://seewokiller.whstu.dpdns.org/installer/versionCode.txt", info.versionCodeWeb, 5000);
	//cout << info.versionCodeWeb[0];
	if (IsPoweron == false && info.versionCodeWeb.empty()) {
		cout << "错误：未获取到版本信息。请检查网络。\n\n";
		return;
	}
	long long versionCodeNumber = stoll(info.versionCodeWeb[0]);
	if (versionCodeNumber > info.VersionCode) {
		switch (IsPoweron) {
			case false: {
				cout << "\n\n正在读取网络文件(1/2)\n";
				ReadWebFileVector("https://seewokiller.whstu.dpdns.org/installer/version.txt", info.versionWeb, 4000);
				cout << "正在读取网络文件(2/2)\n";
				ReadWebFileVector("https://seewokiller.whstu.dpdns.org/installer/versionName.txt", info.versionNameWeb, 4000);
				if (info.versionWeb.empty() or info.versionNameWeb.empty()) {
					cout << "\n发现软件更新,";
				} else {
					cout << "\n发现软件更新: " << info.versionWeb[0] << " (" << info.versionNameWeb[0] << "),";
				}
				cout << "\n当前: " << info.Version << "\n\n";
				cout << "是否前往网站下载? (Y/y-是, 其它按键-否)\n";
				char ch = getch();
				if (ch == 'Y' or ch == 'y') {
					system("start \"\" \"https://seewokiller.whstu.dpdns.org/web/\"");
				}
				break;
			}
			case true: {
				word.recent.push_back("[*]有软件更新");
				break;
			}
		}
	} else {
		switch (IsPoweron) {
			case false: {
				cout << "\nVersion " << info.Version << ", 已是最新版本\n";
				break;
			}
		}
	}
	return;
}

void quickstart() {
	int step = 1;
	cls;
	while (step <= 6) {
		cls;
		gotoxy(0, 6);
		cout << "\n\n\n这是初学者引导程序。按a返回，按d继续，按s跳过所有\n\n";
		cout << "第" << step << "步，共6步\n\n";
		switch (step) {
			case 1: {
				cout << "首先，请将你的实体/软键盘切换为英文输入法，并关闭大写锁定。\n";
				cout << "希沃克星（经典界面）运行时，请不要点击界面，否则界面将会被选中，希沃克星的进程将会停止。\n";
				break;
			}
			case 2: {
				cout << "按 wasd 或 WASD 或 上下左右方向键 控制上下左右";
				break;
			}
			case 3: {
				cout << "按 空格键 或 回车键 确定";
				break;
			}
			case 4: {
				cout << "带有\">>>\"的选项包含子项目，可以按 空格键 或 回车键 打开";
				break;
			}
			case 5: {
				cout << "技巧：通过Windows“任务视图”将希沃克星转移至另一个桌面以躲避大部分老师的检查\n";
				cout << "瓦特工具箱Watt Toolkit可以加速对Steam、Github的访问，网址https://steampp.net/";
				break;
			}
			case 6: {
				cout << "你已经完成了初学者引导程序。欢迎使用希沃克星！\n本引导程序将会保留在“设置”板块中";
				break;
			}
			default:
				return;
		}
		char ch = getch();
		for (;; ch = getch()) {
			if (ch == 'a') {
				if (step > 1) {
					step--;
					break;
				}
			} else if (ch == 'd') {
				step++;
				break;
			} else if (ch == 's') {
				if (MessageBox(hwnd, _T("你确实要跳过吗？\n本引导程序将会保留在设置板块中"), _T("鸡叫"), MB_YESNO) == IDYES) {
					cls;
					return;
				}
			}
		}
	}
	cls;
}
void poweron(bool SkipCheckWinVer, bool fb) {
	//1深蓝，2深绿，3深青，4深红，5深紫，6深黄，7灰白（默认），8深灰
	//9浅蓝，10浅绿，11浅青，12浅红，13浅紫，14浅黄，15白色，0黑色
	if (fb == true) {
		word.recent.clear();
		word.all.clear();
		word.more.clear();
		word.setting.clear();
		word.recent = {"NULL", "一键解希沃锁屏", "晚自习制裁模式", "连点器(可防屏保)"};
		word.all = {"NULL", "循环清任务(上课防屏保)", "一键卸载", "晚自习制裁模式", "连点器(可防屏保)", "一键解希沃锁屏", "录制视频"};
		word.more = {"NULL", "冰点还原破解", "AI", "计算π"};
		word.setting = {"NULL", "退出", "冰点还原疑难解答", "命令行帮助"};
		return;
	}
	auto del = find(word.recent.begin(), word.recent.end(), "[*]有插件加载失败>>>");
	if (del != word.recent.end()) {
		word.recent.erase(del);
	}
	del = find(word.recent.begin(), word.recent.end(), "[*]有软件更新");
	if (del != word.recent.end()) {
		word.recent.erase(del);
	}
	setfont(30);
	connot_close_button();
	S(500);
	WHSTU_Rainbow();
	//校验文件
	gotoxy(16, 14);
	cll;
	cout << "正在校验配置文件(1/5)";
	gotoxy(15, 16);
	cout << "[=                   ]";
	taskbarprocess(TBPF_NORMAL, 5);
	CreateDirectory("./settings", NULL);
	ConfigNext::read_cfg_file(cfg);
	S(10);
	ConfigNext::check_cfg_valid(cfg);
	//-----
	gotoxy(16, 14);
	cll;
	cout << "正在验证系统版本(2/5)";
	gotoxy(15, 16);
	cout << "[=====               ]";
	taskbarprocess(TBPF_NORMAL, 25);
	S(10);
	//检测Windows版本
	typedef void(__stdcall * NTPROC)(DWORD*, DWORD*, DWORD*);
	HINSTANCE hinst = LoadLibrary(TEXT("ntdll.dll"));//加载DLL
	NTPROC GetNtVersionNumbers = (NTPROC)GetProcAddress(hinst, "RtlGetNtVersionNumbers");//获取函数地址
	DWORD dwMajor, dwMinor, dwBuildNumber;
	GetNtVersionNumbers(&dwMajor, &dwMinor, &dwBuildNumber);
	gotoxy(15, 14);
	printf("Windows版本: %d.%d", (int)dwMajor, (int)dwMinor);
	cout << "(3/5)      ";
	gotoxy(15, 16);
	cout << "[=======             ]";
	taskbarprocess(TBPF_NORMAL, 35);
	S(100);
	//总是新UI
	string startv = cfg.getRoot().lookup("start.StartOption");
	if (startv == "new") {
		string guipath = executable_path + "\\gui.exe";
		STARTUPINFO si = { sizeof(si) };//0
		PROCESS_INFORMATION pi;
		LPTSTR szCommandLine = _tcsdup(TEXT(guipath.c_str()));//有权限的都可以打开
		BOOL fSuccess = CreateProcess(NULL, szCommandLine, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi);//参数意义
		if (fSuccess) {
			gotoxy(15, 16);
			cout << "[=============       ]";
			taskbarprocess(TBPF_NORMAL, 65);
			S(10);
			gotoxy(15, 16);
			cout << "[====================]";
			taskbarprocess(TBPF_NORMAL, 100);
			S(200);
			ReleaseTaskbarInterface();
			exit(0);
		}
	}
	//-------
	dwMajorInt = static_cast<int>(dwMajor);
	dwMinorInt = static_cast<int>(dwMinor);
	float version = dwMajorInt + dwMinorInt * 0.1;
	if (SkipCheckWinVer == false and startv == "ask" and testmode == false) {
		if (version >= 6.1 and fileExist(".\\gui.exe") == true) {
			taskbarprocess(TBPF_PAUSED, 35);
			//ImmDisableIME(0);
			if (MessageBox(hwnd, _T("检测到你的系统为Windows 7+，\n是否使用全新UI？"), _T("提示"), MB_OKCANCEL) == 1) {
				string guipath = executable_path + "\\gui.exe";
				STARTUPINFO si = { sizeof(si) };//0
				PROCESS_INFORMATION pi;
				LPTSTR szCommandLine = _tcsdup(TEXT(guipath.c_str()));//有权限的都可以打开
				BOOL fSuccess = CreateProcess(NULL, szCommandLine, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi);//参数意义
				if (fSuccess) {
					gotoxy(15, 16);
					cout << "[=============       ]";
					taskbarprocess(TBPF_NORMAL, 65);
					S(10);
					gotoxy(15, 16);
					cout << "[====================]";
					taskbarprocess(TBPF_NORMAL, 100);
					S(200);
					ReleaseTaskbarInterface();
					exit(0);
				}
			}//返回1确定，2取消
		}
	}
	/*Windows 10-10.0
	Windows 8.1-6.3
	Windows 8-6.2
	Windows 7-6.1
	Windows Vista-6.0
	Windows XP 64位-5.2
	Windows XP-5.1
	Windows 2000-5.0
	https://learn.microsoft.com/zh-cn/windows/win32/sysinfo/operating-system-version
	*/
	gotoxy(15, 14);
	cll;
	cout << "正在加载插件(4/5)";
	gotoxy(15, 16);
	cout << "[==============      ]";
	CreateDirectory("./plugin", NULL);
	PLUGIN::PluginMain();
	//system("pause");


	gotoxy(15, 14);
	cll;
	cout << "正在清理(5/5)";
	gotoxy(15, 16);
	cout << "[==================  ]";
	taskbarprocess(TBPF_NORMAL, 55);
	//checkUpdate(true);
	string rm_command = "rmdir /s /q \"" + executable_path + "\\temp\\\" > nul 2>&1";
	system(rm_command.c_str());
	S(100);
	if (fileExist(".\\settings\\already-quick-started.seewokiller") == false) {
		cls;
		gotoxy(15, 14);
		cout << "你好";
		S(2000);
		gotoxy(15, 14);
		cout << "欢迎使用希沃克星";
		S(3000);
		quickstart();
		ofstream file(".\\settings\\already-quick-started.seewokiller");
		file.close();
	}
	gotoxy(15, 16);
	cout << "[====================]";
	taskbarprocess(TBPF_NORMAL, 100);
	S(10);
	setfont(30);
	taskbarprocess(TBPF_NOPROGRESS);
	return;
}

void recovery(string type = "") {
	if (type != "") {
		cout << type << endl;
		if (type == "uninstall") {
			system(".\\procgov.exe --unstall-all");
			system("rmdir /s /q \".\\seewofreeze\\\"");
			system("del \".\\ai.exe\"");
			system("del \".\\gui.exe\"");
			system("del \".\\pai.exe\"");
		} else if (type == "factoryreset") {
			int settings = system("rmdir /s /q \".\\settings\\\"");
			int rmdir = system("rmdir /s /q \".\\plugin\\\"");
			prints("删除配置文件", settings);
			cout << "\n";
			prints("删除所有插件", rmdir);
			if (settings == 0 and rmdir == 0) {
				cout << "\n\n操作已完成。\n";
			} else {
				cout << "\n\n操作失败。\n";
			}
		} else {
			cout << "Error.";
		}
		return;
	}
	cls;
	gotoxy(0, 3);
	cout << "   ==希沃克星恢复模式==\n";
	cout << "  软件版本 " << info.Version << " (" << info.VersionCode << ")\n";
	cout << "[0] 退出\n";
	cout << "[1] 重置配置文件\n";
	cout << "[2] 恢复出厂设置\n";
	cout << "[3] 重置新手引导程序状态\n";
	cout << "请输入数字: ";
	int in;
	while (1) {
		cin >> in;
		if (cin.fail() or in > 3 or in < -1) {
			cin.clear();
			cin.ignore(numeric_limits<streamsize>::max(), '\n');
			cout << "输入错误，请重试。输入\"0\"退出。\n";
			cout << "请输入数字: ";
		} else {
			break;
		}
	}
	switch (in) {
		case 0: {
			return;
		}
		case 1: {
			cls;
			gotoxy(0, 3);
			cout << "确实要重置配置文件吗? (y/n)\n";
			cout << "原配置文件将备份至: " << executable_path << "\\settings\\settings.cfg.bak";
			gotoxy(27, 3, false);
			while (true) {
				char ch = getch();
				if (ch == 'y') {
					break;
				} else if (ch == 'n') {
					return;
				}
			}
			int cp, del;
			if (fileExist("./settings/settings.cfg")) {
				cp = system("copy /Y ./settings/settings.cfg ./settings/settings.cfg.bak");
				del = system("del ./settings/settings.cfg");
			} else {
				cp = 1;
				del = 1;
				SetColorAndBackground(0, 7);
				cout << "操作无效: 配置文件不存在\n";
				SetColorAndBackground(7, 0);
			}
			prints("备份配置文件", cp);
			cout << "\n";
			prints("删除原文件", del);
			if (cp == 0 and del == 0) {
				cout << "\n\n操作已完成。\n";
			} else {
				cout << "\n\n操作失败。\n";
			}
			system("pause");
			break;
		}
		case 2: {
			cout << "确实要恢复出厂设置吗? 此操作不可恢复。(y/n)";
			while (true) {
				char ch = getch();
				if (ch == 'y') {
					break;
				} else if (ch == 'n') {
					return;
				}
			}
			int settings = system("rmdir /s /q \".\\settings\\\"");
			int rmdir = system("rmdir /s /q \".\\plugin\\\"");
			prints("删除配置文件", settings);
			cout << "\n";
			prints("删除所有插件", rmdir);
			if (settings == 0 and rmdir == 0) {
				cout << "\n\n操作已完成。\n";
			} else {
				cout << "\n\n操作失败。\n";
			}
			system("pause");
			break;
		}
		case 3: {
			cout << "确实要重置新手引导程序状态吗? 此操作不可恢复。(y/n)";
			while (true) {
				char ch = getch();
				if (ch == 'y') {
					break;
				} else if (ch == 'n') {
					return;
				}
			}
			int del = system("del ./settings/already-quick-started.seewokiller");
			prints("重置状态", del);
			if (del == 0) {
				cout << "\n\n操作已完成。\n";
			} else {
				cout << "\n\n操作失败。\n";
			}
			system("pause");
			break;
		}
	}
	return;
}

void about() {
	//初始化
	gotoxy(0, 3);
	SetColorAndBackground(7, 0);
	for (int i = 0; i < 18; i++) {
		cout << "                                               \n";
	}
	gotoxy(0, 3);
	//--------
	cout << "\nPowered by\n\n ";
	S(500);
	SetColorAndBackground(4, 12);
	cout << " W ";
	SetColorAndBackground(6, 14);
	cout << " H ";
	SetColorAndBackground(2, 10);
	cout << " S ";
	SetColorAndBackground(1, 9);
	cout << " T ";
	SetColorAndBackground(13, 5);
	cout << " U ";
	SetColorAndBackground(0, 0);
	cout << "   ";
	SetColorAndBackground(15, 8);
	cout << " S t u d i o ";
	SetColorAndBackground(7, 0);
	S(500);
	cout << "\n";
	cout << "\n" << info.AppNameEn << " " << info.Version << " (" << info.VersionName << ")\n";
	cout << "\n卓然第三帝国https://whstu.dpdns.org/提供技术支持";
	cout << "\n代码仓库：https://github.com/whstu/SeewoKiller/";
	cout << "\nSeewoKiller QQ 群：664929698";
	cout << "\n经典界面UI基于SlytherinOS框架, 使用开源头库libconfig, libcurl\n";
	SetColorAndBackground(10, 0);
	cout << "      Slytherin ";
	SetColorAndBackground(0, 2);
	cout << "O";
	SetColorAndBackground(7, 0);
	cout << "S";
	cout << "\n新版界面基于PyQt5和qfluentwidgets，网址https://qfluentwidgets.com/\n";
	cout << "\n技巧：通过Windows“任务视图”将希沃克星转移至另一个桌面以躲避大部分老师的检查\n";
	cout << "瓦特工具箱Watt Toolkit可以加速对Steam、Github的访问，网址https://steampp.net/\n";
	cout << "\n";
	cout << "“Slytherin(TM)”是J.K.Rowling的注册商标，版权归WizardingWorld(R)所有\n";
	cout << "\n按b回车即可返回\n";
	while (true) {
		string ans;
		cin >> ans;
		if (ans == "b") {
			return;
		}
		if (ans == "dev") {
			auto add = std::find(word.setting.begin(), word.setting.end(), "开发者选项>>>");
			if (add != word.setting.end()) {//如果存在
				cout << "开发者模式 已开启。不需要重复操作。\n";
			} else {
				word.setting.push_back("开发者选项>>>");
				cout << "开发者模式 已开启。\n按b后回车即可返回。\n";
			}
		}
	}
}

BOOL IsUserAnAdmin() {
	BOOL bResult = FALSE;
	SID_IDENTIFIER_AUTHORITY sia = SECURITY_NT_AUTHORITY;
	PSID pSid = NULL;
	if (AllocateAndInitializeSid(&sia, 2,
	                             SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS,
	                             0, 0, 0, 0, 0, 0, &pSid)) {
		// 检查当前线程或进程的访问令牌是否包含该SID
		if (!CheckTokenMembership(NULL, pSid, &bResult)) {
			// 如果CheckTokenMembership失败，则可能不是管理员，但也可能因为其他原因
			bResult = FALSE;
		}
		// 释放SID
		FreeSid(pSid);
	} else {
		// 如果SID分配失败，则默认不是管理员
		bResult = FALSE;
	}
	return bResult;
}
bool getadmin() {
	// 获取当前程序的完整路径
	TCHAR szPath[MAX_PATH];
	GetModuleFileName(NULL, szPath, MAX_PATH);

	// 检查当前用户是否是管理员
	if (!IsUserAnAdmin()) {
		// 如果不是管理员，则以管理员权限运行当前程序
		SHELLEXECUTEINFO sei = {0};
		sei.cbSize = sizeof(SHELLEXECUTEINFO);
		sei.lpFile = szPath;
		sei.nShow = SW_SHOWNORMAL;
		sei.lpVerb = _T("runas"); // 指定操作为以管理员身份运行

		ShellExecuteEx(&sei);
		return false;
	} else {
		// 如果已经是管理员，则正常继续
		cout << "已获得管理员权限\n";
		return true;
	}
}

void taskkill(bool KillSeewoService, bool Wanzixi) {
	bool value = cfg.getRoot().lookup("logging.WriteLogWhenKillApps");
	if (value) {
		CreateDirectory("./log", NULL);
	}
	long long n = 1;
	while (true) {
		if (value) {
			time_t now = time(nullptr);
			tm* localTime = localtime(&now);
			string filename = ".\\log\\log-" + to_string(localTime->tm_year + 1900) + "-" + to_string(localTime->tm_mon + 1) + "-" + to_string(localTime->tm_mday) + ".log";
			ofstream file(filename.c_str(), ios::app);
			now = time(nullptr);
			localTime = localtime(&now);
			string text = to_string(localTime->tm_hour) + ":" +
			              to_string(localTime->tm_min) + ":" +
			              (localTime->tm_sec < 10 ? "0" : "") +
			              to_string(localTime->tm_sec) +
			              "第" + to_string(n) + "次杀进程";
			text = GBKToUTF8(text);
			file << text << endl;
			file.close();
			n++;
		}
		thread a1(system, "TASKKILL /F /IM EasiRecorder.exe");
		a1.detach();
		//cout << "正在结束进程：轻录播\n";
		//cout << "TASKKILL /F /IM EasiRecorder.exe\n";
		system("TASKKILL /F /IM EasiRecorder.exe");
		if (KillSeewoService == true) {
			cout << "正在结束进程：希沃管家\n";
			thread b1(system, "TASKKILL /F /IM SeewoServiceAssistant.exe");
			thread b2(system, "TASKKILL /F /IM SeewoAbility.exe");
			thread b3(system, "TASKKILL /F /IM SeewoCore.exe");
			b1.detach();
			b2.detach();
			b3.join();
			//cout << "TASKKILL /F /IM SeewoServiceAssistant.exe\n";
			//system("TASKKILL /F /IM SeewoServiceAssistant.exe");
			//cout << "TASKKILL /F /IM SeewoAbility.exe\n";
			//system("TASKKILL /F /IM SeewoAbility.exe");
			//cout << "TASKKILL /F /IM SeewoCore.exe\n";
			//system("TASKKILL /F /IM SeewoCore.exe");
		}
		if (Wanzixi == true) {
			thread c1(system, "taskkill /f /t /im taskmgr.exe");
			thread c2(system, "TASKKILL /F /IM SystemSettings.exe");
			thread c3(system, "taskkill /f /fi \"WINDOWTITLE eq 网络连接\"");
			thread c4(system, "taskkill /f /fi \"WINDOWTITLE eq 控制面板\\网络和 Internet\\网络连接\"");
			thread c5(system, "TASKKILL /F /IM msedge.exe");
			thread c6(system, "TASKKILL /F /IM iexplore.exe");
			c1.detach();
			c2.detach();
			c3.join();
			c4.detach();
			c5.detach();
			c6.join();
			//system("taskkill /f /t /im taskmgr.exe");
			//cout << "正在结束进程：设置\n";
			//cout << "TASKKILL /F /IM SystemSettings.exe\n";
			//system("TASKKILL /F /IM SystemSettings.exe");
			//cout << "正在结束进程：控制面板\n";
			//cout << "TASKKILL /F /FI \"WINDOWTITLE eq 网络连接\"\n";
			//system("taskkill /f /fi \"WINDOWTITLE eq 网络连接\"");
			//system("taskkill /f /fi \"WINDOWTITLE eq 控制面板\\网络和 Internet\\网络连接\"");
			//cout << "正在结束进程：Edge\n";
			//cout << "TASKKILL /F /IM msedge.exe\n";
			//system("TASKKILL /F /IM msedge.exe");
			//cout << "正在结束进程：IE\n";
			//cout << "TASKKILL /F /IM iexplore.exe\n";
			//system("TASKKILL /F /IM iexplore.exe");
		}
	}
}

void uninstall() {
	cls;
	cout << "正在卸载轻录播\n";
	system("\"C:\\Program Files (x86)\\Seewo\\EasiRecorder\\Uninstall.exe\"");
	cout << "正在卸载Easicare\n";
	system("\"C:\\Program Files (x86)\\Seewo\\Easicare\\Uninstall.exe\"");
	cout << "正在卸载EasiAgent\n";
	system("\"C:\\Program Files (x86)\\Seewo\\EasiAgent\\Uninstall.exe\"");
	cout << "正在卸载希沃智能笔助手\n";
	system("\"C:\\Program Files (x86)\\Seewo\\SmartpenService\\Uninstall.exe\"");
	return;
}

void liandianqi() {
	cls;
	int gap;
	int x, y;
	SetColorAndBackground(4, 6);
	cout << "警告：请勿用于正常上课！";
	SetColorAndBackground(0, 7);
	cout << "\n\n点击间隔：单位为毫秒，不支持小数，可输入0";
	cout << "\n请输入点击间隔:";
	cin >> gap;
	while (cin.fail() or gap < 0) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << "输入错误，请重试:";
		cin >> gap;
	}
	cout << "\n\n点击坐标：点击屏幕的坐标，输入114514为默认（跟随鼠标位置移动）\n";
	cout << "请输入坐标x(横):";
	cin >> x;
	while (cin.fail() or x < 0) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << "输入错误，请重试:";
		cin >> x;
	}
	cout << "\n请输入坐标y(纵):";
	cin >> y;
	while (cin.fail() or y < 0) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << "输入错误，请重试：";
		cin >> y;
	}
	cout << "每" << gap << "秒点击屏幕一次，请将鼠标移动至合适位置\n";
	system("pause");
	long long i = 1;
	while (true) {
		cout << "\b\b\b\b\b\b\b\b\b\b\b\b\b\b" << i;
		POINT cur_pos;
		GetCursorPos(&cur_pos);
		if (x != 114514) {
			cur_pos.x = x;
		}
		if (y != 114514) {
			cur_pos.y = y;
		}
		mouse_event(MOUSEEVENTF_LEFTDOWN, cur_pos.x, cur_pos.y, 0, 0);
		mouse_event(MOUSEEVENTF_LEFTUP, cur_pos.x, cur_pos.y, 0, 0);
		i++;
		S(gap);
	}
}

void ExeLimitor() {
	gotoxy(2, 2);
	cout << "===应用占用限制-配置程序===\n";
	cout << "这是一个限制应用CPU、物理内存占用的程序。\n";
	cout << "每当启动你要求的应用时，应用会自动被限制，\n";
	cout << "而不需要启动希沃克星。\n";
	cout << "在你要求时，或卸载希沃克星时，这些限制会被移除。\n\n";
	system("pause");
	cls;
	gotoxy(0, 2);
	cout << "  ";
	SetColorAndBackground(0, 7);
	cout << " 选择操作 ";
	SetColorAndBackground(7, 0);
	cout << " - 输入数据 - 执行！";
	cout << "\n\n 选择你想要进行的操作\n\n";
	cout << "   0 退出\n";
	cout << "   1 启用对某应用的限制\n";
	cout << "   2 移除对某应用的限制\n";
	cout << "   3 移除对所有应用的限制\n";
	cout << "   10 挂起某个已启动的应用(实验性)\n";
	cout << "   11 取消挂起某个已启动的应用(实验性)\n";
	cout << "\n请输入选项(0-3/10/11)";
	int type;
	cin >> type;
	while (cin.fail() or type < 0 or type>11 or (type > 3 && type < 10)) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << "输入错误，请重试:";
		cin >> type;
	}
	if (type == 0) return;

	cls;
	gotoxy(0, 2);
	cout << "   选择操作  -";
	SetColorAndBackground(0, 7);
	cout << " 输入数据 ";
	SetColorAndBackground(7, 0);
	cout << "- 执行！";
	string exename = "";
	int cpuRate = -1, cpuCount = -1;
	LL maxmem = -1, maxjobmem = -1;
	if (type == 1 or type == 2 or type == 10 or type == 11) {
		cout << "\n\n请输入要限制的exe程序(输入路径请用双反斜杠,并加双引号): ";
		cout << "\n示例: java.exe  \"D:\\\\ClassIsland\\\\ClassIsland.exe\"";
		gotoxy(28, 4);
		cin >> exename;
		if (type == 1) {
			cout << "\n\n请输入应用运行时限制的cpu核心数(输入-1跳过): \n";
			cout << "请输入应用运行时限制的cpu占用量(输入-1跳过): \n";
			cout << " [*] cpu占用量指的是在已限制的cpu核心数内的占用量\n\n";
			cout << "请输入应用运行时单个线程限制的运行内存(输入-1跳过): \n";
			cout << "请输入应用运行时所有线程限制的运行内存的总和(输入-1跳过): \n";
			cout << " [*] 示例: 10K   4096M   32G";

			gotoxy(23, 7);
			cin >> cpuCount;
			while (cin.fail() or cpuCount < -1) {
				cin.clear();
				cin.ignore(numeric_limits<streamsize>::max(), '\n');
				gotoxy(23, 7);
				cout << "输入错误，请重试:";
				cin >> cpuCount;
			}

			gotoxy(23, 8);
			cin >> cpuRate;
			while (cin.fail() or cpuRate < -1) {
				cin.clear();
				cin.ignore(numeric_limits<streamsize>::max(), '\n');
				gotoxy(23, 8);
				cout << "输入错误，请重试:";
				cin >> cpuRate;
			}

			gotoxy(26, 11);
			cin >> maxmem;
			gotoxy(29, 12);
			cin >> maxjobmem;
		}
	}
	cout << "\n\n";

	string cmd = ".\\procgov.exe";
	switch (type) {
		case 1: {
			cmd = cmd + " --install";
			if (cpuRate == -1 and cpuCount == -1 and maxmem == -1 and maxjobmem == -1) {
				cout << "没有设置数据。不需要进行任何操作。\n";
				break;
			}
			if (cpuRate != -1) {
				/*
				--cpurate: The maximum CPU rate in % for the process.
				If you also set the affinity,the rate will apply only to
				the selected CPU cores. (Windows 8.1+)
												--From procgov.exe --help
				*/
				cmd = cmd + " --cpurate " + to_string(cpuRate);
			}
			if (cpuCount != -1) {
				cmd = cmd + " --cpu " + to_string(cpuCount);
			}
			if (maxmem != -1) {
				cmd = cmd + " --maxmem " + to_string(maxmem);
			}
			if (maxjobmem != -1) {
				/*
				Max committed memory usage for all the processes in the job.
				(accepted suffixes: K, M, or G)
												--From procgov.exe --help
				*/
				cmd = cmd + " --maxjobmem " + to_string(maxjobmem);
			}
			cmd = cmd + " " + exename;
			int stat = system(cmd.c_str());
			cout << "\n";
			prints("执行限制指令", stat);
			break;
		}
		case 2: {
			cmd = cmd + " --uninstall " + exename;
			int stat = system(cmd.c_str());
			cout << "\n";
			prints("执行卸载限制指令", stat);
			break;
		}
		case 3: {
			cmd = cmd + " --uninstall-all";
			int stat = system(cmd.c_str());
			cout << "\n";
			prints("执行卸载限制指令", stat);
			break;
		}
		case 10: {
			/*
			Freezes (suspends) the process or
			group of processes (EXPERIMENTAL).
					--From procgov.exe --help
			*/
			cmd = cmd + " --freeze " + exename;
			int stat = system(cmd.c_str());
			cout << "\n";
			prints("执行挂起指令", stat);
			break;
		}
		case 11: {
			cmd = cmd + " --thaw " + exename;
			int stat = system(cmd.c_str());
			cout << "\n";
			prints("执行取消挂起指令", stat);
			break;
		}
		default:
			break;
	}
	return;
}

void help(string name = "seewofreeze") {
	if (name == "seewofreeze") {
		cls;
		cout << "欢迎使用冰点还原帮助程序。\n";
		cout << "正在检测...\n";
		S(500);
		if (fileExist(".\\SeewoFreeze\\SeewoFreezeUI.exe") == false) {
			cls;
			cout << "检测到冰点还原软件不存在。\n";
			cout << "请检查是否安装了冰点还原模块。\n";
			cout << "\n如果您确认已经安装过冰点还原模块但仍无法使用，那么可能是杀毒软件问题。\n";
			cout << "请关闭杀毒软件后重试。\n";
			cout << "\n对于Windows安全中心，请进行以下操作：";
			cout << "打开Windows安全中心\n";
			cout << "选择“病毒和威胁防护”\n";
			cout << "找到所有“篡改”“扫描”选项，全部关闭\n";
			cout << "重新安装希沃克星。";
			system("pause");
			cls;
			return;
		}
		cls;
		cout << "请尝试执行以下操作。\n";
		cout << "选择希沃克星安装目录下的SeewoFreeze文件夹，打开属性\n";
		cout << "选择“安全”选项卡\n";
		cout << "选择“高级”\n";
		cout << "点击“禁用继承”\n";
		cout << "选择“从此对象中删除所有已继承的权限”\n";
		cout << "\n回到“高级”界面，点击“添加”\n";
		cout << "点击“选择主体”，在“对象名称”文本框中输入以下内容：\n";
		system("whoami");
		cout << "勾选“完全控制”\n";
		cout << "确定（如果窗口太大，可以用键盘回车）\n";
		cout << "确定，关闭属性\n应用时一定要应用于子文件和子文件夹！！！！\n";
		cout << "再次尝试冰点还原。\n";
		system("pause");
		return;
	}
	if (name == "command") {
		cls;
		cout << "希沃克星允许使用命令行直接启动指定任务。\n";
		cout << "晚自习制裁：";
		SetColorAndBackground(0, 7);
		cout << executable_path << "\\SeewoKiller.exe wanzixi";
		SetColorAndBackground(7, 0);
		cout << "\n\n循环清任务：";
		SetColorAndBackground(0, 7);
		cout << executable_path << "\\SeewoKiller.exe taskkill";
		SetColorAndBackground(7, 0);
		cout << "\n\n连点器：";
		SetColorAndBackground(0, 7);
		cout << executable_path << "\\SeewoKiller.exe liandianqi";
		SetColorAndBackground(7, 0);
		cout << "\n\n冰点破解：";
		SetColorAndBackground(0, 7);
		cout << executable_path << "\\SeewoKiller.exe seewofreeze";
		SetColorAndBackground(7, 0);
		cout << "\n";
		while (true) {
			cout << "按b并回车以返回";
			string b;
			cin >> b;
			if (b == "b") {
				return;
			}
		}
	}
	if (name == "plugin") {
		cls;
		cout << "错误的插件: \n";
		for (size_t i = 0; i < plugin.errorpath.size(); ++i) {
			cout << "  - " << plugin.errorpath[i] << endl;
		}
		cout << "\n";
		cout << "按r重试，按其它键返回\n";
		while (true) {
			if (getch() == 'r') {
				cls;
				poweron(true);
			}
			return;
		}
	}
}

struct JOKE { /*恶搞*/
	void kill() {
		while (true) {
			system("TASKKILL /F /IM wps.exe");
			system("TASKKILL /F /IM EasiNote.exe");
			system("TASKKILL /F /IM EasiNote.BrowserSubprocess.exe");
			system("TASKKILL /F /IM swenserver.exe");
			system("TASKKILL /F /IM Cvte.RemoteProcess.exe");
			system("TASKKILL /F /IM EasiCameraGuardian.exe");
			system("TASKKILL /F /IM EasiCamera.exe");
			system("TASKKILL /F /IM DingTalk.exe");
			system("TASKKILL /F /IM WeChat.exe");
		}
	}
	void copy_file() {
		MessageBox(hwnd, _T("此功能可以提取任意文件夹的所有内容，且支持U盘。\n你现在需要设置这些文件的位置和拷贝后存储的位置。"), _T("提示"), MB_OK);
		if (MessageBox(hwnd, _T("本软件不对你使用此功能造成的任何损失(包括但不限于驱逐电教、被叫去和老师喝茶等)负责，请慎重考虑！"), _T("警告"), MB_YESNO | MB_ICONWARNING) == IDNO) {
			return;
		}
		MessageBox(hwnd, _T("你需要在接下来的控制台中输入文件来源和拷贝后的文件去向。"), _T("提示"), MB_OK);
		SetColorAndBackground(7, 0);
		cout << "\n请输入文件来源。\n";
		SetColorAndBackground(4, 7);
		cout << "注意：文件夹名称最后要输入\\。本程序不支持复制单个文件。\n示例：E:\\，F:\\马说课件\\\n";
		SetColorAndBackground(7, 0);
		cout << "请输入(输入1退出程序):";
		string infile;
		cin >> infile;
		if (infile == "1") {
			return;
		}
		SetColorAndBackground(7, 0);
		cout << "\n请输入文件去向。\n";
		SetColorAndBackground(4, 7);
		cout << "注意：文件夹名称最后也要输入\\。\n";
		SetColorAndBackground(7, 0);
		cout << "请输入(输入0使用默认路径D:\\file\\，输入1退出程序):";
		string outfile;
		cin >> outfile;
		if (outfile == "0") {
			outfile = "D:\\file\\";
		}
		if (outfile == "1") {
			return;
		}
		cout << "设置完成。当U盘插入后（目录存在），希沃克星会自动复制其中的文件。\n按任意键后开始搜索。";
		getch();
		cls;
		cout << "开始！！\n------------------\n正在等待目录出现";
		string existpath = infile + "temp.dat";
		while (fileExist(existpath.c_str()) == false) {
			ofstream file(existpath.c_str());
			file << GBKToUTF8("");
			file.close();
		}
		string command = "del \"" + existpath + "\"";
		system(command.c_str());
		cout << "\n已找到文件夹，开始复制\n";
		command = "xcopy \"" + infile + "\" \"" + outfile + "\" /E /I /H /C /Y";
		system(command.c_str());
		cout << "\n";
		system("pause");
		return;
	}
	void MemoryEater() {
		gotoxy(5, 23);
		SetColorAndBackground(7, 0);
		cout << "当前状态: ";
		SetColorAndBackground(0, 7);
		cout << "未启动";
		gotoxy(0, 1);
		SetColorAndBackground(7, 0);
		cout << "此功能可以无限占用系统RAM内存，直至内存泄露\n";
		SetColorAndBackground(12, 0);
		cout << "[警告]";
		SetColorAndBackground(7, 0);
		cout << " 如果你正在使用机械硬盘,请不要使用此功能直至内存泄露。\n";
		cout << "       如果你正在使用SSD硬盘，请不要频繁使用此功能直至内存泄露。\n";
		cout << "       如果使用此功能时及时关闭，不会对存储设备造成较大影响。\n";
		cout << "       如果使用的内存超出机带RAM内存，Windows会使用硬盘作为虚拟内存，\n";
		cout << "       这可能会缩短SSD的寿命。\n\n";
		cout << "       内存泄露时，可能导致电脑蓝屏/全白，你将无法进行任何操作，只能断电强制关机。\n";
		cout << "       因此，不建议在搭载机械硬盘的设备上使用此功能。\n\n";
		cout << "       如果一定要尝试，请注意保存已打开的文档、图片等数据\n";
		cout << "       启动后，内存并不会马上被塞满，而是缓慢增加，所以不必担心。\n";
		cout << "       内存泄露可在电脑重启后自动恢复。\n\n";
		cout << "       为了退出此功能，你可以在此控制台中";
		SetColorAndBackground(0, 7);
		cout << "长按空格键";
		SetColorAndBackground(7, 0);
		cout << "(软键盘亦可)，\n";
		cout << "       或在任务管理器中结束SeewoKiller进程。\n\n";
		cout << "稍后，你将可以设置程序启动倒计时。\n";
		SetColorAndBackground(14, 0);
		cout << "启动后长按空格键退出进程！长按空格键退出进程！长按空格键退出进程！\n";
		SetColorAndBackground(7, 0);
		system("pause");
		long long time;
		gotoxy(5, 23);
		SetColorAndBackground(7, 0);
		cout << "当前状态: ";
		SetColorAndBackground(0, 7);
		cout << "未启动";
		SetColorAndBackground(7, 0);
		while (true) {
			gotoxy(0, 21);
			ClearLine();
			cout << "请输入倒计时时长(秒):";
			cin >> time;
			if (cin.fail()) {
				cin.clear();
				cin.ignore(numeric_limits<streamsize>::max(), '\n');
				cout << "输入错误，请重试。输入\"-1\"退出。";
			} else if (time == -1) {
				return;
			} else {
				break;
			}
		}
		cls;
		gotoxy(5, 23);
		SetColorAndBackground(7, 0);
		cout << "当前状态: ";
		SetColorAndBackground(0, 7);
		cout << "未启动";
		SetColorAndBackground(7, 0);
		gotoxy(0, 20);
		cout << "设置完成：" << time << "秒\n";
		system("pause");
		if (MessageBox(hwnd, _T("本软件不对你使用此功能造成的任何损失(包括但不限于驱逐电教、被叫去和老师喝茶等)负责，请慎重考虑！"), _T("警告"), MB_YESNO | MB_ICONWARNING) == IDNO) {
			return;
		}
		cls;
		gotoxy(5, 23);
		SetColorAndBackground(7, 0);
		cout << "当前状态: ";
		SetColorAndBackground(0, 6);
		cout << "倒计时";
		SetColorAndBackground(7, 0);
		gotoxy(0, 18);
		cout << "倒计时开始！  长按回车键可以打断计时并马上启动程序。\n[*] 计时器是阻塞式的，可能因为输出速度变化而导致计时不准\n";
		for (; time >= 0; time--) {
			ClearLine();
			gotoxy(0, 20);
			cout << time;
			S(1000);
			// 检测空格键（非阻塞）
			if (GetAsyncKeyState(VK_RETURN) & 0x8000) {
				cout << "\n检测到回车键，打断计时...\n";
				break;
			}
		}
		cls;

		gotoxy(5, 23);
		SetColorAndBackground(7, 0);
		cout << "当前状态: ";
		SetColorAndBackground(0, 12);
		cout << "已启动";
		SetColorAndBackground(7, 0);
		vector<int*> allocated;
		long long i = 0;
		const long long bytesPerAlloc = sizeof(int) * 10000000LL; // 40MB
		cout << fixed << setprecision(2);
		while (1) {
			i++;
			int* p = (int*)malloc(bytesPerAlloc);
			if (p == nullptr) {
				cerr << "内存分配失败! 已分配 " << i << " 次。\n";
				break;
			}
			memset(p, 0, bytesPerAlloc);
			allocated.push_back(p);      // 保存指针
			long long totalBytes = i * bytesPerAlloc;
			double totalMB = totalBytes / (1024.0 * 1024.0);
			double totalGB = totalMB / 1024.0;

			gotoxy(0, 15);
			ClearLine();
			cout << "malloc " << totalBytes << " bytes (已消耗: "
			     << totalMB << " MiB, or " << totalGB << " GiB)" << "\n";

			Sleep(200);
			// 检测空格键（非阻塞）
			if (GetAsyncKeyState(VK_SPACE) & 0x8000) {
				cout << "\n检测到空格键，开始释放内存并退出...\n";
				break;
			}
		}

		size_t freedCount = 0;
		for (int * ptr : allocated) {
			free(ptr);
			freedCount++;
			if (freedCount > 100) {
				gotoxy(5, 23);
				SetColorAndBackground(7, 0);
				cout << "当前状态: ";
				SetColorAndBackground(0, 6);
				cout << "释放中";
				SetColorAndBackground(7, 0);
				S(10);
			}
			gotoxy(0, 17);
			ClearLine();
			cout << "已释放 " << freedCount << " 块内存（ " << bytesPerAlloc*freedCount << " 字节）\n";
		}
		allocated.clear();

		gotoxy(5, 23);
		SetColorAndBackground(7, 0);
		cout << "当前状态: ";
		SetColorAndBackground(0, 10);
		cout << "已停止";
		SetColorAndBackground(7, 0);
		gotoxy(0, 17);
		ClearLine(true);
		cout << "已释放 " << freedCount << " 块内存（每块 " << bytesPerAlloc << " 字节）\n";
		ClearLine(true);

		system("pause");
		return;
	}
} joke;

struct Launcher {
	string listname(bool allowA, bool allowD, const vector<string>& liststring) {
		const int n = liststring.size() - 1;
		int channel = 1;
		if (n > 0) {
			gotoxy(0, 3);
			SetColorAndBackground(7, 0);
			for (int i = 1; i < channel; i++) {
				cout << liststring[i] << "\n";
			}
			SetColorAndBackground(0, 7);
			cout << liststring[channel] << "\n";
			SetColorAndBackground(7, 0);
			for (int i = channel + 1; i <= n; i++) {
				cout << liststring[i] << "\n";
			}
		} else {
			gotoxy(0, 3);
			SetColorAndBackground(0, 7);
			cout << "[暂无]\n";
			SetColorAndBackground(7, 0);
		}

		// 获取控制台输入句柄
		HANDLE hInput = GetStdHandle(STD_INPUT_HANDLE);
		DWORD eventsRead;
		INPUT_RECORD ir;
		while (1) {
			// 等待并读取一个输入事件（阻塞直到有事件）
			ReadConsoleInput(hInput, &ir, 1, &eventsRead);
			if (eventsRead == 0) continue;

			// 只处理键盘事件
			if (ir.EventType != KEY_EVENT) continue;
			KEY_EVENT_RECORD& ker = ir.Event.KeyEvent;

			// 忽略按键弹起事件
			if (!ker.bKeyDown) continue;

			// 获取虚拟键码
			WORD vk = ker.wVirtualKeyCode;
			char mapped = 0;

			// 检测方向键
			if (vk == VK_UP)    mapped = 'w';
			else if (vk == VK_DOWN)  mapped = 's';
			else if (vk == VK_LEFT)  mapped = 'a';
			else if (vk == VK_RIGHT) mapped = 'd';
			// 检测回车键（VK_RETURN）
			else if (vk == VK_RETURN) mapped = ' ';
			// 检测字母键（wasd / WASD）
			else {
				// 获取实际字符（包括大小写）
				char ch = ker.uChar.AsciiChar;
				if (ch == 'w' || ch == 'W' || ch == 's' || ch == 'S' ||
				    ch == 'a' || ch == 'A' || ch == 'd' || ch == 'D') {
					mapped = tolower(ch);
				}
				// 检测空格键
				else if (ch == ' ') {
					mapped = ' ';
				}
			}

			// 如果映射到有效字符，则进入原有的 switch 处理
			if (mapped != 0) {
				char x = mapped;  // 使用映射后的字符，后续 switch 不变
				switch (x) {
					case 's': {
						if (n <= 1) {
							break;
						}
						if (channel < n) {
							channel++;
						}
						gotoxy(0, 3);
						SetColorAndBackground(7, 0);
						for (int i = 1; i < channel; i++) {
							cout << liststring[i] << "\n";
						}
						SetColorAndBackground(0, 7);
						cout << liststring[channel] << "\n";
						SetColorAndBackground(7, 0);
						for (int i = channel + 1; i <= n; i++) {
							cout << liststring[i] << "\n";
						}
						break;
					}
					case 'w': {
						if (n <= 1) {
							break;
						}
						if (channel > 1) {
							channel--;
						}
						gotoxy(0, 3);
						SetColorAndBackground(7, 0);
						for (int i = 1; i < channel; i++) {
							cout << liststring[i] << "\n";
						}
						SetColorAndBackground(0, 7);
						cout << liststring[channel] << "\n";
						SetColorAndBackground(7, 0);
						for (int i = channel + 1; i <= n; i++) {
							cout << liststring[i] << "\n";
						}
						break;
					}
					case 'a': {
						if (allowA == true) {
							if (box > 1) {
								box--;
								return "-1";
							}
						}
						break;
					}
					case 'd': {
						if (allowD == true) {
							if (box < boxn) {
								box++;
								return "-1";
							}
						}
						break;
					}
					case ' ': {
						return liststring[channel];
					}
				}
			}
		}
		return "-2";
	}
	void head(string WindowTitle = "希沃克星", string cmdTitle = "SeewoKiller") {
		string cmd = "title " + WindowTitle;
		system(cmd.c_str());
		cls;
		gotoxy(0, 0);
		if (fastboot == true) {
			cout << cmdTitle;
		} else {
			cout << cmdTitle << "  /   Windows Innerversion " << dwMajorInt << "." << dwMinorInt;
		}
		gotoxy(0, 1);
		SetColorAndBackground(7, 0);
		for (int i = 1; i < box; i++) {
			cout << "| " << word.box[i] << " ";
		}
		SetColorAndBackground(0, 7);
		cout << "| " << word.box[box] << " |";
		SetColorAndBackground(7, 0);
		for (int i = box + 1; i <= boxn; i++) {
			cout << " " << word.box[i] << " |";
		}
		gotoxy(0, 2);
		cout << "----------------------";
	}
	void lcmain() {
		string s = "-1";
		while (1) {
			//主页面
			if (s == "-1") {
				cls;
				if (fastboot == true) {
					head("希沃克星fastboot模式", "SeewoKiller Fastboot");
				} else {
					head(info.AppName, info.AppNameEn);
				}
				switch (box) {
					case 1: {
						s = listname(false, true, word.recent);
						break;
					}
					case 2: {
						s = listname(true, true, word.all);
						break;
					}
					case 3: {
						s = listname(true, true, word.more);
						break;
					}
					case 4 : {
						s = listname(true, false, word.setting);
						break;
					}
				}
			} else if (s == "循环清任务(上课防屏保)") {
				taskkill(true, false);
			} else if (s == "[*]有插件加载失败>>>") {
				help("plugin");
				s = "-1";
				continue;
			} else if (s == "一键卸载") {
				uninstall();
				s = "-1";
				continue;
			} else if (s == "AI") {
				setfont(20);
				string aipath = ".\\ai.exe";
				system(aipath.c_str());
				system("pause");
				setfont(30);
				s = "-1";
				continue;
			} else if (s == "计算π") {
				setfont(20);
				string aipath = ".\\pai.exe";
				system(aipath.c_str());
				setfont(30);
				s = "-1";
				continue;
			} else if (s == "冰点还原破解") {
				system("title 冰点还原");
				cout << "\n请先关闭冰点窗口后再继续操作希沃克星。\n";
				string unfreezepath = executable_path + "\\SeewoFreeze\\SeewoFreezeUI.exe --startup-with-main-window";
				STARTUPINFO si = { sizeof(si) };//0
				PROCESS_INFORMATION pi;
				LPTSTR szCommandLine = _tcsdup(TEXT(unfreezepath.c_str()));//有权限的都可以打开
				BOOL fSuccess = CreateProcess(NULL, szCommandLine, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi);//参数意义
				if (fSuccess) { //把主进程暂停，等待子进程终止
					CloseHandle(pi.hThread);
					//暂停主进程的执行，直到child终止，该代码才可以继续运行
					WaitForSingleObject(pi.hProcess, INFINITE);
					CloseHandle(pi.hProcess);
				}
				//system(".\\SeewoFreeze\\SeewoFreezeUI.exe --startup-with-main-window");
				cout << "界面没有显示？试试设置中的冰点还原疑难解答！\n";
				system("pause");
				s = "-1";
				continue;
			} else if (s == "晚自习制裁模式") {
				system("title 制裁晚自习");
				taskkill(true, true);
				s = "-1";
				continue;
			} else if (s == "连点器(可防屏保)") {
				liandianqi();
				s = "-1";
				continue;
			} else if (s == "一键解希沃锁屏") {
				taskkill(true, true);
				s = "-1";
				continue;
			} else if (s == "录制视频") {
				cls;
				CamRecMain();
				s = "-1";
				continue;
			} else if (s == "应用占用限制器") {
				cls;
				ExeLimitor();
				system("pause");
				s = "-1";
				continue;
			} else if (s == "退出") {
				return;
			} else if (s.find("软件更新") != string::npos) {
				checkUpdate();
				system("pause");
				s = "-1";
				continue;
			} else if (s == "更新渠道") {
				//[TODO]
				s = "-1";
				continue;
			} else if (s == "关于") {
				about();
				s = "-1";
				continue;
			} else if (s == "启动初学者引导") {
				quickstart();
				s = "-1";
				continue;
			} else if (s == "冰点还原疑难解答") {
				help();
				s = "-1";
				continue;
			} else if (s == "使用新版界面") {
				string guipath = executable_path + "\\gui.exe";
				STARTUPINFO si = { sizeof(si) };//0
				PROCESS_INFORMATION pi;
				LPTSTR szCommandLine = _tcsdup(TEXT(guipath.c_str()));//有权限的都可以打开
				BOOL fSuccess = CreateProcess(NULL, szCommandLine, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi);//参数意义
				if (fSuccess) {
					return;
				}
			} else if (s == "管理插件>>>") {
				cls;
				PLUGIN::PluginManagerUI();
				s = "重载插件与配置文件";
				continue;
			} else if (s == "重载插件与配置文件") {
				cls;
				poweron(true);
				s = "-1";
				continue;
			} else if (s == "重启到fastboot(真的fast!)") {
				string fbpath = "./SeewoKiller.exe run fastboot";
				STARTUPINFO si = { sizeof(si) };//0
				PROCESS_INFORMATION pi;
				LPTSTR szCommandLine = _tcsdup(TEXT(fbpath.c_str()));//有权限的都可以打开
				BOOL fSuccess = CreateProcess(NULL, szCommandLine, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi);//参数意义
				if (fSuccess) {
					return;
				}
			} else if (s == "重启到recovery") {
				string recpath = "./SeewoKiller.exe run recovery";
				STARTUPINFO si = { sizeof(si) };//0
				PROCESS_INFORMATION pi;
				LPTSTR szCommandLine = _tcsdup(TEXT(recpath.c_str()));//有权限的都可以打开
				BOOL fSuccess = CreateProcess(NULL, szCommandLine, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi);//参数意义
				if (fSuccess) {
					return;
				}
			} else if (s.find("在晚自习制裁/循环清任务时启用日志") != string::npos) {
				bool config = cfg.getRoot().lookup("logging.WriteLogWhenKillApps");
				string value = config ? "true" : "false";
				value = "当前:" + value + "\n你要将此设置更改为什么？\n点击\"是\"设置为true，点击\"否\"设置为false，点击\"取消\"忽略修改";
				int ans = MessageBox(hwnd, value.c_str(), _T("修改变量"), MB_YESNOCANCEL);
				switch (ans) {
					case IDYES: {
						ConfigNext::WriteConfigValue(cfg, "logging.WriteLogWhenKillApps", true);
						if (MessageBox(hwnd, _T("修改完成，是否立即重新加载配置文件？\n日志文件保存在log文件夹下"), _T("提示"), MB_YESNO) == IDYES) {
							cls;
							poweron(true);
						}
						break;
					}
					case IDNO: {
						ConfigNext::WriteConfigValue(cfg, "logging.WriteLogWhenKillApps", false);
						if (MessageBox(hwnd, _T("修改完成，是否立即重新加载配置文件？"), _T("提示"), MB_YESNO) == IDYES) {
							cls;
							poweron(true);
						}
						break;
					}
				}
				s = "-1";
				continue;
			} else if (s == "命令行帮助") {
				help("command");
				s = "-1";
				continue;
			} else if (s == "-打开制裁日志文件夹") {
				if (!dirExist(executable_path + "\\log\\")) {
					MessageBox(hwnd, "日志文件夹不存在。似乎没有产生过日志。", _T("错误"), MB_OK | MB_ICONERROR);
					s = "-1";
					continue;
				}
				string command = "explorer.exe \"" + executable_path + "\\log\\\"";
				system(command.c_str());
				s = "-1";
				continue;
			} else if (s.find("允许使用“关闭”按钮") != string::npos) {
				bool config = cfg.getRoot().lookup("start.EnableCloseButtonOnConsole");
				string value = config ? "true" : "false";
				value = "当前:" + value + "\n你要将此设置更改为什么？\n点击\"是\"设置为true，点击\"否\"设置为false，点击\"取消\"忽略修改";
				int ans = MessageBox(hwnd, value.c_str(), _T("修改变量"), MB_YESNOCANCEL);
				switch (ans) {
					case IDYES: {
						ConfigNext::WriteConfigValue(cfg, "start.EnableCloseButtonOnConsole", true);
						MessageBox(hwnd, _T("修改完成，重启软件生效。"), _T("提示"), MB_OK);
						cls;
						poweron(true);
						break;
					}
					case IDNO: {
						ConfigNext::WriteConfigValue(cfg, "start.EnableCloseButtonOnConsole", false);
						MessageBox(hwnd, _T("修改完成，重载配置文件后生效。"), _T("提示"), MB_OK);
						cls;
						poweron(true);
						break;
					}
				}
				s = "-1";
				continue;
			} else if (s.find("启动设置") != string::npos) {
				string StartOption = cfg.getRoot().lookup("start.StartOption");
				if (StartOption == "new") {
					StartOption = "总是新UI";
				} else if (StartOption == "old") {
					StartOption = "总是旧UI";
				} else if (StartOption == "ask") {
					StartOption = "每次询问";
				} else {
					StartOption = "总是旧UI";
				}
				cout << "当前:" << StartOption ;
				cout << "\n你要将此设置更改为什么？\n";
				cout << "输入\"0\"设置为“总是询问”，\n";
				cout << "输入\"1\"设置为“总是新UI”，\n";
				cout << "输入\"2\"设置为“总是旧UI”，\n";
				cout << "输入\"-1\"忽略修改\n";
				cout << "请输入：";
				int ans;
				cin >> ans;
				while (ans > 2 or ans < -1 or cin.fail()) {
					cout << "输入错误, 请重试: ";
					cin.clear();//清除错误数据
					cin.ignore(numeric_limits<streamsize>::max(), '\n');//丢弃错误输入
					cin >> ans;
				}
				switch (ans) {
					case 0: {
						ConfigNext::WriteConfigValue(cfg, "start.StartOption", "ask");
						MessageBox(hwnd, _T("修改完成，重启软件生效。"), _T("提示"), MB_OK);
						cls;
						poweron(true);
						break;
					}
					case 1: {
						ConfigNext::WriteConfigValue(cfg, "start.StartOption", "new");
						MessageBox(hwnd, _T("修改完成，即刻生效。"), _T("提示"), MB_OK);
						cls;
						poweron(true);
						break;
					}
					case 2: {
						ConfigNext::WriteConfigValue(cfg, "start.StartOption", "old");
						MessageBox(hwnd, _T("修改完成，即刻生效。"), _T("提示"), MB_OK);
						cls;
						poweron(true);
						break;
					}
					default:
						break;
				}
				s = "-1";
				continue;
			} else if (s == "小游戏>>>") {
				head(info.AppName, info.AppNameEn);
				string d = listname(false, false, word.game);
				if (d == "返回") {
					s = "-1";
					continue;
				}
				if (d == "数字炸弹") {
					game("numberdamn");
				}
				if (d == "五子棋") {
					setfont(20);
					game("wzq");
					setfont(30);
				}
				if (d == "飞机大战") {
					cls;
					setfont(20);
					game("fjdz");
					setfont(30);
				}
				if (d == "恶魔轮盘赌") {
					cls;
					setfont(20);
					game("emlpd");
					setfont(30);
				}
			} else if (s == "恶搞>>>") {
				head(info.AppName, info.AppNameEn);
				string d = listname(false, false, word.joke);
				if (d == "返回") {
					s = "-1";
					continue;
				}
				if (d == "杀WPS+希沃白板+希沃视频展台") {
					joke.kill();
				}
				if (d == "提取U盘文件") {
					joke.copy_file();
					continue;
				}
				if (d == "RAM内存消耗器") {
					cls;
					joke.MemoryEater();
					continue;
				}
			} else if (s == "注册表>>>") {
				head(info.AppName, info.AppNameEn);
				string d = listname(false, false, word.reg);
				if (d == "返回") {
					s = "-1";
					continue;
				}
				if (d == "禁用任务栏菜单") {
					regedit("HKEY_LOCAL_MACHINE", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer\\", "NoTrayContextMenu", "REG_DWORD", "1");
					regedit("HKEY_CURRENT_USER", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer\\", "NoTrayContextMenu", "REG_DWORD", "1");
					restartexp();
				}
				if (d == "启用任务栏菜单") {
					regedit("HKEY_LOCAL_MACHINE", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer\\", "NoTrayContextMenu", "REG_DWORD", "0");
					regedit("HKEY_CURRENT_USER", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer\\", "NoTrayContextMenu", "REG_DWORD", "0");
					restartexp();
				}
				if (d == "禁用快捷键") {
					regedit("HKEY_CURRENT_USER", "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer\\", "NoWinKeys", "REG_DWORD", "1");
					restartexp();
				}
				if (d == "启用快捷键") {
					regedit("HKEY_CURRENT_USER", "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer\\", "NoWinKeys", "REG_DWORD", "0");
					restartexp();
				}
				if (d == "启用显示登录详细信息") {
					regedit("HKEY_LOCAL_MACHINE", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\System\\", "VerboseStatus", "REG_DWORD", "1");
					cout << "修改完成，请注销以检查是否修改成功。\n";
					if (MessageBox(hwnd, _T("你是否要现在注销？"), _T("注销确认"), MB_OKCANCEL) == 1) {//1确定，2取消
						system("shutdown /l");
					}
					system("pause");
				}
				if (d == "禁用显示登录详细信息") {
					regedit("HKEY_LOCAL_MACHINE", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\System\\", "VerboseStatus", "REG_DWORD", "0");
					cout << "修改完成，请注销以检查是否修改成功。\n";
					system("pause");
				}
				if (d == "登录时显示提示") {
					char title1[100];
					char title2[100];
					cout << "请输入主标题(50字以内)：";
					scanf_s("%s", title1, (unsigned)_countof(title1));
					cout << "请输入副标题(50字以内)：";
					scanf_s("%s", title2, (unsigned)_countof(title2));
					regedit("HKEY_LOCAL_MACHINE", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\System\\", "legalnoticecaption", "REG_SZ", title1);
					regedit("HKEY_LOCAL_MACHINE", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\System\\", "legalnoticetext", "REG_SZ", title2);
					cout << "修改完成，请注销以检查是否修改成功。\n";
					if (MessageBox(hwnd, _T("你是否要现在注销？"), _T("注销确认"), MB_OKCANCEL) == 1) {//1确定，2取消
						system("shutdown /l");
					}
					system("pause");
				}
				if (d == "取消登录时显示提示") {
					regedit("HKEY_LOCAL_MACHINE", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\System\\", "legalnoticecaption", "REG_SZ", "");
					regedit("HKEY_LOCAL_MACHINE", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\System\\", "legalnoticetext", "REG_SZ", "");
					cout << "修改完成，请注销以检查是否修改成功。\n";
					system("pause");
				}
			} else if (s == "开发者选项>>>") {
				head(info.AppName + " - 开发者", info.AppNameEn + " - DevMode");
				string d = listname(false, false, word.dev);
				if (d == "返回") {
					s = "-1";
					continue;
				}
				if (d == "释放进度条COM接口") {
					ReleaseTaskbarInterface();
					system("pause");
					continue;
				}
				if (d == "获取TrustedInstaller权限") {
					cout<<"\n\n警告：获取TrustedInstaller权限后，理论上可以删除C:\\下的任何文件。本软件的作者不会对你的错误操作负责。\n";
					cout<<"\n\n示例：输入cmd.exe，将获得具有TrustedInstaller权限的命令提示符。\n";
					cout<<"输入\"IsTrustedInstaller\"会执行cmd.exe /c whoami /groups | findstr TrustedInstaller(查看是否拥有TrustedInstaller权限)\n";
					cout<<"请输入要执行的指令: ";
					string cmd;
					cin>>cmd;
					if(cmd=="IsTrustedInstaller") cmd="cmd.exe /c whoami /groups | findstr TrustedInstaller";
					int rc = superUserTrIns(cmd.c_str());
					printf("进程结束, 返回值 %d\n", rc);
					system("pause");
				}
				if (d == "版本信息") {
					cout << "\nApp Name: " << info.AppName << endl;
					cout << "App Name (EN): " << info.AppNameEn << "\n\n";
					cout << "Version: " << info.Version << endl;
					cout << "Version Code: " << info.VersionCode << " (Build " << info.VersionCodeFull % 1000000 << ")" << endl;
					cout << "Version Name: " << info.VersionName << "\n\n";
					cout << "Version Code from Web: " << info.versionCodeWeb[0] << endl;
					system("pause");
					continue;
				}
				if (d == "关闭开发者模式") {
					auto del = std::find(word.setting.begin(), word.setting.end(), "开发者选项>>>");
					if (del != word.setting.end()) {
						word.setting.erase(del);
					}
					cout << "操作已完成。\n";
					system("pause");
					d = "返回";
					s = "-1";
					continue;
				}
			} else if (s.find("---") != string::npos) {
				s = "-1";
				continue;
			} else if (box == 3 and plugin.plugin.size() >= 1) {
				size_t pos = SearchForAddress(plugin.pluginName, s, true);
				string cmd = "NULL";
				if (plugin.pluginType[pos] == "exec") {
					string exec = plugin.pluginExec[pos][1];
					string execpath = executable_path + "\\plugin\\" + plugin.plugin[pos] + "\\";
					cmd = "cd /d \"" + execpath + "\" && \"" + exec + "\"";
				} else if (plugin.pluginType[pos] == "list") {
					head(info.AppName, info.AppNameEn);
					string d = listname(false, false, plugin.pluginList[pos]);
					if (d == "返回") {
						s = "-1";
						continue;
					}
					size_t pos2 = SearchForAddress(plugin.pluginList[pos], d, true);
					string exec = plugin.pluginExec[pos][pos2];
					string execpath = executable_path + "\\plugin\\" + plugin.plugin[pos] + "\\";
					cmd = "cd /d \"" + execpath + "\" && \"" + exec + "\"";
				} else {
					cout << "\n发生错误\n";
					s = "-1";
					continue;
				}
				if (plugin.pluginIsCls[pos]) {
					cls;
				}
				system(cmd.c_str());
				system("pause");
				if (plugin.pluginType[pos] == "exec") {
					s = "-1";
					continue;
				}
				/*for (int i = 1; i <= plugin.plugin.size() - 1; i++) {
					if (s == plugin.pluginName[i]) {
						string cmd="NULL";
						if(plugin.pluginType[i])


						string exec = plugin.pluginExec[i];
						string path = executable_path + "\\plugin\\" + plugin.plugin[i] + "\\";
						//cout << exec << endl;
						//cout<<plugin.pluginExec[i]<<endl;
						string cmd = "cd /d \"" + path + "\" && \"" + exec + "\"";
						//cout<<cmd<<endl;
						if(plugin.pluginIsCls[i]==true){
							cls;
						}
						system(cmd.c_str());
						cout << "\n";
					}
				}
				string cmd = "cd /d \"" + executable_path + "\"";
				system(cmd.c_str());
				//cout << "plugin test\n";
				system("pause");
				s = "-1";
				continue;
				//PLUGIN*/
			}  else {
				cout << "\nError\n";
				system("pause");
				s = "-1";
				continue;
			}
			//end
		}
	}
} lc;

int main(int argc, char *argv[]) {
	system("title 正在初始化");
	InitTaskbarInterface();
	curl_global_init(CURL_GLOBAL_DEFAULT);
	taskbarprocess(TBPF_INDETERMINATE);
	ImmDisableIME(0);
	info.versionWeb.clear();
	info.versionNameWeb.clear();
	srand((unsigned)time(NULL));
	system("title 正在检测管理员");
	//获取程序路径
	GetModuleFileNameA(NULL, path, MAX_PATH);
	executable_path = path;
	position = executable_path.find_last_of('\\');
	executable_path = executable_path.substr(0, position);
	xwbbpath = executable_path;
	//启动参数
	bool skipcheck = false;
	if (argc > 1) {
		taskbarprocess(TBPF_NOPROGRESS);
		system("title 希沃克星");
		string cmd[100];
		for (int i = 0; i < argc; i++) {
			cmd[i] = argv[i];
		}
		//不需要admin
		if (cmd[1] == "run") { //启动
			if (cmd[2] == "fastboot") {
				fastboot = true;
			}
			if (cmd[2] == "recovery") {
				if (argc <= 3) {
					recovery();
				} else {
					recovery(cmd[3]);
				}
				return 0;
			}
		}
		if (cmd[1] == "about") {
			about();
			return 0;
		}
		if (cmd[1] == "game") { //游戏
			if (argc <= 2) {
				cout << "参数缺失，程序自动退出\n关于game的使用方法\n";
				cout << "-wzq五子棋\n-numberdamn数字炸弹\n-fjdz飞机大战\n-emlpd恶魔轮盘赌";
			}
			setfont(20);
			cls;
			if (cmd[2] == "-wzq") {
				ShowWindow(hwnd, SW_MAXIMIZE);
				game("wzq");
			}
			if (cmd[2] == "-numberdamn") {
				game("numberdamn");
			}
			if (cmd[2] == "-fjdz") {
				ShowWindow(hwnd, SW_MAXIMIZE);
				game("fjdz");
			}
			if (cmd[2] == "-emlpd") {
				game("emlpd");
			}
			return 0;
		}
		//需要admin
		if (IsUserAnAdmin() == false) {
			cout << "命令行未取得管理员权限，程序无法运行。\n请使用管理员权限启动终端。";
			return 0;
		}
		if (cmd[1] == "ui") { //运行ui
			if (argc <= 2) {
				cout << "参数缺失，程序自动退出\n关于run的使用方法\n";
				cout << "-newui强制新UI\n-oldui强制旧UI\n";
				return 0;
			}
			if (cmd[2] == "-skipcheck") {
				skipcheck = true;
			}
			if (cmd[2] == "-oldui") {
				string unfreezepath = executable_path + "\\SeewoKiller.exe ui -skipcheck";
				STARTUPINFO si = { sizeof(si) };//0
				PROCESS_INFORMATION pi;
				LPTSTR szCommandLine = _tcsdup(TEXT(unfreezepath.c_str()));//有权限的都可以打开
				BOOL fSuccess = CreateProcess(NULL, szCommandLine, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi);//参数意义
				if (fSuccess) {
					return 0;
				}
			}
			if (cmd[2] == "-newui") {
				string unfreezepath = executable_path + "\\gui.exe";
				STARTUPINFO si = { sizeof(si) };//0
				PROCESS_INFORMATION pi;
				LPTSTR szCommandLine = _tcsdup(TEXT(unfreezepath.c_str()));//有权限的都可以打开
				BOOL fSuccess = CreateProcess(NULL, szCommandLine, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi);//参数意义
				if (fSuccess) {
					return 0;
				}
			}
		}
		if (cmd[1] == "taskkill") {
			taskkill(true, false);
			return 0;
		}
		if (cmd[1] == "wanzixi") {
			system("title 制裁晚自习");
			taskkill(true, true);
			return 0;
		}
		if (cmd[1] == "uninstall") {
			uninstall();
			return 0;
		}
		if (cmd[1] == "liandianqi") {
			system("title 连点器");
			liandianqi();
			return 0;
		}
		if (cmd[1] == "seewofreeze") {
			cout << "\n请先关闭冰点窗口后再继续操作。\n";
			string unfreezepath = executable_path + "\\SeewoFreeze\\SeewoFreezeUI.exe --startup-with-main-window";
			STARTUPINFO si = { sizeof(si) };//0
			PROCESS_INFORMATION pi;
			LPTSTR szCommandLine = _tcsdup(TEXT(unfreezepath.c_str()));//有权限的都可以打开
			BOOL fSuccess = CreateProcess(NULL, szCommandLine, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi);//参数意义
			if (fSuccess) { //把主进程暂停，等待子进程终止
				CloseHandle(pi.hThread);
				//暂停主进程的执行，直到child终止，该代码才可以继续运行
				WaitForSingleObject(pi.hProcess, INFINITE);
				CloseHandle(pi.hProcess);
			}
			return 0;
		}
		if (cmd[1] == "setvalue") { //修改配置
			if (argc <= 2) {
				cout << "参数缺失，程序自动退出\n关于setvalue的使用方法\n";
				cout << "-log更改日志设置\n";
				cout << "-start更改启动设置\n";
			}
			if (cmd[2] == "-log") {
				bool config = cfg.getRoot().lookup("logging.WriteLogWhenKillApps");
				string value = config ? "true" : "false";
				value = "当前:" + value + "\n你要将此设置更改为什么？\n点击\"是\"设置为true，点击\"否\"设置为false，点击\"取消\"忽略修改";
				int ans = MessageBox(hwnd, value.c_str(), _T("修改变量"), MB_YESNOCANCEL);
				switch (ans) {
					case IDYES: {
						ConfigNext::WriteConfigValue(cfg, "logging.WriteLogWhenKillApps", true);
						MessageBox(hwnd, _T("修改完成\n日志文件保存在log文件夹下"), _T("提示"), MB_OK);
						break;
					}
					case IDNO: {
						ConfigNext::WriteConfigValue(cfg, "logging.WriteLogWhenKillApps", false);
						MessageBox(hwnd, _T("修改完成"), _T("提示"), MB_OK);
						break;
					}
				}
			}
			if (cmd[2] == "-button") {
				bool config = cfg.getRoot().lookup("start.EnableCloseButtonOnConsole");
				string value = config ? "true" : "false";
				value = "当前:" + value + "\n你要将此设置更改为什么？\n点击\"是\"设置为true，点击\"否\"设置为false，点击\"取消\"忽略修改";
				int ans = MessageBox(hwnd, value.c_str(), _T("修改变量"), MB_YESNOCANCEL);
				switch (ans) {
					case IDYES: {
						ConfigNext::WriteConfigValue(cfg, "start.EnableCloseButtonOnConsole", true);
						MessageBox(hwnd, _T("修改完成"), _T("提示"), MB_OK);
						cls;
						poweron(true);
						break;
					}
					case IDNO: {
						ConfigNext::WriteConfigValue(cfg, "start.EnableCloseButtonOnConsole", false);
						MessageBox(hwnd, _T("修改完成"), _T("提示"), MB_OK);
						cls;
						poweron(true);
						break;
					}
				}
			}
			if (cmd[2] == "-start") {
				string StartOption = cfg.getRoot().lookup("start.StartOption");
				if (StartOption == "new") {
					StartOption = "总是新UI";
				} else if (StartOption == "old") {
					StartOption = "总是旧UI";
				} else if (StartOption == "ask") {
					StartOption = "每次询问";
				} else {
					StartOption = "总是旧UI";
				}
				cout << "当前:" << StartOption ;
				cout << "\n你要将此设置更改为什么？\n";
				cout << "输入\"0\"设置为“总是询问”，\n";
				cout << "输入\"1\"设置为“总是新UI”，\n";
				cout << "输入\"2\"设置为“总是旧UI”，\n";
				cout << "输入\"-1\"忽略修改\n";
				cout << "请输入：";
				int ans;
				cin >> ans;
				while (ans > 2 or ans < -1 or cin.fail()) {
					cout << "输入错误, 请重试: ";
					cin.clear();//清除错误数据
					cin.ignore(numeric_limits<streamsize>::max(), '\n');//丢弃错误输入
					cin >> ans;
				}
				switch (ans) {
					case 0: {
						ConfigNext::WriteConfigValue(cfg, "start.StartOption", "ask");
						MessageBox(hwnd, _T("修改完成"), _T("提示"), MB_OK);
						cls;
						poweron(true);
						break;
					}
					case 1: {
						ConfigNext::WriteConfigValue(cfg, "start.StartOption", "new");
						MessageBox(hwnd, _T("修改完成"), _T("提示"), MB_OK);
						cls;
						poweron(true);
						break;
					}
					case 2: {
						ConfigNext::WriteConfigValue(cfg, "start.StartOption", "old");
						MessageBox(hwnd, _T("修改完成，即刻生效。"), _T("提示"), MB_OK);
						cls;
						poweron(true);
						break;
					}
					default:
						break;
				}
			}
			return 0;
		}
		if (cmd[1] == "joke") { //恶搞
			if (argc <= 2) {
				cout << "参数缺失，程序自动退出\n关于joke的使用方法\n";
				cout << "-killapp杀上课用软件\n-copyfile提取U盘文件";
			}
			if (cmd[2] == "-killapp") {
				joke.kill();
			}
			if (cmd[2] == "-copyfile") {
				joke.copy_file();
			}
			return 0;
		}
		if (cmd[1] == "regedit") {
			if (argc <= 2) {
				cout << "参数缺失，程序自动退出\n";
			}
			if (cmd[2] == "-NoTrayContextMenu") {
				if (cmd[3] == "true") {
					regedit("HKEY_LOCAL_MACHINE", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer\\", "NoTrayContextMenu", "REG_DWORD", "1");
					regedit("HKEY_CURRENT_USER", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer\\", "NoTrayContextMenu", "REG_DWORD", "1");
					restartexp();
				} else if (cmd[3] == "false") {
					regedit("HKEY_LOCAL_MACHINE", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer\\", "NoTrayContextMenu", "REG_DWORD", "0");
					regedit("HKEY_CURRENT_USER", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer\\", "NoTrayContextMenu", "REG_DWORD", "0");
					restartexp();
				} else {
					cout << "参数错误\n";
				}
			}
			if (cmd[2] == "-NoWinKeys") {
				if (cmd[3] == "true") {
					regedit("HKEY_CURRENT_USER", "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer\\", "NoWinKeys", "REG_DWORD", "1");
					restartexp();
				} else if (cmd[3] == "false") {
					regedit("HKEY_CURRENT_USER", "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer\\", "NoWinKeys", "REG_DWORD", "0");
					restartexp();
				} else {
					cout << "参数错误\n";
				}
			}
			if (cmd[2] == "-VerboseStatus") {
				if (cmd[3] == "true") {
					regedit("HKEY_CURRENT_USER", "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer\\", "NoWinKeys", "REG_DWORD", "1");
					cout << "修改完成，请注销以检查是否修改成功。\n";
					if (MessageBox(hwnd, _T("你是否要现在注销？"), _T("注销确认"), MB_OKCANCEL) == 1) {//1确定，2取消
						system("shutdown /l");
					}
				} else if (cmd[3] == "false") {
					regedit("HKEY_LOCAL_MACHINE", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\System\\", "VerboseStatus", "REG_DWORD", "0");
					cout << "修改完成，请注销以检查是否修改成功。\n";
				} else {
					cout << "参数错误\n";
				}
			}
			if (cmd[2] == "-legalnotice") {
				if (cmd[3] == "true") {
					char title1[1010100];
					char title2[1010100];
					cout << "请输入主标题(505050字以内)：";
					scanf_s("%s", title1, (unsigned)_countof(title1));
					cout << "请输入副标题(505050字以内)：";
					scanf_s("%s", title2, (unsigned)_countof(title2));
					regedit("HKEY_LOCAL_MACHINE", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\System\\", "legalnoticecaption", "REG_SZ", title1);
					regedit("HKEY_LOCAL_MACHINE", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\System\\", "legalnoticetext", "REG_SZ", title2);
					cout << "修改完成，请注销以检查是否修改成功。\n";
					if (MessageBox(hwnd, _T("你是否要现在注销？"), _T("注销确认"), MB_OKCANCEL) == 1) {//1确定，2取消
						system("shutdown /l");
					}
				} else if (cmd[3] == "false") {
					regedit("HKEY_LOCAL_MACHINE", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\System\\", "legalnoticecaption", "REG_SZ", "");
					regedit("HKEY_LOCAL_MACHINE", "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\System\\", "legalnoticetext", "REG_SZ", "");
					cout << "修改完成，请注销以检查是否修改成功。\n";
				} else {
					cout << "参数错误\n";
				}
			}
			return 0;
		}
	}
	if (IsUserAnAdmin() == false and testmode == false) {
		if (getadmin() == false) {
			return 0;
		}
	}

	//检查更新
	thread UpD(checkUpdate, true);
	UpD.detach();
	//参数的数量
	//cout << argc << " arguments:" << endl;
	//循环打印所有参数
	/*for (int i = 0; i < argc; i++) {
	cout << argv[i] << endl;
	}*/
	//system(".\\SeewoKiller.exe qwert asdfg");
	system("title Seewo Killer Starting");
	poweron(skipcheck, fastboot);
	cls;
	system("title 希沃克星");
	lc.lcmain();
	ReleaseTaskbarInterface();
	return 0;
}
/*
This is an example of badges from Maple-Font
[TRACE][DEBUG][INFO][WARN][ERROR][FATAL]
[NOTE][HACK][MARK][EROR][WARNING]

An example for Messagebox()
if (MessageBox(NULL, _T("你干嘛哎呦"), _T("鸡叫"), MB_OKCANCEL) == 2) {
	return 0;
}//返回IDOK,IDCANCEL

An example for thread
thread t(taskbarprocess,TBPF_INDETERMINATE,0);
t.detach();不阻塞主进程
t.join();阻塞主进程
*/
