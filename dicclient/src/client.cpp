#include "client.hpp"
#include <stdexcept> //异常处理类头文件
#include <myhead.h>

/*
    构造函数
    功能：
    1.初始化客户端状态
    2.调用网络连接功能
    参数：
    1.服务器端ip地址
    2.服务器端端口号
*/
DictClient::DictClient(const string &ip, int port) : sockfd_(-1), is_logged_in_(false)
{
    // 网络连接函数调用
    if (!connectToServer(ip, port))
    {
        throw runtime_error("connect to server error");
    }
}
/*
    析构函数
    功能：
    1.退出登录
    2.关闭套接字文件描述符
    参数：
    无
*/
DictClient::~DictClient()
{
    // 判断客户端是否存在
    if (sockfd_ >= 0)
    {
        doQuit();       // 退出用户
        close(sockfd_); // 关闭套接字
    }
}
/*
    运行客户端函数
    功能：

    参数：
    无
*/
void DictClient::run()
{
    while (true)
    {
        // 展示主菜单
        showMainMenu();
        // 处理主菜单输入;;
        handleMainMenuInput();
    }
}

/*
    清空套接字函数
    功能：
    1. 将套接字文件描述符中的内容清空
    参数：
    无
*/
void DictClient::clearSocketBuffer()
{
    // 设置套接字为非阻塞模式
    int flags = fcntl(sockfd_, F_GETFL, 0);
    fcntl(sockfd_, F_SETFL, flags | O_NONBLOCK);

    // 清空接收缓冲区
    char buffer[256];
    while (recv(sockfd_, buffer, sizeof(buffer), 0) > 0)
    {
        // 丢弃所有数据
    }

    // 恢复为阻塞模式
    fcntl(sockfd_, F_SETFL, flags);
}

/*
    展示主菜单函数
    功能：
    展示主菜单
    参数：
    无
*/
void DictClient::showMainMenu()
{
    // 清屏
    system("clear");
    cout << "*****************************" << endl;
    cout << "************1.注册************" << endl;
    cout << "************2.登录************" << endl;
    cout << "************3.退出***********" << endl;
    cout << "*****************************" << endl;
    cout << "请选择:";
}

/*
    处理主菜单输入函数
    功能：
    1.处理主菜单输入
    参数：
    无
*/
void DictClient::handleMainMenuInput()
{
    int choice; // 选择功能
    cin >> choice;
    cin.ignore();        // 清除缓冲区
    clearSocketBuffer(); // 清空套接字中的数据
    // 选择
    switch (choice)
    {
    case R:
        doRegister();
        break;
    case L:
        if (doLogin())
        {
            // 登录状态展示二级菜单
            while (is_logged_in_)
            {
                clearSocketBuffer(); // 清空套接字中的数据
                showUserMenu();
                // 处理二级菜单输入
                handleUserMenuInput();
            }
        }
        break;
    case Q:
        doQuit();
        //关闭套接字
        close(sockfd_);
        //退出进程
        exit(EXIT_SUCCESS);
    default:
        cout << "无效的选择" << endl;
        break;
    }
    cout << "按回车继续...";
    cin.get(); // 吸收回车
}

/*
    业务菜单函数
    功能：
    1.打印业务菜单
    参数：
    无
*/
void DictClient::showUserMenu()
{
    // system("clear");        //清屏
    if (is_logged_in_)
    {
        cout << "当前用户为：" << username_ << endl;
    }

    cout << "************************************" << endl;
    cout << "****************1.查单词**************" << endl;
    cout << "****************2.历史记录*************" << endl;
    cout << "****************3.退出登录***********" << endl;
    cout << "************************************" << endl;
    cout << "请选择（请输入数字）：" << endl;
}

/*
    处理业务菜单输入函数
    功能：
    1.处理业务菜单输入
    参数：
    无
*/
void DictClient::handleUserMenuInput()
{
    int choice;
    cin >> choice;
    cin.ignore();

    // 选择
    switch (choice)
    {
    case 1:
        doQuerry();
        break;
    case 2:
        doHistory();
        break;
    case 3:
        doQuit();
        return;
    default:
        cout << "无效选择" << endl;
        break;
    }
    cout << "按回车键继续..." << endl;
    cin.get(); // 接收空行
}

/*
    注册函数
    功能：
    1.完成用户注册
    参数：
    无
*/
bool DictClient::doRegister()
{
    // 定义相关数据信息
    Msg msg;
    msg.type = R; // 注册类型

    // 输入用户名和密码
    cout << "请输入用户名称（最长" << MAXNAMESIZE - 1 << "字符）：";
    cin.getline(msg.name, sizeof(msg.name));
    cout << "请输入密码（最长" << MAXTEXTSIZE - 1 << "字符）：";
    cin.getline(msg.text, sizeof(msg.text));

    // 转换为网络字节序
    msg.networkByteOrder();
    // 发送到服务器端
    if (send(sockfd_, &msg, sizeof(msg), 0) < 0)
    {
        perror("注册请求失败");
        return false;
    }

    // 程序执行至此，注册成功
    if (recv(sockfd_, &msg, sizeof(msg), 0) < 0)
    {
        perror("recv error");
        return false;
    }
    // 成功接收到来自服务器端的消息
    msg.hostByteOrder(); // 转换为主机字节序
    // 处理服务器的响应
    if (strcmp(msg.text, "**OK**") == 0)
    {
        cout << "注册成功" << endl;
        return true;
    }
    else if (strcmp(msg.text, "**EXISTS**") == 0)
    {
        cout << "注册失败，用户名已经存在" << endl;
    }
    else
    {
        cout << "注册失败，未知错误" << endl;
    }
    return false;
}

/*
    登录函数
    功能：
    1.完成用户登录
    参数：
    无
*/
bool DictClient::doLogin()
{
    // 定义相关数据信息
    Msg msg;

    msg.type = L; // 登录类型

    // 输入用户名和密码
    cout << "请输入用户名称（最长" << MAXNAMESIZE - 1 << "字符）：";
    cin.getline(msg.name, sizeof(msg.name));
    cout << "请输入密码（最长" << MAXTEXTSIZE - 1 << "字符）：";
    cin.getline(msg.text, sizeof(msg.text));

    // 转换为网络字节序
    msg.networkByteOrder();
    // 发送到服务器端
    if (send(sockfd_, &msg, sizeof(msg), 0) < 0)
    {
        perror("登录请求失败");
        return false;
    }

    // 程序执行至此，登录成功
    if (recv(sockfd_, &msg, sizeof(msg), 0) < 0)
    {
        perror("recv error");
        return false;
    }
    // ✅ 调试输出接收到的原始数据
    cout << "DEBUG - 原始接收 - 用户名: '" << msg.name << "', 文本: '" << msg.text << "'" << endl;

    // 成功接收到来自服务器端的消息
    msg.hostByteOrder(); // 转换为主机字节序

    // 处理信息
    if (strcmp(msg.text, "**OK**") == 0)
    {
        cout << "登录成功" << endl;
        username_ = msg.name;
        is_logged_in_ = true;
        return true;
    }
    else if (strcmp(msg.text, "**EXISTS**") == 0)
    {
        cout << "登录失败，用户已经在线" << endl;
    }
    else
    {
        username_.clear();
        is_logged_in_ = false;
        cout << "登录失败，用户不存在或用户名和密码不匹配" << endl;
    }
    return false;
}

/*
    单词查询函数
    功能：
    1.完成用户查询单词
    参数：
    无
*/
void DictClient::doQuerry()
{
    Msg msg;
    msg.type = S; // 注册类型

    strcpy(msg.name, username_.c_str()); // 发出请求的的用户
    // 循环查询单词
    while (true)
    {
        cout << "请输入要查询的单词（输入#后结束查询）：";
        cin.getline(msg.text, sizeof(msg.text));

        // 判断是否结束查询
        if (strcmp(msg.text, "#") == 0)
        {
            cout << "结束查询";
            cout << "*************************" << endl;
            break;
        }

        /*************************转换字节序*****************************/
        msg.networkByteOrder();
        // 发送要查询的消息
        if (send(sockfd_, &msg, sizeof(msg), 0) < 0)
        {
            perror("发送查询消息失败");
            return;
        }

        // 接收响应
        if (recv(sockfd_, &msg, sizeof(msg), 0) < 0)
        {
            perror("recv error");
            return;
        }
        msg.hostByteOrder();
        cout << "释义为：" << msg.text << endl;
    }
}

/*
    查询历史记录函数
    功能：
    1.完成用户查询历史记录
    参数：
    无
*/
void DictClient::doHistory()
{
    Msg msg;
    msg.type = H; // 查询历史记录类型

    strcpy(msg.name, username_.c_str()); // 发出请求的的用户

    // 转换字节序
    msg.networkByteOrder();
    if (send(sockfd_, &msg, sizeof(msg), 0) < 0)
    {
        perror("send error");
        return;
    }
    cout << "查询历史记录：" << endl;
    while (true)
    {
        if (recv(sockfd_, &msg, sizeof(msg), 0) <= 0)
        {
            perror("接收历史信息失败");
            return;
        }
        msg.hostByteOrder();
        // 判断是否查询完毕
        if (strcmp(msg.text, "**OVER**") == 0)
        {
            break;
        }
        // 展示历史消息
        cout << msg.text << endl;
    }
}

/*
    退出函数
    功能：
    1.完成用户退出功能
    参数：
    无
*/
void DictClient::doQuit()
{
    if (is_logged_in_)
    {
        Msg msg;
        msg.type = Q;
        strcpy(msg.name, username_.c_str());
        msg.networkByteOrder();
        if (send(sockfd_, &msg, sizeof(msg), 0) < 0)
        {
            perror("发送退出请求失败");
            return;
        }
        else
        {
            is_logged_in_ = false; // 离线
            username_.clear();
            cout << "用户退出" << endl;
        }
    }
}