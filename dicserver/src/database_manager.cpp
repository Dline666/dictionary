#include"database_manager.hpp"
#include<fstream>       //IO操作的头文件
#include<ctime>         //获取时间的头文件
#include<stdexcept>     //异常处理头文件

#define DICT_PATH "./dict.txt"  //单词文本的文件路径

// 构造函数：外部传入用户库的路径以及单词库的路径
DatabaseManager::DatabaseManager(const string &usr_db_path, const string &dict_db_path)
{
    //打开或者创建数据库
    if(sqlite3_open(usr_db_path.c_str(),&usr_db_)!=SQLITE_OK)
    {
        throw runtime_error("用户数据库打开失败："+string(sqlite3_errmsg(usr_db_)));    //抛出异常
    }

    //打开或创建单词数据库
    if(sqlite3_open(dict_db_path.c_str(),&dict_db_)!=SQLITE_OK)
    {
        throw runtime_error("单词数据库打开失败："+string(sqlite3_errmsg(dict_db_)));    //抛出异常
    }
}
DatabaseManager::~DatabaseManager()
{
    //关闭用户数据库
    sqlite3_close(usr_db_); 
    //关闭单词数据库
    sqlite3_close(dict_db_);    
}


/*
    初始化数据库：创建相关的数据表，导入单词表
*/

bool DatabaseManager::initializeDatabase()
{
    //创建用户表和单词表
    return initializeUserDB() && initializeDictDB();    
}

/*
    初始化用户表：创建一个用户表，和历史记录表
*/

bool DatabaseManager::initializeUserDB()
{
    //锁定用户数据库，防止多进程竞态
    lock_guard<mutex> lock(usr_mutex_);

    //准备sql语句：创建用户表和历史记录表
    const char *sql = "create table if not exists usr("       //用户表
                      "name text primary key,"                //用户名（主键）
                      "passwd text,"                           //密码(修改6——————改为text类型，下面判断密码都是text类型)
                      "stage int); "                           //用户状态：0-->离线 1-->在线
                      "create table if not exists history("   //历史记录表
                      "name text,"                            //用户名
                      "word text,"                            //单词
                      "mean text,"                            //单词的含义
                      "time text);";                          //查询的时间
    //执行sql语句
    if(!executeSQL(usr_db_,sql))
    {
        cerr<<"用户状态初始化失败"<<endl;
        return false;
    }
    //重置客户端为离线状态
    sql = "update usr set stage=0;";
    if(!executeSQL(usr_db_,sql))
    {
        cerr<<"用户状态重置失败"<<endl;
        return false;
    }
    //两个表均成功创建
    return true;                
}

bool DatabaseManager::initializeDictDB()
{
    //保护单词表
    lock_guard<mutex> lock(dict_mutex_);
    
    //准备创建单词数据库的sql语句
    const char *sql = "create table if not exists dict(word text,mean text);";
    if(!executeSQL(dict_db_,sql))
    {
        cerr<<"单词表创建失败"<<endl;
        return false;
    }

    //                  准备将单词导入数据库（先判断是否已经导入，防止重复导入）
    
    //检查词典数据库是否为空
    sql = "select count(*) from dict;"; //查询数据库中的记录个数-----------count()是聚合函数
    sqlite3_stmt *stmt;                 //接收预处理的SQL结果
    //用函数sqlite3_prepare_v2()将sql预处理
    //参数1：数据库句柄
    //参数2：要编译的sql语句
    //参数3：-1表示sql是字符串
    //参数4：编译后结果存放位置
    //参数5：接收没有处理的剩余sql语句

    if(sqlite3_prepare_v2(dict_db_,sql,-1,&stmt,NULL)!=SQLITE_OK)
    {
        cerr<<"sql准备失败"<<sqlite3_errmsg(dict_db_)<<endl;
        return false;
    }

    //标志是否需要导入单词库
    bool need_import = false;   

    //执行sql
    if(sqlite3_step(stmt)== SQLITE_ROW)  //成功执行
    {
        if(sqlite3_column_int(stmt,0)==0)//数据为空
        {
            //表示表为空，需要导入数据
            need_import = true;
        }
    }

    //释放stmt空间
    sqlite3_finalize(stmt);

    return need_import?dictToDatabase():true;
}

/*
    将单词文件中的消息导入到数据库中
*/

bool DatabaseManager::dictToDatabase()
{
    //使用文件操作，打开单词表文件
    ifstream file(DICT_PATH);
    if(!file)
    {
        cerr<<"无法打开词典文件"<<DICT_PATH<<endl;
        return false;
    }
    //读取数据
    string line;    
    while(getline(file,line))   
    {
        //跳过空行
        if(line.empty())continue;

        //分割单词和含义
        size_t pos = line.find(' ');        //定位到空格位置
        if(pos == string::npos)     //表示没有该位置，没有空格表示词典条目有误
        {
            cerr<<"无效的词典条目（缺少空格分隔）"<<line<<endl;
            continue;
        }

        //将单词和含义分别存储
        string word = line.substr(0,pos);  
        string mean = line.substr(pos+1);
        cout<<"即将插入："<<word<<"\t"<<mean<<"\t"<<endl;
        //准备sql语句,该单词导入数据库
        const char *sql = "insert into dict values(?,?)"; 
        sqlite3_stmt *stmt = NULL;
        if(sqlite3_prepare_v2(dict_db_,sql,-1,&stmt,NULL)!=SQLITE_OK)
        {
            cerr<<"sql准备失败"<<sqlite3_errmsg(dict_db_)<<endl;
            file.close();
            return false;
        }

        //绑定参数
        sqlite3_bind_text(stmt,1,word.c_str(),-1,SQLITE_STATIC);
        sqlite3_bind_text(stmt,2,mean.c_str(),-1,SQLITE_STATIC);

        //执行插入语句
        if(sqlite3_step(stmt)!=SQLITE_DONE)
        {
            cerr<<"单词导入失败"<<sqlite3_errmsg(dict_db_)<<endl;
            sqlite3_finalize(stmt);
            file.close();
            return false;
        }
        //函数执行至此，单词已经全部导入数据库
        sqlite3_finalize(stmt);
    }
    file.close();
    return true;    //////////修改后添加
}

bool DatabaseManager::executeSQL(sqlite3 *db,const string &sql,char **errmsg)
{
    if(sqlite3_exec(db,sql.c_str(),NULL,NULL,errmsg)!=SQLITE_OK)
    {
        cerr<<"sql执行失败："<<*errmsg<<endl;
        //释放错误信息空间
        sqlite3_free(errmsg);
        return false;
    }
    //表示正常执行了sql语句
    return true;       
}

/*
    注册功能：注册时，将用户输入的账号和密码，放到usr数据表中，如果用户名已经存在，则给出报错信息
    参数1：用户名
    参数2：密码
*/

bool DatabaseManager::registerUser(const string &name,const string &passwd)
{
    //锁定用户数据库，防止多线程竞态
    lock_guard<mutex> lock(usr_mutex_); 

    //准备sql语句:?表示通配符，用于后续绑定工作，0-->默认注册时离线
    const char * sql  = "insert into usr values(?,?,0);";

    //预编译
    sqlite3_stmt * stmt = NULL;
    if(sqlite3_prepare_v2(usr_db_,sql,-1,&stmt,NULL)!=SQLITE_OK)
    {
        cerr<<"sql准备失败"<<sqlite3_errmsg(dict_db_)<<endl;
        return false;
    }

    //预编译成功，绑定参数
    sqlite3_bind_text(stmt,1,name.c_str(),-1,SQLITE_STATIC);
    sqlite3_bind_text(stmt,2,passwd.c_str(),-1,SQLITE_STATIC);
    
    //执行插入操作
    int result = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    //对执行结果进行判断，用户名已存在则创建失败
    if(result == SQLITE_CONSTRAINT)
    {
        cerr<<"该用户名已存在："<<name<<endl;
        //违反了主键唯一性
        return false;          
    }
    //程序执行至此，注册成功
    return result == SQLITE_DONE;
}

bool DatabaseManager::loginUser(const string &name,const string &passwd,bool &is_online)
{
    //锁定用户数据库，防止多线程竞态
    lock_guard<mutex> lock(usr_mutex_); 

    //准备sql语句
    const char *sql = "select stage from usr where name=? and passwd=?;";
    sqlite3_stmt* stmt = NULL;
    if(sqlite3_prepare_v2(usr_db_,sql,-1,&stmt,NULL)!=SQLITE_OK)
    {
        cerr<<"sql准备失败"<<sqlite3_errmsg(usr_db_)<<endl;
        return false;
    }
    //绑定参数
    sqlite3_bind_text(stmt,1,name.c_str(),-1,SQLITE_STATIC);
    sqlite3_bind_text(stmt,2,passwd.c_str(),-1,SQLITE_STATIC);

    int result = sqlite3_step(stmt);
    bool login_success = false;     //修改点：：登录成功标志

    //对执行结果判断
    if(result == SQLITE_ROW)
    {
        //获取用户状态
        is_online = sqlite3_column_int(stmt,0)==1;
        login_success = true;                   //用户存在且密码正确！！！！！！

        //如果不在线就登录
        if(!is_online)
        {
            sqlite3_finalize(stmt);     //先释放空间
            //准备sql语句
            const char *update_sql = "update usr set stage=1 where name=?;";
            if(sqlite3_prepare_v2(usr_db_,update_sql,-1,&stmt,NULL)!=SQLITE_OK)
            {
                cerr<<"sql准备失败："<<sqlite3_errmsg(usr_db_)<<endl;
                return false;
            }
            //绑定
            sqlite3_bind_text(stmt,1,name.c_str(),-1,SQLITE_STATIC);
            result = sqlite3_step(stmt);
        }
    }
    //释放空间
    sqlite3_finalize(stmt);
    return login_success;           //修改返回标志!!!!!!!!!!!!!!!!
}

/*
    用户登录功能
    参数1：用户名
    参数2：登录密码
    参数3：表示是否已经在线，已经在线则防止重复登录
*/

bool DatabaseManager::logoutUser(const string &name)
{
    //锁定用户数据库，防止多线程竞态
    lock_guard<mutex> lock(usr_mutex_);

    //准备sql语句
    const char *sql = "update usr set stage=0 where name=?;";
    //预编译
    sqlite3_stmt * stmt = NULL;
    if(sqlite3_prepare_v2(usr_db_,sql,-1,&stmt,NULL)!=SQLITE_OK)
    {
        cerr<<"sql准备失败"<<endl;
        return false;
    }
    //绑定    
    sqlite3_bind_text(stmt,1,name.c_str(),-1,SQLITE_STATIC);
    //执行更新
    //int result = SQLITE_DONE;         //原代码
    int result = sqlite3_step(stmt);    //修改第三点!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
    sqlite3_finalize(stmt);
    return result == SQLITE_DONE;
}

/*
    功能：查找单词
    参数1：要查找的单词
    参数2：单词的含义
*/
bool DatabaseManager::querryWord(const string &word,string &meaning)
{
    //先使用互斥锁保护数据库
    lock_guard<mutex> lock(dict_mutex_);

    //准备sql语句
    const char *sql = "select mean from dict where word=?;";
    //预编译sql语句
    sqlite3_stmt * stmt = NULL;
    if(sqlite3_prepare_v2(dict_db_,sql,-1,&stmt,NULL)!=SQLITE_OK)
    {
        cerr<<"querryWord prepare SQL failed!!"<<endl;
        return false;
    }
    //绑定通配符
    sqlite3_bind_text(stmt,1,word.c_str(),-1,SQLITE_STATIC);

    //执行查询
    bool found = false;     //标识位
    if(sqlite3_step(stmt) == SQLITE_ROW)
    {
        //获取查询结果
        const unsigned char *result = sqlite3_column_text(stmt,0);
        if(result)
        {
            meaning = reinterpret_cast<const char*>(result);        //强转为字符类型
            found = true;        //已经找到了
        }
    }
    //释放预编译的空间
    sqlite3_finalize(stmt);
    return found;
}

/*
    历史记录函数：将给定的消息插入到历史数据库中
    参数1；用户名
    参数2：单词
    参数3：含义
    参数4：查询时间
*/

bool DatabaseManager::recordHistory(const string &name,const string &word,const string &meaning,const string &time)
{
    //互斥锁
    lock_guard<mutex> lock(usr_mutex_);


    //准备SQL语句
    const char *sql = "insert into history values(?,?,?,?);";
    //预编译SQL
    sqlite3_stmt *stmt = NULL;
    if(sqlite3_prepare_v2(usr_db_,sql,-1,&stmt,NULL)!=SQLITE_OK)
    {
        cerr<<"sql准备失败"<<sqlite3_errmsg(usr_db_)<<endl;
        return false;
    } 
    //绑定消息
    sqlite3_bind_text(stmt,1,name.c_str(),-1,SQLITE_STATIC);
    sqlite3_bind_text(stmt,2,word.c_str(),-1,SQLITE_STATIC);
    sqlite3_bind_text(stmt,3,meaning.c_str(),-1,SQLITE_STATIC);
    sqlite3_bind_text(stmt,4,time.c_str(),-1,SQLITE_STATIC);
    
    //插入
    int result = sqlite3_step(stmt);
    //释放预编译sql的空间
    sqlite3_finalize(stmt);
    return result == SQLITE_DONE;
}

/*
    获取用户查询历史记录
    参数1；用户名
    参数2：历史记录
*/
bool DatabaseManager::getHistory(const string name,string &history)
{
    //互斥
    lock_guard<mutex> lock(usr_mutex_);

    //准备SQL
    const char *sql = "select word,mean,time from history where name=? order by time DESC;";//按时间顺序降序排序

    //预编译sql语句
    sqlite3_stmt * stmt = NULL;
    if(sqlite3_prepare_v2(usr_db_,sql,-1,&stmt,NULL)!=SQLITE_OK)
    {
        cerr<<"getHistory prepare sql failed!!!";
        return false;
    }
    //绑定
    sqlite3_bind_text(stmt,1,name.c_str(),-1,SQLITE_STATIC);

    // 执行
    history.clear();        //防止数据干扰
    int record_count = 0;
    while(sqlite3_step(stmt) == SQLITE_ROW)
    {
        // //获取该消息的每一列
        // const unsigned char * word = sqlite3_column_text(stmt,0);       //获取单词
        // const unsigned char * mean = sqlite3_column_text(stmt,1);       //获取单词含义
        // const unsigned char * time = sqlite3_column_text(stmt,2);       //获取查询的时间
        // ✅ 安全的字段读取
        const char *word_ptr = (const char*)sqlite3_column_text(stmt,0);
        const char *mean_ptr = (const char*)sqlite3_column_text(stmt,1);
        const char *time_ptr = (const char*)sqlite3_column_text(stmt,2);
        //数据组成字符串
        if(word_ptr&&mean_ptr&&time_ptr)
        {
            // history +=string(reinterpret_cast<const char*>(word)+'\t');
            // //history +='\t';
            // history +=string(reinterpret_cast<const char*>(mean)+'\t');
            // //history +='\t';
            // history +=string(reinterpret_cast<const char*>(time)+'\n');
            // //history +='\n';
            // ✅ 处理可能的空指针
            string word = word_ptr ? word_ptr : "[NULL]";
            string mean = mean_ptr ? mean_ptr : "[NULL]";
            string time_str = time_ptr ? time_ptr : "[NULL]";
            
            // ✅ 正确的字符串拼接
            history += word + "\t" + mean + "\t" + time_str + "\n";
            
            // ✅ 调试输出每条记录
            cout << "DEBUG - 历史记录: word='" << word << "', mean='" << mean << "', time='" << time_str << "'" << endl;
        }
    }
    //释放预编译的空间
    sqlite3_finalize(stmt);

    // ✅ 如果没有历史记录，设置默认消息
    if(history.empty()) {
        history = "No history records";
    }
    
    cout << "DEBUG - 最终历史记录:\n" << history << endl;
    return true;
}