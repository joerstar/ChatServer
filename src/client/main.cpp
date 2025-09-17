#include "json.hpp"
#include <iostream>
#include <thread>
#include <string>
#include <vector>
#include <chrono>
#include <ctime>
#include <assert.h>
using namespace std;
using json = nlohmann::json;

#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "group.hpp"
#include "user.hpp"
#include "public.hpp"

//记录当前系统登录的用户信息
User g_currentUser;
//记录当前登录用户的好友列表信息
vector<User> g_currentUserFriendList;
//记录当前登录用户的群组的列表信息
vector<Group> g_currentUserGroupList;
//显示当前登录成功用户的基本信息
void showCurrentUserData();

//控制聊天页面程序
bool isMainMenuRunning = false;

//接收线程
void readTaskHandler(int clientId);
//获取系统时间
std::string getCurrentTime();
//主聊天页面
void mainMenu(int clientfd);

int main(int argc,char** argv)
{
    if(argc < 3)
    {
        cerr << "command invalud example: ./ChatClinet 127.0.0.1 6000" << endl;
        exit(-1);
    }

    char *ip = argv[1];
    uint16_t port = atoi(argv[2]);

    int clientfd = socket(AF_INET,SOCK_STREAM,0);
    assert(clientfd != -1);

    sockaddr_in server;
    memset(&server,0,sizeof(sockaddr_in));

    server.sin_family = AF_INET;
    server.sin_port = htons(port);
    server.sin_addr.s_addr = htonl(INADDR_ANY);

    if(-1 == connect(clientfd,(sockaddr*)&server,sizeof(sockaddr_in)))
    {
        cerr << "connect server error" << endl;
        close(clientfd);
        exit(-1);
    }


    for(;;)
    {
        cout << "==================" << endl;
        cout << "1.login" << endl;
        cout << "2.register" << endl;
        cout << "3.quit" << endl;
        cout << "==================" << endl;
        cout << "choice:";
        int choice = 0;
        cin >> choice;
        cin.get();  //读掉缓冲区残留的回车

        switch(choice)
        {
            case 1:
            {
                int id;
                char pwd[50] = {0};
                cout << "userid";
                cin >> id;
                cin.get();
                cout << "password";
                cin.getline(pwd,50);

                json js;
                js["msgid"] = LOGIN_MSG;
                js["id"] = id;
                js["password"] = pwd;
                std::string request = js.dump();
                int len = send(clientfd,request.c_str(),strlen(request.c_str()) + 1,0);
                if(-1 == len)
                {
                    cerr << "send login msg error" << request << endl;
                }
                else
                {
                    char buffer[1024] = {0};
                    len = recv(clientfd,buffer,1024,0);
                    if(-1 == len)
                    {
                        cerr << "recv login response error" << endl;
                    }
                    else
                    {
                        json responsejs;
                        responsejs = json::parse(buffer);
                        if(0 != responsejs["errno"].get<int>())
                        {
                            cerr << "login error" << endl;
                        }
                        else
                        {

                            isMainMenuRunning = true;
                            g_currentUser.setId(responsejs["id"]);
                            g_currentUser.setName(responsejs["name"]);

                            if(responsejs.contains("friends"))
                            {
                                vector<std::string> vec = responsejs["friends"];
                                for(std::string& str:vec)
                                {
                                    json js = json::parse(str);
                                    User user;
                                    user.setId(js["id"]);
                                    user.setName(js["name"]);
                                    user.setState(js["state"]);
                                    g_currentUserFriendList.push_back(user);
                                }
                            }

                            if(responsejs.contains("groups"))
                            {
                                vector<std::string> vec1 = responsejs["groups"];
                                for(std::string& groupstr : vec1)
                                {
                                    json grpjs = json::parse(groupstr);
                                    Group group;
                                    group.setId(grpjs["groupid"].get<int>());
                                    group.setDesc(grpjs["groupdesc"]);
                                    group.setName(grpjs["groupname"]);

                                    vector<std::string> vec2 = grpjs["users"];
                                    for(std::string& userstr : vec2)
                                    {
                                        GroupUser user;
                                        json js = json::parse(userstr);
                                        user.setId(js["id"].get<int>());
                                        user.setName(js["name"]);
                                        user.setRole(js["role"]);
                                        user.setState(js["state"]);
                                        group.getUsers().push_back(user);
                                    }

                                    g_currentUserGroupList.push_back(group);
                                }
                            }


                            showCurrentUserData();

                            if(responsejs.contains("offlinemsg"))
                            {
                                vector<std::string> vec = responsejs["offlinemsg"];
                                for(std::string& str:vec)
                                {
                                    json js = json::parse(str);
                                    int msgtype = js["msgid"].get<int>();
                                    cout << js["time"].get<std::string>() << js["id"].get<int>() << js["name"].get<std::string>() << "said:" << js["msg"].get<std::string>() << endl;
                                    if(ONE_CHAT_MSG == msgtype)
                                    {
                                        cout << js["time"].get<std::string>() << ":" << js["id"].get<int>()  << ":" << js["name"].get<std::string>()<< " : " << "said:" << js["msg"].get<std::string>() << endl;
                                    }
                                    else if(GROUP_CHAT_MSG == msgtype)
                                    {
                                        cout << "群消息" << js["groupid"] << ":" <<js["time"].get<std::string>() << ":" << js["id"].get<int>() << ":" << js["name"].get<std::string>()<< " : " << "said:" << js["msg"].get<std::string>() << endl;
                                    }
                                }
                            }

                            //登录成功后，启动接收线程接收数据
                            static int readthreadnumber = 0;
                            if(readthreadnumber == 0)
                            {
                                std::thread readTask(readTaskHandler,clientfd);
                                readTask.detach();
                                readthreadnumber++;
                            }
                            
                            //进入聊天主菜单页面
                            isMainMenuRunning = true;
                            mainMenu(clientfd);
                        }
                    }
                }
            }
            break;
            case 2:
            {
                char name[50] = {0};
                char pwd[50] = {0};
                cout << "username";
                cin.getline(name,50);
                cout << "userpassword";
                cin.getline(pwd,50);

                json js;
                js["msgid"] = REG_MSG;
                js["name"] = name;
                js["password"] = pwd;
                std::string request = js.dump();

                int len = send(clientfd,request.c_str(),strlen(request.c_str())+1,0);
                if(len == -1)
                {
                    cerr << "send reg msg error" << request << endl;
                }
                else
                {
                    char buffer[1024] = {0};
                    len = recv(clientfd,buffer,1024,0);
                    if(-1 == len)
                    {
                        cerr << "recv reg msg error" << endl;
                    }
                    else
                    {
                        json reponsejs = json::parse(buffer);
                        if(0 != reponsejs["errno"].get<int>())
                        {
                            cerr << name << "is already exist , register error" << endl;
                        }
                        else
                        {
                            cout << name << "register success , userid" << reponsejs["id"] << endl;
                        }
                    }
                }
            }
            break;
            case 3:
            {
                close(clientfd);
                exit(0);
            }
            default:
            {
                cerr << "invalid input" << endl;
                break;
            }
        }
    }

    return 0;

}

void readTaskHandler(int clientfd)
{
    while(isMainMenuRunning)
    {
        char buffer[1024] = {0};
        int len = recv(clientfd,buffer,1024,0);
        if(-1 == len || 0 == len)
        {
            close(clientfd);
            exit(-1);
        }

        json js = json::parse(buffer);
        int msgtype = js["msgid"].get<int>();
        if(ONE_CHAT_MSG == msgtype)
        {
            cout << js["time"].get<std::string>() << ":" << js["id"].get<int>()  << ":" << js["name"].get<std::string>() <<" : " << "said:" << js["msg"].get<std::string>() << endl;
            continue;
        }
        else if(GROUP_CHAT_MSG == msgtype)
        {
            cout << "群消息" << js["groupid"] << ":" <<js["time"].get<std::string>() << ":" << js["id"].get<int>() << ":" << js["name"].get<std::string>() << " : "<< "said:" << js["msg"].get<std::string>() << endl;
            continue;
        }
    }
}


void showCurrentUserData()
{
    cout << "id:" <<g_currentUser.getId() << " : " << "Username:" << g_currentUser.getName()  << " : "<< "State:" << g_currentUser.getState() << endl;
}


void help(int fd = 0,std::string str = "");
void chat(int,std::string);
void addfriend(int,std::string);
void creategroup(int,string);
void addgroup(int,string);
void groupchat(int,string);
void quit(int,string);

unordered_map<string,string> commandMap = 
{
    {"help","显示所有支持命令，格式help"},
    {"chat","一对一聊天，格式 chat:friendid:message"},
    {"addfriend","添加好友,格式addfriend:friendid"},
    {"creategroup","创建群组，格式creategroup:groupname:groupdesc"},
    {"addgroup","加入群组,格式addgroup:groupid"},
    {"groupchat","群聊,格式groupchat:grouoid:message"},
    {"quit","注销,格式quit"}
};

unordered_map<string,function<void(int,string)>> commandHandlerMap = 
{
    {"help",help},
    {"chat",chat},
    {"addfriend",addfriend},
    {"creategroup",creategroup},
    {"addgroup",addgroup},
    {"groupchat",groupchat},
    {"quit",quit}
};

void mainMenu(int clientfd)
{
    help();

    char buffer[1024] = {0};
    while(isMainMenuRunning)
    {
        cin.getline(buffer,1024);
        string commandbuf(buffer);
        string command; //存储命令
        int idx = commandbuf.find(":");
        if(-1 == idx)
        {
            command = commandbuf;
        }
        else
        {
            command = commandbuf.substr(0,idx);
        }
        auto it = commandHandlerMap.find(command);
        if(it == commandHandlerMap.end())
        {
            cerr << "invalid input command" << endl;
            continue;
        }

        //调用相应的命令的事件处理回调，mainMenu对修改封闭，添加新功能不需要修改函数
        it->second(clientfd,commandbuf.substr(idx+1,commandbuf.size() - idx));
    }
}


void help(int,string)
{
    cout << "show command list" << endl;
    for(auto &p : commandMap)
    {
        cout << p.first << ":" << p.second << endl;
    }
    cout << endl;
}


void addfriend(int clientfd,string str)
{
    int friendid = atoi(str.c_str());
    json js;
    js["msgid"] = ADD_FRIEND_MSG;
    js["id"] = g_currentUser.getId();
    js["friendid"] = friendid;
    string buffer = js.dump();

    int len = send(clientfd,buffer.c_str(),strlen(buffer.c_str()) + 1,0);
    if(-1 == len)
    {
        cerr << "send addfriend msg err ->" << buffer << endl;
    }
}

void chat(int clientfd,string str)
{
    int idx = str.find(":");
    if(-1 == idx)
    {
        cerr << "char command invalid " << endl;
        return;
    }

    int friendid = atoi(str.substr(0,idx).c_str());
    string message = str.substr(idx+1,str.size() - idx);

    json js;
    js["msgid"] = ONE_CHAT_MSG;
    js["id"] = g_currentUser.getId();
    js["name"] = g_currentUser.getName();
    js["toid"] = friendid;
    js["msg"] = message;
    js["time"] = getCurrentTime();
    string buffer = js.dump();

    int len = send(clientfd,buffer.c_str(),strlen(buffer.c_str()) + 1,0);
    if(-1 == len)
    {
        cerr << "send chat msg error" << endl;
    }

}

void creategroup(int clientfd,string str)
{
    int idx = str.find(":");
    if(-1 == idx)
    {
        cerr << "creategroup command invalid " << endl;
        return;
    }

    string groupname = str.substr(0,idx);
    string groupdesc = str.substr(idx+1,str.size() - idx);
    json js;
    js["msgid"] = CREATE_GROUP_MSG;
    js["id"] = g_currentUser.getId();
    js["groupname"] = groupname;
    js["groupdesc"] = groupdesc;
    string buffer = js.dump();

    int len = send(clientfd,buffer.c_str(),strlen(buffer.c_str()) + 1,0);
    if(-1 == len)
    {
        cerr << "send create group error" << endl;
    }
}


void addgroup(int clientfd,string str)
{

    int groupid = atoi(str.c_str());
    json js;
    js["msgid"] = ADD_GROUP_MSG;
    js["id"] = g_currentUser.getId();
    js["groupid"] = groupid;
    string buffer = js.dump();

    int len = send(clientfd,buffer.c_str(),strlen(buffer.c_str()) + 1,0);
    if(-1 == len)
    {
        cerr << "send addgroup invalid" << endl;
    }
}
void groupchat(int clientfd,string str)
{
    int idx = str.find(":");
    if(-1 == idx)
    {
        cerr << "groupchat command invalid " << endl;
        return;
    }

    int groupid = atoi(str.substr(0,idx).c_str());
    string message = str.substr(idx+1,str.size() - idx);

    json js;
    js["msgid"] = GROUP_CHAT_MSG;
    js["id"] = g_currentUser.getId();
    js["name"] = g_currentUser.getName();
    js["groupid"] = groupid;
    js["msg"] = message;
    js["time"] = getCurrentTime();
    string buffer = js.dump();

    int len = send(clientfd,buffer.c_str(),strlen(buffer.c_str()) + 1,0);
    if(-1 == len)
    {
        cerr << "send groupchat msg error" << endl;
    }

}

void quit(int clientfd,string str)
{
    json js;
    js["msgid"] = LOGINOUT_MSG;
    js["id"] = g_currentUser.getId();
    string buffer = js.dump();

    int len = send(clientfd,buffer.c_str(),strlen(buffer.c_str()) + 1,0);
    if(-1 == len)
    {
        cerr << "send loginout invalid" << endl;
    }

    else
    {
        isMainMenuRunning = false;
    }

}


string getCurrentTime()
{
    auto now = std::chrono::system_clock::now();
    std::time_t time_now = std::chrono::system_clock::to_time_t(now);
    char time_str[100];
    std::strftime(time_str,sizeof(time_str),"%c",std::localtime(&time_now));
    return std::string(time_str);
}
