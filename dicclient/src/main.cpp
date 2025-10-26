#include"client.hpp"
#include<myhead.h>
using namespace std;
int main(int argc,const char *argv[])
{
    //判断是否传入3个参数
    if(argc<3)
    {
        cout<<"请输入ip地址和端口号"<<endl;
        return -1;
    }
    
    try
    {
        //atoi函数将字符串转换为整型端口号
        DictClient client(argv[1],atoi(argv[2]));
        client.run();
    }
    catch(const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return -1;
    }
    
    return 0;
}