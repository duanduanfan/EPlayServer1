#include "Process.h"
#include "Epoll.h"
#include "Logger.h"

int CreateClientServer(CProcess* proc)
{
    printf("%s(%d):<%s> pid = %d\n", __FILE__, __LINE__, __FUNCTION__, getpid());
    int fd = -1;
    int ret = proc->RecvFD(fd);
    printf("%s(%d):<%s> ret = %d\n", __FILE__, __LINE__, __FUNCTION__, ret);
    printf("%s(%d):<%s> fd = %d\n", __FILE__, __LINE__, __FUNCTION__, fd);
    sleep(1);
    char buf[10] = "";
    lseek(fd, 0, SEEK_SET);
    read(fd, buf, sizeof(buf));
    printf("%s(%d):<%s> buf = %s\n", __FILE__, __LINE__, __FUNCTION__, buf);
    close(fd);
    return 0;
}

int CreateLogServer(CProcess* proc)
{
    //printf("%s(%d):<%s> pid = %d\n", __FILE__, __LINE__, __FUNCTION__, getpid());
    CLoggerServer server;
    int ret = server.Start();
    if (ret != 0) {
        printf("%s(%d):<%s> pid=%d errno=%d msg=%s ret=%d\n",
            __FILE__, __LINE__, __FUNCTION__, getpid(), errno, strerror(errno), ret);
    }
    int fd = 0;
    while(true) {
        ret = proc->RecvFD(fd);
        printf("%s(%d):<%s> fd=%d\n", __FILE__, __LINE__, __FUNCTION__, fd);
        if (fd <= 0) break;
    }
    ret = server.Close();
    printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);
    return 0;
}

int LogTest()
{
    char buffer[] = "hello edoyun！段大哥";
    usleep(100 * 1000);
    TRACEI("here is log %d %c %f %g %s 哈哈 嘻嘻 一道云", 10, 'A', 1.0f, 2.0, buffer);
    DUMPD((void *)buffer, sizeof(buffer));
    LOGE << 100 << " " << "S" << " " << 0.12345f << " " << 1.23456789 << " " << buffer << "你好我是你爸爸";
    return 0;
}

int main()
{
    //CProcess::SwitchDeamon();
    int ret = -1;
    CProcess proclog, procclients;
    printf("%s(%d):<%s> pid = %d\n", __FILE__, __LINE__, __FUNCTION__, getpid());
    proclog.SetEntryFunction(CreateLogServer, &proclog);
    ret = proclog.CreateSubProcess();
    if (ret != 0) {
        printf("%s(%d):<%s> pid = %d\n", __FILE__, __LINE__, __FUNCTION__, getpid());
        return -1;
    }
    LogTest();
    printf("%s(%d):<%s> pid = %d\n", __FILE__, __LINE__, __FUNCTION__, getpid());
    CThread thread(LogTest);
    thread.Start();
    procclients.SetEntryFunction(CreateClientServer, &procclients);
    ret = procclients.CreateSubProcess();
    if (ret != 0) {
        printf("%s(%d):<%s> pid = %d\n", __FILE__, __LINE__, __FUNCTION__, getpid());
        return -2;
    }
    printf("%s(%d):<%s> pid = %d\n", __FILE__, __LINE__, __FUNCTION__, getpid());
    usleep(10 * 1000);
    int fd = open("./text.txt", O_RDWR | O_CREAT | O_APPEND, 0777);
    printf("%s(%d):<%s> fd = %d\n", __FILE__, __LINE__, __FUNCTION__, fd);
    if (fd == -1) {
        return -3;
    }
    printf("%s(%d):<%s> pid = %d\n", __FILE__, __LINE__, __FUNCTION__, getpid());
    ret = procclients.SendFD(fd);
    printf("%s(%d):<%s> ret = %d\n", __FILE__, __LINE__, __FUNCTION__, ret);
    if (ret != 0) {
        printf("errno: %d msg: %s\n", errno, strerror(errno));
    }
    write(fd, "edoyun", 6);
    close(fd);
    proclog.SendFD(-1);
    (void)getchar();
    return 0;
}