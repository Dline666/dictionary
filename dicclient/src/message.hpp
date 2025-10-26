#ifndef MESSAGE_HPP
#define MESSAGE_HPP

#include<myhead.h>

//操作类型定义
#define R 1     //用户注册
#define L 2     //用户登录
#define Q 3     //用户退出
#define S 4     //单词查询
#define H 5     //历史记录

#define MAXNAMESIZE 20
#define MAXTEXTSIZE 128

//定义客户端和服务器进行数据通信的协议
struct Msg
{
    int type;   //操作类型
    char name[MAXNAMESIZE];  //用户名
    char text[MAXTEXTSIZE]; //文本内容  （用户名/密码/单词）
    //定义字节序转换函数
    void networkByteOrder()
    {
        type = htonl(type);
    }   
    //网络字节序转主机字节序
    void hostByteOrder()
    {
        type = ntohl(type);
    }
};

#endif