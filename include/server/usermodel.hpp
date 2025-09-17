#pragma once
#include "user.hpp"
#include "db/db.h"

class UserModel
{
public:
    bool insert(User& user);

    User query(int id);

    bool updateState(User& user);

    //重置用户的状态信息
    void resetState();
};