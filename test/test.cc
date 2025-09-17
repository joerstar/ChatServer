#include "json.hpp"
using json = nlohmann::json;

#include <iostream>
#include <vector>
#include <map>
using namespace std;

void func()
{
    json js;
    js["msg"] = 2;
    js["giao"] = "dsahi isa";
    js["to"] = "li li";
    js["msg"] = "hello json";

    js["array"] = {1,2,3,4,5};

    cout << js << endl;
}

string func1()
{
    json js;

    vector<int> v;
    v.push_back(1);
    v.push_back(55);
    v.push_back(100);

    js["list"] = v;

    map<int,string> m;
    m.insert({1,"黄山"});
    m.insert({2,"泰山"});

    js["path"] = m;

    string sendBuffer = js.dump();
    return sendBuffer;
}

int main()
{
    string recvBuf = func1();

    json jsbuf = json::parse(recvBuf);
    cout << jsbuf["list"] << endl;
    cout << jsbuf["path"] << endl;

    return 0;
}
