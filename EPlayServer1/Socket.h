#pragma once
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string>

class Buffer : public std::string {
public:
	Buffer() : std::string() {}
	Buffer(size_t Size) : std::string() { resize(Size); }
	operator char* () { return (char*)c_str(); }
	operator char* () const { return (char*)c_str(); }
	operator const char* () const { return c_str(); }
};

enum SockAttr {
	SOCK_ISSERVER = 1,	// 是否服务器
	SOCK_ISBLOCK = 2	// 是否阻塞
};

class CSocketParam {
public:
	CSocketParam() {
		bzero(&addr_in, sizeof(addr_in));
		bzero(&addr_un, sizeof(addr_un));
		port = -1;
		attr = 0;
	}
	CSocketParam(const Buffer& ip, short port, int attr) {
		this->ip = ip;
		this->port = port;
		this->attr = attr;
		addr_in.sin_family = AF_INET;
		addr_in.sin_port = htons(port);
		addr_in.sin_addr.s_addr = inet_addr(ip);
	}
	CSocketParam(const Buffer& path, int attr) {
		ip = path;
		addr_un.sun_family = AF_UNIX;
		strcpy(addr_un.sun_path, path);
		this->attr = attr;
	}
	~CSocketParam() {}
	CSocketParam(const CSocketParam& param) {
		ip = param.ip;
		port = param.port;
		attr = param.attr;
		memcpy(&addr_in, &param.addr_in, sizeof(sockaddr_in));
		memcpy(&addr_un, &param.addr_un, sizeof(sockaddr_un));
	}
public:
	CSocketParam& operator= (const CSocketParam& param) {
		if (this != &param) {
			ip = param.ip;
			port = param.port;
			attr = param.attr;
			memcpy(&addr_in, &param.addr_in, sizeof(sockaddr_in));
			memcpy(&addr_un, &param.addr_un, sizeof(sockaddr_un));
		}
		return *this;
	}
	sockaddr* addrin() { return (sockaddr*)&addr_in; }
	sockaddr* addrun() { return (sockaddr*)&addr_un; }
public:
	// 地址
	sockaddr_in addr_in;
	sockaddr_un addr_un;
	// ip
	Buffer ip;
	// 端口
	short port;
	// 是否阻塞
	int attr;	// 参考SockAttr
};

class CSocketBase {
public:
	virtual ~CSocketBase() {
		m_status = 3;
		if (m_socket != -1) {
			int fd = m_socket;
			m_socket = -1;
			close(fd);
		}
	}
public:
	// 初始化服务器
	virtual int Init(const SockAttr& param) = 0;
	// 服务器 accept 客户端 connect
	virtual int Link(CSocketBase** pClient = NULL) = 0;
	// 发送数据
	virtual int Recv(Buffer& data) = 0;
	// 接收数据
	virtual int Send(const Buffer& data) = 0;
	// 关闭套接字
	virtual int Close() = 0;
protected:
	// 套接字描述符，默认是-1
	int m_socket;
	// 状态	0未初始化 1初始化完成 2连接完成 3关闭
	int m_status;
};
