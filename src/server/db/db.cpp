#include "db/db.h"

static string server = "localhost"; //这里MySQL不允许127.0.0.1连接，如果有需要到时候再改
static string user = "root";
static string password = "122016";
static string dbname = "chat";

MySQL::MySQL()
{
    _conn = mysql_init(nullptr);
}

MySQL::~MySQL()
{
    if(_conn != nullptr)
    {
        mysql_close(_conn);
    }
}


bool MySQL::connect()
{
    MYSQL* p = mysql_real_connect(_conn,server.c_str(),user.c_str(),password.c_str(),dbname.c_str(),3306,nullptr,0);
    if(p != nullptr)
    {
        //c和c++代码1默认的编码字符是ASCII，如果不设置，从MySQL上拉下来的中文就是?
        mysql_query(_conn,"set names utf8mb4");
        LOG_INFO << "connect mysql success!";
    }
    else
    {
        LOG_INFO << "conncet mysql fail!";
    }
    return p;
}
bool MySQL::update(string sql)
{
    if(mysql_query(_conn,sql.c_str()))
    {
        LOG_INFO << __FILE__ << ":" << __LINE__ << ":"
        << sql << "更新失败！";
        return false;
    }
    return true;
}

MYSQL_RES* MySQL::query(string sql)
{
    if(mysql_query(_conn,sql.c_str()))
    {
        LOG_INFO << __FILE__ << ":" << __LINE__ << ":"
        << sql << "查询失败";
        return nullptr;
    }
    return mysql_use_result(_conn);
}

MYSQL* MySQL::getconnection()
{
    return _conn;
}