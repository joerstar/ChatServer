# ChatServer
一个基于muduo库开发的集群聊天服务器，可用NGINX的负载均衡和Redis的消息队列

直接运行./autobuild.sh可直接生成编译脚本

此项目需要NGINX的负载均衡的相关配置，和Redis的环境安装
项目基于muduo网络库，one thread one per
