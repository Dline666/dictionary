#include "server.hpp"  //服务器头文件
#include "message.hpp" //消息协议头文件
#include <myhead.h>
#include <time.h> //时间头文件
#include <thread> //c++线程支持库

/*
    服务器构造函数
    功能：
    1.套接字创建
    2.端口号快速重用
    3.绑定ip地址和端口号
    参数：
    1：数据库管理指针
    2：ip地址
    3：端口号
*/

Server::Server(shared_ptr<DatabaseManager> db_manager, const string ip, int port) : db_manager_(db_manager), ip_(ip), port_(port), running_(false)
{
    // 创建套接字
    sfd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (sfd_ < 0)
    {
        throw runtime_error("socket error"); // 套接字创建失败，抛出异常
    }

    // 设置端口号快速重用
    int reuse = 1;
    if (setsockopt(sfd_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0)
    {
        close(sfd_);
        throw runtime_error("setsockopen error");
    }

    // 绑定ip地址和端口号
    sockaddr_in sin;
    sin.sin_family = AF_INET;
    //注意！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！
    //在绑定端口的时候，将主机字节序转换为网络字节序需要看sin.sin_port是什么类型的变量
    //因为sin.sin_port是16位的端口号,所以必须要用htons函数，不能使用htols函数
    //如果使用了htols函数会导致端口绑定失败，进而导致无法正常进行通信
    sin.sin_port = htons(port_);         


    sin.sin_addr.s_addr = inet_addr(ip_.c_str());

    // 绑定工作
    if (bind(sfd_, (sockaddr *)&sin, sizeof(sin)) < 0)
    {
        close(sfd_);
        throw runtime_error("bind error");
    }
}

/*
    析构函数
    功能：
    1.停止服务器运行
    参数：
    无
*/

Server::~Server()
{
    stop();
}

/*
    启动服务器函数
    功能：
    1.设置套接字为监听状态
    2.处理客户端连接请求
    参数：
    无
*/

bool Server::start()
{
    // 启动监听状态
    if (listen(sfd_, 5) < 0)
    {
        cerr << "listen error" << endl;
        return false;
    }

    // 设置运行状态
    running_ = true; // 现在可以接收客户端请求
    cout << "Server start on：" << ip_ << "：" << port_ << endl;

    // 等待客户端连接请求
    while (running_)
    {
        sockaddr_in client_addr;                  // 接收客户端的地址信息结构体
        socklen_t addr_len = sizeof(client_addr); // 客户端地址信息结构体的大小

        // 接收客户端连接请求操作
        cout<<"等待连接......"<<endl;
        int cfd = accept(sfd_, (struct sockaddr *)&client_addr, &addr_len);
        if (cfd < 0)
        {
            if (running_)
            {
                cerr << "accept error" << endl;
            }
            continue;
        }
        // 函数执行至此，连接成功
        // 创建分支线程来与客户端进行通信
        thread([this, cfd, client_addr]()
               {
            cout<<"client connected："<<inet_ntoa(client_addr.sin_addr)<<":"<<ntohs(client_addr.sin_port)<<endl;
            //调用客户端处理函数
            handleClient(cfd,client_addr); })
            .detach(); // 将线程设置为分离态，资源由系统自动回收
    }
    // 启动服务器成功
    return true;
}

/*
    停止服务器函数
    功能：
    1.停止服务器运行
    2.关闭套接字文件描述符
    参数:
    无
*/

bool Server::stop()
{
    if (running_)
    {
        running_ = false; // 停止运行
        close(sfd_);      // 关闭套接字文件描述符
        cout << "Server stopped" << endl;
        // 关闭成功
        return true;
    }
    // 服务器没有开启
    cout << "服务器处理关闭状态，无法关闭" << endl;
    return false;
}

/*
    处理客户端请求函数
    功能：
    1.根据不同的请求类型，做出不同的反馈
    参数：
    1:客户端套接字文件描述符
    2:客户端地址信息结构体
*/

void Server::handleClient(int cfd, sockaddr_in client_addr)
{
    Msg msg; // 存储收发的消息

    // 循环处理客户端消息
    while (true)
    {
        // 接收客户端消息
        ssize_t recv_len = recv(cfd, &msg, sizeof(msg), 0);
        // 没有接收到消息
        if (recv_len <= 0)
        {
            if (recv_len == 0) // 当前客户端已经下线
            {
                //下线后设置登录状态为0，并且关闭套接字
                //db_manager_->logoutUser(msg.name);        //msg没有收到消息
                close(cfd);         
                cout << "Client disconnected:" << inet_ntoa(client_addr.sin_addr) << endl;
            }
            else
            {
                cerr << "recv error" << endl;
            }
            break;
        }

        // 正常读取到客户端的消息
        // 转换字节序
        msg.hostByteOrder();

        // 准备响应消息
        Msg response;                                            // 用于回复消息的容器
        strncpy(response.name, msg.name, sizeof(response.name)); // 标识传递对象
        response.type = msg.type;                                // 回复消息的类型

        // 根据不同的消息请求处理不同的响应
        switch (msg.type)
        {
            case R: // 用户注册
            {
                int success = db_manager_->registerUser(msg.name, msg.text);
                // 成功返回OK,失败表示已经存在用户
                strcpy(response.text, success ? "**OK**" : "**EXISTS**");
                break;
            }
            case L: // 用户登录
            {
                cout << "登录请求 - 用户名: " << msg.name << endl;  // 调试
                bool is_online = false; // 判断是否在线
                bool success = db_manager_->loginUser(msg.name, msg.text, is_online);

                cout << "登录处理后 - 用户名: " << msg.name << endl;  // 调试

                if (success)
                {
                    strcpy(response.text, is_online ? "**EXISTS**" : "**OK**");
                }
                else
                {
                    strcpy(response.text, "**FAIL**");
                }
                break;
            }
            case Q: // 用户退出
            {
                db_manager_->logoutUser(msg.name);
                cout<<"用户"<<msg.name<<"退出登录"<<inet_ntoa(client_addr.sin_addr)<<"："<<ntohs(client_addr.sin_port)<<endl;
                /**********不能退出连接，只是退出登录，不是退出通信**********/
                //close(cfd);
                break;
            }
            case S: // 单词查询
            {
                string meaning; // 单词含义
                if (db_manager_->querryWord(msg.text, meaning))
                {
                    // 找到单词，返回单词和含义
                    snprintf(response.text, sizeof(response.text), "%s %s", msg.text, meaning.c_str());
                }
                else
                {
                    // 没有找到单词
                    strcpy(response.text, "Not Found");
                }

                // 保存查找单词记录
                time_t now = time(NULL);                                            // 获取当前系统时间对应的秒数
                tm *local = localtime(&now);                                        // 将以秒数为单位的时间转换为时间的结构
                char time_str[20] = "";                                             // 保存当前系统时间的字符串
                strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", local); // 将结构体中的年月日时分秒转变为格式串

                // 调用函数记录历史
                db_manager_->recordHistory(msg.name, msg.text, meaning, time_str);
                break;
            }
            case H: // 历史记录
            {
                string history; // 保存得到的历史记录
                if (db_manager_->getHistory(msg.name, history))
                {
                    // 表示执行成功，history中为历史记录
                    strncpy(response.text, history.c_str(), sizeof(response.text)); // 历史记录发送给客户端
                }
                else
                {
                    strcpy(response.text, "No history"); // 当前用户没有查询历史记录
                }
                break;
            }
            default:
            {
                strcpy(response.text, "Ivalid Command"); // 非法请求，可能是由于没有转换网络字节序导致！！！！！！
                break;
            }
        }
        // 发送响应
        cout << "发送响应 - 用户名: " << response.name << ", 文本: " << response.text << endl;  // 调试
        response.networkByteOrder(); // 先转变为网络字节序
        if (send(cfd, &response, sizeof(response), 0) < 0)
        {
            cerr << "send error" << endl;
            break;
        }

        // 如果要查询历史记录，最后输出历史查询结束
        if (msg.type == H)
        {
            strcpy(response.text, "**OVER**");
            /************修改点4，在发送信息前一定要进行网络字节序的转换********/
            response.networkByteOrder();
            send(cfd, &response, sizeof(response), 0);
        }
    }
    // 关闭客户端套接字
    close(cfd);
}

//获取当前系统时间的静态成员函数
string Server::getCurrentTime()
{
    //保存查单词记录
    time_t now = time(NULL);        //获取当前系统时间对应的秒数
    tm *local = localtime(&now);    //将以秒为单位的时间转变为时间的结构体
char time_str[20] = "";         //保存当前系统时间的字符串
    strftime(time_str,sizeof(time_str),"%Y-%m-%d %H:%M:%S",local);  //将结构体中的年月日时分秒转变为格式串

    return string(time_str);
}