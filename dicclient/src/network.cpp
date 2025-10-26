#include"client.hpp"

/*
    网络连接函数
    功能：
    1.与服务器建立tcp连接
    参数：
    1.服务器端ip地址
    2.服务器端端口号
*/
bool DictClient::connectToServer(const string &ip,int port)
{
    //创建套接字文件描述符
    sockfd_ = socket(AF_INET,SOCK_STREAM,0);
    if(sockfd_<0)
    {
        perror("socket error");
        return false;
    }

    //设置端口号快速重用
    int reuse = 1;
    if(setsockopt(sockfd_,SOL_SOCKET,SO_REUSEPORT,&reuse,sizeof(reuse))<0)
    {
        perror("setsockopt error");
        return false;
    }

    //填充服务器地址信息结构体
    sockaddr_in sin;
    sin.sin_family = AF_INET;       //通信域
    sin.sin_port = htons(port);     //服务器端口号
    sin.sin_addr.s_addr = inet_addr(ip.c_str());    //服务器ip地址

    //连接服务器
    if(connect(sockfd_,(struct sockaddr*)&sin,sizeof(sin))<0)
    {
        perror("connect error");
        return false;
    }
    return true;
}