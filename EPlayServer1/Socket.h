#pragma once
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string>
#include <fcntl.h>

class Buffer : public std::string {
public:
	Buffer() : std::string() {}
	Buffer(size_t Size) : std::string() { resize(Size); }
	Buffer(const std::string& str) : std::string(str) {}
	Buffer(const char* str) : std::string(str) {}
	Buffer(const char* str, size_t length) : std::string() {
		resize(length);
		memcpy((char*)c_str(), str, length);
	}
	Buffer(const char* begin, const char* end) : std::string() {
		long int len = end - begin;
		if (len > 0) {
			resize(len);
			memcpy((char*)c_str(), begin, len);
		}
	}
	operator char* () { return (char*)c_str(); }
	operator char* () const { return (char*)c_str(); }
	operator const char* () const { return c_str(); }
};

enum SockAttr {
	SOCK_ISSERVER = 1,	// 是否服务器
	SOCK_ISNONBLOCK = 2,	// 是否阻塞
	SOCK_ISUDP = 4,	// 是否为UDP
	SOCK_ISIP = 8 // 是否为ip协议 1表示ip协议 0表示本地套接字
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
	CSocketParam(const sockaddr_in* addrin, int attr) {
		this->ip = ip;
		this->port = port;
		this->attr = attr;
		memcpy(&addr_in, addrin, sizeof(sockaddr_in));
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
	CSocketBase() {
		m_socket = -1;
		m_status = 0;
	}
	virtual ~CSocketBase() { Close(); }
public:
	// 初始化服务器
	virtual int Init(const CSocketParam& param) = 0;
	// 服务器 accept 客户端 connect
	virtual int Link(CSocketBase** pClient = NULL) = 0;
	// 发送数据
	virtual int Recv(Buffer& data) = 0;
	// 接收数据
	virtual int Send(const Buffer& data) = 0;
	// 关闭套接字
	virtual int Close() {
		m_status = 3;
		if (m_socket != -1) {
			if ((m_param.attr & SOCK_ISSERVER) && !(m_param.attr & SOCK_ISIP))
				unlink(m_param.ip);
			int fd = m_socket;
			m_socket = -1;
			close(fd);
		}
		return 0;
	}
	virtual operator int() { return m_socket; }
	virtual operator int() const { return m_socket; }
	virtual operator sockaddr_in* () { return &m_param.addr_in; }
	virtual operator const sockaddr_in* () const { return &m_param.addr_in; }
protected:
	// 套接字描述符，默认是-1
	int m_socket;
	// 状态	0未初始化 1初始化完成 2连接完成 3关闭
	int m_status;
	CSocketParam m_param;
};

class CSocket : public CSocketBase {
public:
	CSocket(): CSocketBase() {}
	CSocket(int fd) {
		m_socket = fd;
	}
	~CSocket() override { Close(); }
public:
	// 初始化服务器
	virtual int Init(const CSocketParam& param) {
		// 判断是否初始化
		if (m_status != 0) {
			return -1;
		}
		m_param = param;
		int type = (m_param.attr & SOCK_ISUDP) ? SOCK_DGRAM : SOCK_STREAM;

		if (m_socket == -1) {
			if(m_param.attr & SOCK_ISIP)
				m_socket = socket(PF_INET, type, 0);
			else 
				m_socket = socket(PF_LOCAL, type, 0);
		}
		else m_status = 2;

		if(m_socket == -1) {
			return -2;
		}

		int ret = 0;
		if (m_param.attr & SOCK_ISSERVER) {
			if (m_param.attr & SOCK_ISIP)
				ret = bind(m_socket, m_param.addrin(), sizeof(sockaddr_in));
			else 
				ret = bind(m_socket, m_param.addrun(), sizeof(sockaddr_un));

			if (ret == -1) 
				return -3;
			ret = listen(m_socket, 32);
			if (ret == -1)
				return -4;
		}

		if (m_param.attr & SOCK_ISNONBLOCK) {
			int option = fcntl(m_socket, F_GETFL);
			if (option == -1) 
				return -5;
			ret = fcntl(m_socket, F_SETFL, option | O_NONBLOCK);
			if (ret == -1)
				return -6;
		}

		if(m_status == 0)
			m_status = 1;
		return 0;
	}
	// 服务器 accept 客户端 connect
	virtual int Link(CSocketBase** pClient = NULL) {
		if (m_socket <= 0 || m_status == -1) {
			return -1;
		}
		int ret = -1;
		if (m_param.attr & SOCK_ISSERVER) {
			if (pClient == NULL)
				return -2;
			CSocketParam param;
			int fd = -1;
			socklen_t len = 0;
			if (m_param.attr & SOCK_ISIP) {
				param.attr |= SOCK_ISIP;
				len = sizeof(param.addrin());
				fd = accept(m_socket, param.addrin(), &len);
			}
			else {
				len = sizeof(param.addrun());
				fd = accept(m_socket, param.addrun(), &len);
			}
			if (fd == -1)
				return -3;
			*pClient = new CSocket(fd);
			if (*pClient == NULL)
				return -4;
			ret = (*pClient)->Init(param);
			if (ret != 0) {
				delete (*pClient);
				*pClient = NULL;
				return -5;
			}
		}
		else {
			if (m_param.attr & SOCK_ISIP)
				ret = connect(m_socket, m_param.addrin(), sizeof(sockaddr_in));
			else 
				ret = connect(m_socket, m_param.addrun(), sizeof(sockaddr_un));

			if (ret != 0)
				return -6;
		}
		m_status = 2;
		return 0;
	}
	// 发送数据
	virtual int Recv(Buffer& data) {
		if (m_status < 2 || m_socket == -1)
			return -1;

		ssize_t len = read(m_socket, data, data.size());
		if (len > 0) {
			data.resize(len);
			return (int)len;	// 收到数据
		}
		if (len < 0) {
			if (errno == EINTR || errno == EAGAIN) {
				data.clear();
				return 0;	// 没有数据接收
			}
			return -2;	// 接收错误
		}
		return -3;	// 套接字关闭
	}
	// 接收数据
	virtual int Send(const Buffer& data) {
		if (m_status < 2 || m_socket == -1)
			return -1;

		ssize_t index = 0;
		while (index < (ssize_t)data.size()) {
			//printf("%s(%d):[%s] client=%d\n", __FILE__, __LINE__, __FUNCTION__, (int)m_socket);
			ssize_t len = write(m_socket, (char*)data + index, data.size() - index);
			//printf("%s(%d):[%s]len=%d client=%d\n", __FILE__, __LINE__, __FUNCTION__, (int)len, (int)m_socket);
			if (len == 0) return -2;
			if (len < 0) return -3;
			index += len;
		}

		return 0;
	}
	// 关闭套接字
	virtual int Close() {
		return CSocketBase::Close();
	}
};
