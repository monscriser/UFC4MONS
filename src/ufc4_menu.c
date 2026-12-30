/* UFC4MONS in the game's own menus (scripts/ufc4_ui, a Lua file the game loads by itself).
 * Included by runtime_file.c. Two things are served to the game here:
 * - the Lua files, under the names the game looks for on its disc and does not find;
 * - .../features/ufc4mons/call/<number>_<request>.json: does the request (next-<option>, arrows-<flags of
 *   runtime_pad_menu_arrows>, career (state, with the save read again), trophies, tag-<name> (ufc4_tag.c), quit, restart, or only state) once for each number and answers with the options, in JSON.
 * An option of the launcher is written to the launcher's own file (UFC4_CONFIG, key=value, the last
 * line counts) and applies at the next start, or at once when the runtime reads it at each use.
 * UFC4_UI_DIR: the folder of the Lua files; without it the menus are the game's.
 * UFC4_UI_TRACE=1: the times of the fighter selection go to the log. UFC4_SELECT_DELAY: frames the
 * selection waits before it asks for a fighter (default 4; the game: 15, half a second). */
#include "ufc4_trophies.h"
static struct Ufc4MenuOption { const char *name,*key,*env; int missing,value,started; } ufc4_menu_options[]={
    {"shadows","shadows","UFC4_SHADOWS",1,-1,-1}, {"crowd","crowd","UFC4_CROWD",1,-1,-1},
    {"bloom","bloom","UFC4_BLOOM",1,-1,-1}, {"blur","motion_blur","UFC4_MOTION_BLUR",1,-1,-1},
    {"grain","film_grain","UFC4_FILM_GRAIN",1,-1,-1}, {"vignette","vignette","UFC4_VIGNETTE",1,-1,-1},
    {"screen","fullscreen","BB_FULLSCREEN",0,-1,-1},
    {"xbox","xbox_buttons","UFC4_BUTTONS",0,-1,-1}, {"dlc","dlc_unlock","UFC4_ROSTER_UNLOCK",0,-1,-1},
    {"rumble","vibration","BB_VIBRATION",1,-1,-1}, {"mouse","mouse_sticks","UFC4_MOUSE_STICKS",0,-1,-1},
    {"sound","trophy_sound","UFC4_TROPHY_SOUND",1,-1,-1}, {"skip","skip_intro","UFC4_SKIP_INTRO",0,-1,-1},
    {"entrance","skip_entrance","UFC4_SKIP_ENTRANCE",0,-1,-1},
};
/* The last UFC4_MENU_LIVE apply at once: read at each use (skip, the opening video, has its next use at the next start). */
enum { UFC4_MENU_OPTIONS=sizeof(ufc4_menu_options)/sizeof(ufc4_menu_options[0]), UFC4_MENU_EFFECTS=6, UFC4_MENU_LIVE=5 };
/* Done by the launcher while the game is closed (RunMenuTasks), from the file user/on_restart: the career's save is
 * in use here. evo and money are written only when they differ from the save's. */
static int ufc4_menu_undo;
static int ufc4_menu_output=-1,ufc4_menu_lang=-1,ufc4_menu_started_output,ufc4_menu_started_lang;
static int ufc4_menu_scene,ufc4_menu_started_scene; /* scene_1080p of the launcher: 0 900p, 1 1080p, 2 1440p, 3 4K, 4 720p, 5 540p */
static void ufc4_menu_load(void) {
    if (ufc4_menu_output>=0) return;
    for (int i=0;i<UFC4_MENU_OPTIONS;++i) {
        struct Ufc4MenuOption *o=&ufc4_menu_options[i];
        const char *v=getenv(o->env);
        o->started=o->value=!v || !*v ? o->missing : !strcmp(v,"xbox") || atoi(v)!=0;
    }
    const char *neo=getenv("BB_NEO"),*scene=getenv("UFC4_SCENE_HEIGHT");
    ufc4_menu_started_scene=ufc4_menu_scene=!neo || atoi(neo)!=1 ? 0 : !scene ? 1 :
        atoi(scene)==2160 ? 3 : atoi(scene)==1440 ? 2 : atoi(scene)==720 ? 4 : atoi(scene)==540 ? 5 : 1;
    const char *h=getenv("BB_INTERNAL_HEIGHT"),*l=getenv("BB_LANGUAGE");
    ufc4_menu_started_output=ufc4_menu_output=h && atoi(h)==720 ? 720 : 1080;
    const int n=l ? atoi(l) : 1;
    ufc4_menu_started_lang=ufc4_menu_lang=n==7 || n==17 ? 0 : n==3 || n==20 ? 2 : 1; /* the launcher's Language */
}
static void ufc4_menu_write(const char *key,int value) {
    char path[1200];
    const char *file=getenv("UFC4_CONFIG");
    if (file && *file) snprintf(path,sizeof(path),"%s",file);
    else snprintf(path,sizeof(path),"%s/ufc4mons_options.ini",user_root);
    FILE *f=fopen(path,"ab");
    if (!f) { printf("UFC4MONS menu: cannot write %s\n",key); return; }
    fprintf(f,"%s=%d\n",key,value);
    fclose(f);
}
static void ufc4_menu_set(struct Ufc4MenuOption *o,int value) {
    o->value=value;
    ufc4_menu_write(o->key,value);
    if (o>=ufc4_menu_options+UFC4_MENU_OPTIONS-UFC4_MENU_LIVE) {
#ifdef _WIN32
        _putenv_s(o->env,value ? "1" : "0");
#else
        setenv(o->env,value ? "1" : "0",1);
#endif
    }
}
/* The launcher's level (SetGraphicsLevel): shadows, crowd and bloom, then the other three. 3: custom. */
static int ufc4_menu_level(void) {
    const struct Ufc4MenuOption *o=ufc4_menu_options;
    const int scene=o[0].value,post=o[3].value;
    if (o[1].value!=scene || o[2].value!=scene || o[4].value!=post || o[5].value!=post || (post && !scene)) return 3;
    return scene+post;
}
static int ufc4_menu_task(const char *name,int step);
static void ufc4_menu_next(const char *name,int step) {
    int value=bbgpu_menu_option(name,step);
    if (value<0 && !strcmp(name,"level")) {
        const int level=ufc4_menu_level();
        value=level==3 ? 2 : (level+step+3)%3;
        for (int i=0;i<UFC4_MENU_EFFECTS;++i) ufc4_menu_set(&ufc4_menu_options[i],value>(i<3 ? 0 : 1));
    } else if (value<0 && !strcmp(name,"output")) {
        value=ufc4_menu_output=ufc4_menu_output==1080 ? 720 : 1080;
        ufc4_menu_write("internal_width",value==1080 ? 1920 : 1280);
        ufc4_menu_write("internal_height",value);
    } else if (value<0 && !strcmp(name,"scene")) {
        static const int order[6]={5,4,0,1,2,3}; /* 540p, 720p, 900p, 1080p, 1440p, 4K */
        int at=0;
        while (order[at]!=ufc4_menu_scene) ++at;
        value=ufc4_menu_scene=order[(at+step+6)%6];
        ufc4_menu_write("scene_1080p",value);
    } else if (value<0 && !strcmp(name,"lang")) {
        value=ufc4_menu_lang=(ufc4_menu_lang+step+3)%3;
        ufc4_menu_write("language",value);
    }
    if (value<0) value=ufc4_menu_task(name,step);
    for (int i=0;value<0 && i<UFC4_MENU_OPTIONS;++i)
        if (!strcmp(name,ufc4_menu_options[i].name)) ufc4_menu_set(&ufc4_menu_options[i],value=!ufc4_menu_options[i].value);
    printf("UFC4MONS menu: %s -> %d\n",name,value);
}
static int ufc4_menu_task(const char *name,int step) {
    int value;
    if (!strcmp(name,"undo")) { /* the save without the changes, and none on top of it */
        value=ufc4_menu_undo=1;
        memcpy(ufc4_career.target,ufc4_career.saved,sizeof(ufc4_career.target));
    } else if (!strcmp(name,"evo")) value=ufc4_career_step(UFC4_EVO,step);
    else if (!strcmp(name,"money")) value=ufc4_career_step(UFC4_MONEY,step);
    else return -1;
    char path[1200];
    snprintf(path,sizeof(path),"%s/on_restart",user_root);
    FILE *f=fopen(path,"wb");
    if (!f) return value;
    if (ufc4_menu_undo) fputs("undo=1\n",f);
    for (int i=0;i<UFC4_CAREER_FIELDS;++i)
        if (ufc4_career.target[i]!=ufc4_career.saved[i]) fprintf(f,"%s=%u\n",i ? "money" : "evo",ufc4_career.target[i]);
    fclose(f);
    return value;
}
/* What differs from the start and needs another one, by name; "" when nothing does. */
static void ufc4_menu_pending(char *out,size_t size) {
    *out=0;
    for (int i=0;i<UFC4_MENU_OPTIONS-UFC4_MENU_LIVE;++i)
        if (ufc4_menu_options[i].value!=ufc4_menu_options[i].started)
            snprintf(out+strlen(out),size-strlen(out)," %s",ufc4_menu_options[i].name);
    if (ufc4_menu_output!=ufc4_menu_started_output) snprintf(out+strlen(out),size-strlen(out)," output");
    if (ufc4_menu_scene!=ufc4_menu_started_scene) snprintf(out+strlen(out),size-strlen(out)," scene%d",ufc4_menu_scene);
    if (ufc4_menu_lang!=ufc4_menu_started_lang) snprintf(out+strlen(out),size-strlen(out)," lang");
    for (int i=0;i<UFC4_CAREER_FIELDS;++i)
        if (ufc4_career.target[i]!=ufc4_career.saved[i]) snprintf(out+strlen(out),size-strlen(out)," %s%u",i ? "money" : "evo",ufc4_career.target[i]);
}
void runtime_services_show_trophies(void);
/* runtime_pad.c: keys that reach the game as others in the menu; the step says which it was. */
void runtime_pad_menu_arrows(int flags);
int runtime_pad_menu_step(void);
static int ufc4_menu_language(char *out,size_t size) {
    const char *v=getenv("BB_LANGUAGE");
    const int n=v ? atoi(v) : 1; /* SCE_SYSTEM_PARAM_LANG */
    return snprintf(out,size,"%s",n==7 || n==17 ? "pt" : n==3 || n==20 ? "es" : "en");
}
/* 1: `path` (host) is what to open instead; 0: not ours; <0: answer this error. */
static int ufc4_menu_open(const char *guest,char *path,size_t size) {
    static const char channel[]="/app0/samplegame/ui/features/ufc4mons/call/";
    static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
    static int done[64]; /* by number: the game may open a file more than once */
    const char *dir=getenv("UFC4_UI_DIR");
    if (!dir || !*dir || strncmp(guest,channel,sizeof(channel)-1)) return 0;
    char *what;
    const int number=(int)strtol(guest+sizeof(channel)-1,&what,10);
    if (number<=0 || *what!='_') return -ENOENT;
    char request[128];
    snprintf(request,sizeof(request),"%s",what+1);
    char *end=strstr(request,".json");
    if (end) *end=0;
    pthread_mutex_lock(&lock);
    ufc4_menu_load();
    if (done[number%64]!=number) {
        done[number%64]=number;
        if (!strcmp(request,"quit") || !strcmp(request,"restart")) {
            printf("UFC4MONS menu: %s\n",request);
            if (*request=='r') { /* the launcher finds this file and starts the game again */
                char marker[1200];
                snprintf(marker,sizeof(marker),"%s/restart",user_root);
                FILE *m=fopen(marker,"wb");
                if (m) fclose(m);
            }
            bbgpu_request_quit();
        } else if (!strncmp(request,"next-",5))
            ufc4_menu_next(request+5,runtime_pad_menu_step());
        else if (!strncmp(request,"arrows-",7))
            runtime_pad_menu_arrows(atoi(request+7));
        else if (!strcmp(request,"career"))
            ufc4_career_load();
        else if (!strncmp(request,"tag-",4))
            ufc4_tag_name(request+4);
        else if (!strcmp(request,"trophies")) {
            printf("UFC4MONS menu: trophies\n");
            runtime_services_show_trophies();
        }
        else if (strcmp(request,"state"))
            printf("UFC4MONS menu: %s\n",request);
    }
    snprintf(path,size,"%s/ufc4mons_menu%d.json",user_root,number%4);
    FILE *f=fopen(path,"wb");
    if (f) {
        char language[8];
        ufc4_menu_language(language,sizeof(language));
        static const char *const aa[]={"MSAA 4X","MSAA 2X","SMAA","FXAA","0"};
        const int mode=bbgpu_menu_option("aa",0);
        const char *trace=getenv("UFC4_UI_TRACE"),*delay=getenv("UFC4_SELECT_DELAY");
        fprintf(f,"{\"text\":\"%s\",\"fps\":\"%d\",\"limit\":\"%d\",\"aniso\":\"%d\",\"trace\":\"%d\",\"selectdelay\":\"%d\"",
                language,bbgpu_menu_option("fps",0),bbgpu_menu_option("limit",0),bbgpu_menu_option("aniso",0),
                trace ? atoi(trace) : 0,delay ? atoi(delay) : 4);
        if (mode>=0 && mode<5) fprintf(f,",\"aa\":\"%s\"",aa[mode]); /* -1: started with MSAA, needs a restart */
        for (int i=0;i<UFC4_MENU_OPTIONS;++i)
            fprintf(f,",\"%s\":\"%d\"",ufc4_menu_options[i].name,ufc4_menu_options[i].value);
        if (ufc4_career.ready)
            fprintf(f,",\"evo\":\"%u\",\"evosaved\":\"%u\",\"money\":\"%u\",\"moneysaved\":\"%u\"",
                    ufc4_career.target[UFC4_EVO],ufc4_career.saved[UFC4_EVO],ufc4_career.target[UFC4_MONEY],ufc4_career.saved[UFC4_MONEY]);
        if (ufc4_career_backup()) fprintf(f,",\"undo\":\"1\"");
        fprintf(f,",\"brightness\":\"%d\"",bbgpu_menu_option("brightness",0));
        static const char grades[]="PBSSSSSSSSSGSBSGBBBBBSGSBSGG"; /* ufc4_trophy_list.hpp */
        int have[3]={0},all[3]={0};
        ufc4_trophies_init(runtime_file_user_dir(),runtime_savedata_title());
        for (int i=0;grades[i];++i) {
            const int g=grades[i]=='B' ? 0 : grades[i]=='S' ? 1 : 2; /* the platinum with the gold ones */
            ++all[g]; have[g]+=ufc4_trophies_is_unlocked(i)!=0;
        }
        fprintf(f,",\"bronze\":\"%d\",\"silver\":\"%d\",\"gold\":\"%d\",\"bronzes\":\"%d\",\"silvers\":\"%d\",\"golds\":\"%d\"",
                have[0],have[1],have[2],all[0],all[1],all[2]);
        char pending[200];
        ufc4_menu_pending(pending,sizeof(pending));
        fprintf(f,",\"pending\":\"%s\",\"step\":\"%d\"",pending,runtime_pad_menu_step());
        fprintf(f,",\"level\":\"%d\",\"output\":\"%d\",\"scene\":\"%d\",\"lang\":\"%d\"}",ufc4_menu_level(),ufc4_menu_output,ufc4_menu_scene,ufc4_menu_lang);
        fclose(f);
    }
    pthread_mutex_unlock(&lock);
    return f ? 1 : -ENOENT;
}
/* A file of the interface the game does not have: 1 when UFC4_UI_DIR has it. */
static int ufc4_menu_file(const char *guest,char *path,size_t size) {
    static const char root[]="/app0/samplegame/ui/";
    const char *dir=getenv("UFC4_UI_DIR");
    if (!dir || !*dir || strncmp(guest,root,sizeof(root)-1) || strstr(guest,"..")) return 0;
    PlatformStat s;
    return (size_t)snprintf(path,size,"%s/%s",dir,guest+sizeof(root)-1)<size && !platform_stat(path,&s) && !s.is_dir;
}
