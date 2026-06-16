#pragma once
#include <unistd.h>
#include <sys/epoll.h>
#include <vector>
#include <errno.h>
#include <sys/signal.h>
#include <memory.h>

#define EVENT_SIZE  128

class EPollData
{
public:
	EPollData() { m_data.u64 = 0; }
	EPollData(void* ptr) { m_data.ptr = ptr; }
	explicit EPollData(int fd) { m_data.fd = fd; }
	explicit EPollData(uint32_t u32) { m_data.u32 = u32; }
	explicit EPollData(uint64_t u64) { m_data.u64 = u64; }
	EPollData(const EPollData& data) { m_data.u64 = data.m_data.u64; }
public:
	EPollData& operator=(const EPollData& data) { 
		if (this != &data)
			m_data.u64 = data.m_data.u64;
		return *this; 
	}
	EPollData& operator=(void* data) {
		m_data.ptr = data;
		return *this;
	}
	EPollData& operator=(int data) {
		m_data.fd = data;
		return *this;
	}
	EPollData& operator=(uint32_t data) {
		m_data.u32 = data;
		return *this;
	}
	EPollData& operator=(uint64_t data) {
		m_data.u64 = data;
		return *this;
	}
	operator epoll_data_t() { return m_data; }
	operator epoll_data_t() const { return m_data; }
	operator epoll_data_t* () { return &m_data; }
	operator const epoll_data_t* () const { return &m_data; }
private:
	epoll_data_t m_data;
};

using EPEvents = std::vector<epoll_event>;

class CEpoll
{
public:
	CEpoll() {
		m_epollfd = -1;
	}
	~CEpoll() {
		Close();
	}
	CEpoll(const CEpoll&) = delete;
	CEpoll& operator=(const CEpoll&) = delete;
public:
	operator int() const { return m_epollfd; }
public:
	int Create(unsigned count) {
		if (m_epollfd != -1) return -1;
		m_epollfd = epoll_create(count);
		if (m_epollfd == -1) return -2;
		return 0;
	}
	ssize_t WaitEvents(EPEvents& events, int timeout = 10) {
		if (m_epollfd == -1) return -1;
		EPEvents evs(EVENT_SIZE);
		int ret = epoll_wait(m_epollfd, evs.data(), (int)evs.size(), timeout);
		if (ret == -1) {
			if (errno == EINTR || errno == EAGAIN) {
				return 0;
			}
			return -2;
		}
		if (ret > (int)events.size()) {
			events.resize(ret);
		}
		memcpy(events.data(), evs.data(), ret * sizeof(epoll_event));
		return ret;
	}
	int Add(int fd, const EPollData& data = EPollData((void*)0), uint32_t events = EPOLLIN) {
		if (m_epollfd == -1) return -1;
		epoll_event ev = { events, data };
		int ret = epoll_ctl(m_epollfd, EPOLL_CTL_ADD, fd, &ev);
		if (ret == -1) return -2;
		return 0;
	}
	int Modify(int fd, uint32_t events, const EPollData& data = EPollData((void*)0)) {
		if (m_epollfd == -1) return -1;
		epoll_event ev = { events, data };
		int ret = epoll_ctl(m_epollfd, EPOLL_CTL_MOD, fd, &ev);
		if (ret == -1) return -2;
		return 0;
	}
	int Del(int fd) {
		if (m_epollfd == -1) return -1;
		int ret = epoll_ctl(m_epollfd, EPOLL_CTL_DEL, fd, NULL);
		if (ret == -1) return -2;
		return 0;
	}
	void Close() {
		if (m_epollfd != -1) {
			int fd = m_epollfd;
			m_epollfd = -1;
			close(fd);
		}
	}

private:
	int m_epollfd;
};

