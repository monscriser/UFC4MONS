// SPDX-License-Identifier: GPL-2.0-or-later
/* Tells RecompLauncher what the player earns ("Recomp Achievements"): our own code, written from its public
 * description (docs/SPEC.md of elripalda/RecompAchievements, version 1), JSON lines over a local pipe named by
 * RL_SESSION. Started any other way there is no RL_SESSION and nothing here runs. Nothing goes over the network.
 * The events are the game's trophies: trophy_01 .. trophy_25 (packaging/recomplauncher/achievements.json). */
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include "runtime_recomplauncher.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
typedef HANDLE Pipe;
#define NO_PIPE INVALID_HANDLE_VALUE
#else
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
typedef int Pipe;
#define NO_PIPE (-1)
#endif

enum { LINES=64, LINE=192 };
static struct {
    pthread_mutex_t lock;
    char line[LINES][LINE]; /* what waits to be sent, oldest at `first` */
    unsigned first,count;
    char session[160];
    struct timespec start;
} rl={.lock=PTHREAD_MUTEX_INITIALIZER};
static _Atomic int rl_on,rl_quiet;

static uint64_t elapsed_ms(void) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC,&now);
    return (uint64_t)((int64_t)(now.tv_sec-rl.start.tv_sec)*1000+(now.tv_nsec-rl.start.tv_nsec)/1000000);
}
static unsigned long long frame(void) { return elapsed_ms()*60/1000; }

/* One end of the pipe that never waits: only this file's thread uses it. */
static Pipe pipe_open(void) {
#ifdef _WIN32
    return CreateFileA(rl.session,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL);
#else
    struct sockaddr_un a={.sun_family=AF_UNIX};
    if (strlen(rl.session)>=sizeof(a.sun_path)) return NO_PIPE;
    strcpy(a.sun_path,rl.session);
    const int fd=socket(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0);
    if (fd<0) return NO_PIPE;
    if (connect(fd,(const struct sockaddr *)&a,sizeof(a))) { close(fd); return NO_PIPE; }
    fcntl(fd,F_SETFL,O_NONBLOCK);
    return fd;
#endif
}
static void pipe_close(Pipe p) {
#ifdef _WIN32
    CloseHandle(p);
#else
    close(p);
#endif
}
/* Bytes written (0: try later), -1 when the other end is gone. */
static int pipe_write(Pipe p,const char *data,size_t size) {
#ifdef _WIN32
    DWORD done=0;
    return WriteFile(p,data,(DWORD)size,&done,NULL) ? (int)done : -1;
#else
    const ssize_t n=send(p,data,size,MSG_NOSIGNAL);
    return n>=0 ? (int)n : errno==EAGAIN || errno==EINTR ? 0 : -1;
#endif
}
static int pipe_read(Pipe p,char *data,size_t size) {
#ifdef _WIN32
    DWORD ready=0,done=0; /* a read that waits would hold the writes of the same handle */
    if (!PeekNamedPipe(p,NULL,0,NULL,&ready,NULL)) return -1;
    if (!ready) return 0;
    return ReadFile(p,data,ready<size ? ready : (DWORD)size,&done,NULL) ? (int)done : -1;
#else
    const ssize_t n=recv(p,data,size,0);
    return n>0 ? (int)n : n==0 ? -1 : errno==EAGAIN || errno==EINTR ? 0 : -1;
#endif
}
static int send_line(Pipe p,const char *text) {
    for (size_t at=0,size=strlen(text);at<size;) {
        const int n=pipe_write(p,text+at,size-at);
        if (n<0) return -1;
        at+=(size_t)n;
        if (!n) nanosleep(&(struct timespec){.tv_nsec=20000000},NULL);
    }
    return 0;
}

static void *worker(void *unused) {
    (void)unused;
    Pipe p=NO_PIPE;
    char in[1024]; size_t have=0;
    for (;;) {
        if (p==NO_PIPE) {
            p=pipe_open();
            if (p==NO_PIPE) { nanosleep(&(struct timespec){.tv_sec=2},NULL); continue; }
            char hello[LINE];
            const char *version=getenv("UFC4MONS_VERSION");
            snprintf(hello,sizeof(hello),"{\"t\":\"hello\",\"sdk\":1,\"console\":\"\",\"memory\":false,\"game\":\"ufc4mons\",\"version\":\"%.40s\"}\n",
                     version ? version : "0");
            have=0;
            if (send_line(p,hello)) { pipe_close(p); p=NO_PIPE; continue; }
            printf("RecompLauncher: connected\n");
        }
        int lost=0;
        for (;;) {
            char line[LINE];
            pthread_mutex_lock(&rl.lock);
            const int any=rl.count!=0;
            if (any) memcpy(line,rl.line[rl.first],LINE);
            pthread_mutex_unlock(&rl.lock);
            if (!any) break;
            if (send_line(p,line)) { lost=1; break; } /* stays first: goes again whole */
            pthread_mutex_lock(&rl.lock);
            rl.first=(rl.first+1)%LINES; --rl.count;
            pthread_mutex_unlock(&rl.lock);
        }
        const int n=lost ? -1 : pipe_read(p,in+have,sizeof(in)-1-have);
        if (n<0) { pipe_close(p); p=NO_PIPE; continue; }
        have+=(size_t)n; in[have]=0;
        /* "quiet" is all it says that matters here: its own notice shows instead of ours. */
        for (char *end;(end=strchr(in,'\n'));) {
            *end=0;
            if (strlen(in)<64 && strstr(in,"\"quiet\"")) atomic_store(&rl_quiet,1);
            have-=(size_t)(end+1-in);
            memmove(in,end+1,have+1);
        }
        if (have==sizeof(in)-1) have=0; /* the middle of a long line (the list) */
        nanosleep(&(struct timespec){.tv_nsec=100000000},NULL);
    }
    return NULL;
}

int runtime_recomplauncher_start(void) {
    static pthread_mutex_t once=PTHREAD_MUTEX_INITIALIZER;
    static int asked;
    pthread_mutex_lock(&once);
    const int first=!asked;
    asked=1;
    if (first) {
        const char *session=getenv("RL_SESSION");
        pthread_t thread;
        if (session && *session && strlen(session)<sizeof(rl.session)) {
            strcpy(rl.session,session);
            clock_gettime(CLOCK_MONOTONIC,&rl.start);
            if (!pthread_create(&thread,NULL,worker,NULL)) { pthread_detach(thread); atomic_store(&rl_on,1); }
        }
    }
    pthread_mutex_unlock(&once);
    return first && atomic_load(&rl_on);
}
int runtime_recomplauncher_quiet(void) { return atomic_load(&rl_quiet); }

static void put(const char *line) {
    pthread_mutex_lock(&rl.lock);
    if (rl.count<LINES) snprintf(rl.line[(rl.first+rl.count++)%LINES],LINE,"%s",line);
    pthread_mutex_unlock(&rl.lock);
}
void runtime_recomplauncher_trophy(int id,int earlier) {
    /* The platinum is RecompLauncher's own "Mastered"; 26 and 27 need EA's servers and come here with others. */
    if (!atomic_load(&rl_on) || id<1 || id>25) return;
    char line[LINE];
    snprintf(line,sizeof(line),"{\"t\":\"event\",\"name\":\"trophy_%02d\",\"frame\":%llu%s}\n",id,frame(),earlier ? ",\"earlier\":true" : "");
    put(line);
}
void runtime_recomplauncher_save_loaded(void) {
    if (!atomic_load(&rl_on)) return;
    char line[LINE];
    snprintf(line,sizeof(line),"{\"t\":\"save_loaded\",\"frame\":%llu}\n",frame());
    put(line);
}
void runtime_recomplauncher_casual(const char *reason) {
    if (!atomic_load(&rl_on)) return;
    char line[LINE];
    snprintf(line,sizeof(line),"{\"t\":\"casual\",\"reason\":\"%.40s\"}\n",reason);
    put(line);
}
