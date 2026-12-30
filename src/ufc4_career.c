/* The career save's evolution points and money, for the UFC4MONS menu. Included by runtime_file.c.
 * CAREERSAVE0 is only read, when the career page opens and the file is another one than last time (0.1 s:
 * the database inside has 34 MB). The change itself is made by the launcher with the game closed
 * (tools/ufc4_career_cheats.py, whose rules for finding the two values these are). */
enum { UFC4_EVO, UFC4_MONEY, UFC4_CAREER_FIELDS };
static struct {
    int64_t stamp,size;
    int ready; /* both values were read */
    unsigned saved[UFC4_CAREER_FIELDS],target[UFC4_CAREER_FIELDS];
    int run,run_way,run_field; int64_t run_ms; /* presses in a row, for larger steps */
} ufc4_career;
static const struct { const char *table; unsigned words,fields,index,mask,most,steps[3]; } ufc4_career_fields[]={
    {"FighterGrowthManager",15,16,13,0x3FFF,9999,{100,500,1000}},
    {"UserFighter",31,59,16,0xFFFFFFFF,50000000,{100000,1000000,5000000}},
};
static uint32_t ufc4_career_be(const unsigned char *p) { return (uint32_t)p[0]<<24|p[1]<<16|p[2]<<8|p[3]; }
static uint64_t ufc4_career_u64(const unsigned char *p) { uint64_t v; memcpy(&v,p,8); return v; }
static void ufc4_career_path(char *out,size_t size,const char *name) {
    snprintf(out,size,"%s/savedata/1/%s/%s",user_root,runtime_savedata_title(),name);
}
static unsigned char *ufc4_career_file(const char *name,size_t *size) {
    char path[1200];
    PlatformStat s;
    ufc4_career_path(path,sizeof(path),name);
    if (platform_stat(path,&s) || s.is_dir || s.size<=0 || s.size>(64<<20)) return NULL;
    FILE *f=fopen(path,"rb");
    unsigned char *data=f ? malloc((size_t)s.size) : NULL;
    *size=data ? fread(data,1,(size_t)s.size,f) : 0;
    if (f) fclose(f);
    return data;
}
/* Where a value is in the database: one table of that name, with the known shape; 0 otherwise. */
static size_t ufc4_career_find(const unsigned char *db,size_t size,int field) {
    static const unsigned char zeros[60];
    const char *name=ufc4_career_fields[field].table;
    const size_t n=strlen(name);
    size_t found=0;
    for (const unsigned char *p=db+1,*end=db+size-512;p<end && (p=memchr(p,*name,(size_t)(end-p)));++p) {
        if (memcmp(p,name,n) || memcmp(p+n,zeros,sizeof(zeros))) continue;
        const unsigned char b=p[-1];
        if ((b>='A' && b<='Z') || (b>='a' && b<='z') || (b>='0' && b<='9') || b=='_' || b=='.') continue;
        if (found) return 0;
        found=(size_t)(p-db);
    }
    for (size_t at=found;found && at<found+400;++at) {
        if (memcmp(db+at,"BSFT",4)) continue;
        const size_t value=at+32+4*(ufc4_career_fields[field].fields+ufc4_career_fields[field].index);
        return ufc4_career_be(db+at+12)==ufc4_career_fields[field].words && ufc4_career_be(db+at+16)==1 &&
               ufc4_career_be(db+at+20)==ufc4_career_fields[field].fields && value+4<=size ? value : 0;
    }
    return 0;
}
static int ufc4_career_read(unsigned *values) {
    size_t index_size=0,data_size=0,raw_size=0,at=0;
    unsigned char *index=ufc4_career_file("CAREERSAVE0/INDEX",&index_size),*data=ufc4_career_file("CAREERSAVE0/DATA",&data_size),*raw=NULL,*db=NULL;
    int ok=0;
    while (index && data && !raw && at+48<=index_size) {
        const uint64_t parts=ufc4_career_u64(index+at+32),total=ufc4_career_u64(index+at+40);
        const int ours=!strncmp((const char *)index+at,"fran_tk_active_data",32);
        at+=48;
        if (parts>(index_size-at)/32) break;
        if (ours && total<=data_size && (raw=malloc((size_t)total+1)))
            for (uint64_t i=0;i<parts;++i) {
                const uint64_t start=ufc4_career_u64(index+at+i*32),end=ufc4_career_u64(index+at+i*32+8);
                if (end<start || end>data_size || raw_size+(end-start)>total) { raw_size=0; break; }
                memcpy(raw+raw_size,data+start,(size_t)(end-start));
                raw_size+=(size_t)(end-start);
            }
        at+=(size_t)parts*32;
    }
    const size_t room=(size_t)64<<20;
    if (raw_size>32 && (db=malloc(room))) {
        const size_t size=bbgpu_inflate(raw+32,raw_size-32,db,room);
        ok=size>4096;
        for (int i=0;ok && i<UFC4_CAREER_FIELDS;++i) {
            const size_t place=ufc4_career_find(db,size,i);
            if (place) values[i]=ufc4_career_be(db+place)&ufc4_career_fields[i].mask;
            else ok=0;
        }
    }
    free(db); free(raw); free(data); free(index);
    return ok;
}
static void ufc4_career_load(void) {
    char path[1200];
    PlatformStat s;
    ufc4_career_path(path,sizeof(path),"CAREERSAVE0/DATA");
    if (platform_stat(path,&s) || s.is_dir) { ufc4_career.ready=0; ufc4_career.stamp=0; return; }
    if (ufc4_career.stamp==(int64_t)s.mtim.tv_sec*1000000000+s.mtim.tv_nsec && ufc4_career.size==s.size) return;
    ufc4_career.stamp=(int64_t)s.mtim.tv_sec*1000000000+s.mtim.tv_nsec; ufc4_career.size=s.size;
    unsigned now[UFC4_CAREER_FIELDS]={0};
    const int had=ufc4_career.ready;
    ufc4_career.ready=ufc4_career_read(now);
    for (int i=0;i<UFC4_CAREER_FIELDS;++i) { /* a value chosen before stays chosen */
        if (!had || ufc4_career.target[i]==ufc4_career.saved[i]) ufc4_career.target[i]=now[i];
        ufc4_career.saved[i]=now[i];
    }
    printf("UFC4MONS menu: career save %s\n",ufc4_career.ready ? "read" : "not readable");
}
/* The next round value in that direction; the steps grow while the presses go on, and stop at the save's own value. */
static int ufc4_career_step(int field,int way) {
    if (!ufc4_career.ready) return -1;
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    const int64_t ms=(int64_t)t.tv_sec*1000+t.tv_nsec/1000000;
    const int again=ufc4_career.run_way==way && ufc4_career.run_field==field && ms-ufc4_career.run_ms<2500;
    ufc4_career.run=again ? ufc4_career.run+1 : 0;
    ufc4_career.run_way=way; ufc4_career.run_field=field; ufc4_career.run_ms=ms;
    const int64_t step=ufc4_career_fields[field].steps[ufc4_career.run<3 ? 0 : ufc4_career.run<6 ? 1 : 2];
    const int64_t old=ufc4_career.target[field],saved=ufc4_career.saved[field],most=ufc4_career_fields[field].most;
    int64_t value=way>0 ? (old/step+1)*step : ((old+step-1)/step-1)*step;
    if ((old<saved && value>saved) || (old>saved && value<saved)) value=saved;
    if (value<0) value=0;
    if (value>most) value=old>most ? old : most;
    return (int)(ufc4_career.target[field]=(unsigned)value);
}
/* A backup the last change left: there is something to go back to. */
static int ufc4_career_backup(void) {
    char path[1200];
    PlatformStat s;
    ufc4_career_path(path,sizeof(path),"CAREERSAVE0.bak");
    if (platform_stat(path,&s) || !s.is_dir) return 0;
    ufc4_career_path(path,sizeof(path),".CAREERSAVE0.cheat");
    return !platform_stat(path,&s) && !s.is_dir;
}
