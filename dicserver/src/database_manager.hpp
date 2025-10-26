#ifndef DATABASE_MANAGER_H
#define DATABASE_MANAGER_H

#include<myhead.h>
#include<sqlite3.h>     //sqlite3数据库头文件
#include<string>
#include<mutex>
#include<memory>        //智能指针所在的头文件

class DatabaseManager
{
public:
    //构造函数：外部传入用户库的路径以及单词库的路径
    DatabaseManager(const string &usr_da_path,const string &dict_db_path);
    ~DatabaseManager();

    //初始化数据库
    bool initializeDatabase();

    // //用户的各种请求
    bool registerUser(const string &name,const string &passwd);                 //用户注册
    bool loginUser(const string &name,const string &passwd,bool &is_online);    //用户登录
    bool logoutUser(const string &name);                                        //用户退出


    // //单词表的操作
    bool querryWord(const string &word,string &meaning);                        //查询单词
    bool recordHistory(const string &name,const string &word,const string &meaning,const string &time); //历史记录
    bool getHistory(const string name,string &history);

private:
    sqlite3 *usr_db_;          //用户数据库指针
    sqlite3 *dict_db_;         //单词数据库指针
    mutex usr_mutex_;           //用户互斥锁
    mutex dict_mutex_;          //单词库互斥锁

    //定义私有函数
    bool initializeUserDB();        //初始化用户表
    bool initializeDictDB();        //初始化单词表
    bool dictToDatabase();          //导入单词表到数据库

    //执行sql语句的函数
    bool executeSQL(sqlite3 *db,const string &sql,char **errmsg = NULL);
};

#endif