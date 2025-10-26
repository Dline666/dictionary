#ifndef CLIENT_CPP
#define CLIENT_CPP

#include"message.hpp"

class DictClient
{
public:
    
    //构造函数
    DictClient(const string &ip,int port);      
    //析构函数
    ~DictClient();
    //运行客户端函数
    void run();
private:
    int sockfd_;            //客户端套接字文件描述符
    string username_;       //用户名
    bool is_logged_in_;     //登录状态

    //请空套接字
    void clearSocketBuffer();
    //网络连接函数
    bool connectToServer(const string &ip,int port);

    //处理业务逻辑函数
    void showMainMenu();        //展示主菜单
    void handleMainMenuInput(); //处理主菜单输入
    void showUserMenu();        //展示业务菜单
    void handleUserMenuInput(); //处理业务菜单输入

    bool doRegister();          //注册功能
    bool doLogin();             //登录功能
    void doQuerry();             //查询单词功能
    void doHistory();           //查询历史记录功能
    void doQuit();              //退出功能
};



#endif