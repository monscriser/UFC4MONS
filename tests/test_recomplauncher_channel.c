// SPDX-License-Identifier: GPL-2.0-or-later
/* The link of runtime_recomplauncher.c against a launcher played here, with the connection dropped once.
 *   cc -std=c11 -Wall -Wextra -Werror -pthread -Isrc tests/test_recomplauncher_channel.c src/runtime_recomplauncher.c -o t && ./t */
#define _POSIX_C_SOURCE 200809L
#include "runtime_recomplauncher.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
static void line_is(FILE *f,const char *start,const char *also) {
    char line[256];
    assert(fgets(line,sizeof(line),f));
    printf("  %s",line);
    assert(!strncmp(line,start,strlen(start)) && strstr(line,also));
}
int main(void) {
    runtime_recomplauncher_trophy(3,0); /* before the start: nothing, and no crash */
    struct sockaddr_un a={.sun_family=AF_UNIX};
    snprintf(a.sun_path,sizeof(a.sun_path),"/tmp/rl-test-%d",(int)getpid());
    const int server=socket(AF_UNIX,SOCK_STREAM,0);
    assert(!bind(server,(struct sockaddr *)&a,sizeof(a)) && !listen(server,1));
    setenv("RL_SESSION",a.sun_path,1); setenv("UFC4MONS_VERSION","1.0.7",1);
    assert(runtime_recomplauncher_start()==1 && runtime_recomplauncher_start()==0 && !runtime_recomplauncher_quiet());
    runtime_recomplauncher_casual("save_editor");
    runtime_recomplauncher_trophy(1,1);
    runtime_recomplauncher_trophy(0,0); runtime_recomplauncher_trophy(26,0); /* never sent */
    int fd=accept(server,NULL,NULL);
    FILE *f=fdopen(fd,"r+");
    line_is(f,"{\"t\":\"hello\",\"sdk\":1","\"version\":\"1.0.7\"");
    line_is(f,"{\"t\":\"casual\"","save_editor");
    line_is(f,"{\"t\":\"event\",\"name\":\"trophy_01\"","\"earlier\":true}");
    /* a list longer than the reader's buffer, then what matters */
    char *list=malloc(9000); memset(list,'x',8999); memcpy(list,"{\"t\":\"list\"",11); list[8998]='\n'; list[8999]=0;
    assert(write(fd,list,8999)==8999 && write(fd,"{\"t\":\"quiet\"}\n",14)==14); free(list);
    for (int i=0;i<50 && !runtime_recomplauncher_quiet();++i) nanosleep(&(struct timespec){.tv_nsec=100000000},NULL);
    assert(runtime_recomplauncher_quiet());
    fclose(f);
    nanosleep(&(struct timespec){.tv_nsec=400000000},NULL);
    runtime_recomplauncher_save_loaded(); runtime_recomplauncher_trophy(15,0);
    fd=accept(server,NULL,NULL); f=fdopen(fd,"r");
    line_is(f,"{\"t\":\"hello\"","ufc4mons");
    line_is(f,"{\"t\":\"save_loaded\"","frame");
    line_is(f,"{\"t\":\"event\",\"name\":\"trophy_15\"","\"frame\":");
    unlink(a.sun_path);
    puts("recomplauncher channel: OK");
    return 0;
}
