#include "chatserver.hpp"
#include "json.hpp"
#include "chatservice.hpp"

#include <functional>
using namespace std;
using namespace placeholders;
using json = nlohmann::json;


ChatServer::ChatServer(EventLoop* loop,const InetAddress& listenAddr,
    const string& nameArg): _loop(loop),_server(loop,listenAddr,nameArg)
    {
        _server.setConnectionCallback(std::bind(&ChatServer::onConnection,this,_1));
        _server.setMessageCallback(std::bind(&ChatServer::onMessage,this,_1,_2,_3));

        _server.setThreadNum(4);
    }

void ChatServer::start()
{
    _server.start();
}

void ChatServer::onConnection(const TcpConnectionPtr& conn)
{
    if(!conn->connected())
    {
        ChatService::instance()->clientCloseException(conn);
        conn->shutdown();
    }
}

void ChatServer::onMessage(const TcpConnectionPtr& conn,Buffer* buffer,Timestamp time)
{
    string buf = buffer->retrieveAllAsString();
    json js = json::parse(buf);
    //insert已经提前插入绑定了登记和注册，找到msgid后，执行msgid相应的回调函数
    auto msgHandler = ChatService::instance()->getHandler(js["msgid"].get<int>());
    //给回调函数加入参数
    msgHandler(conn,js,time);

}

