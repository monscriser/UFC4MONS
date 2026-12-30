/* The tag of the player card on the home screen: "Offline" becomes the @ of the career's fighter.
 * Included by runtime_file.c. The texts are in samplegame/data/kettle/loc/<language>.db: records of
 * 16 bytes (text, hash of the name, name, 0; the first and third are places in the heap after them),
 * and a heap that starts with a Huffman tree (nodes of 4 bytes: next and letter for 0, for 1). The new
 * text takes the place of "No challenges available.", which the menu no longer shows. The game's file
 * is only read: what the game gets from it is changed in memory. The name comes from the career save at the
 * start, so that the first home screen has it (a card already drawn keeps its text), and later from the menu
 * (tag-<letters>, ufc4_menu.c); it is kept in user/ufc4mons_tag.txt, for a save this does not find.
 * Two texts of the start about servers this port does not use become one space
 * (without letters the game stops). */
#include <sys/stat.h>
#define UFC4_TAG_HASH 0x556c210eu   /* TXT_GPP_OFFLINE */
#define UFC4_TAG_SPARE 0xccaecbdbu  /* TXT_CHALLENGE_UNAVAILABLE */
static const uint32_t ufc4_tag_quiet[]={0x4e6bb571u,  /* TXT_CHECKING_ROSTER_BODY */
                                        0xd4c85dc8u}; /* TXT_CHECKING_DLC_BODY */
static struct {
    unsigned quiet[2],blank_size; /* the places of those; one space */
    unsigned char blank[8];
    int state; /* 0 not looked at, 1 ready, -1 another file */
    char path[256];
    unsigned char tree[1024], place[4], text[64];
    unsigned own,spare,room,size; /* the original text, the spare one and its bytes; those of the new one */
    int64_t record,heap;
    unsigned char *seen_record,*seen_text; /* where the game read them */
} ufc4_tag;
static uint32_t ufc4_tag_u32(const unsigned char *p) { return p[0]|p[1]<<8|p[2]<<16|(uint32_t)p[3]<<24; }
/* The bits of `letter`, as '0' and '1'; 0 when the tree does not have it. */
static int ufc4_tag_code(unsigned node,int letter,char *bits,int depth) {
    if (depth>=30) return 0;
    for (int b=0;b<2;++b) {
        const unsigned char *n=ufc4_tag.tree+node*4+b*2;
        bits[depth]=(char)('0'+b); bits[depth+1]=0;
        if (n[0] ? ufc4_tag_code(n[0],letter,bits,depth+1) : n[1]==letter) return 1;
    }
    return 0;
}
/* Puts "@name" in ufc4_tag.text; an empty name gives the game's own text back. */
static void ufc4_tag_set(const char *name) {
    char full[40],bits[32];
    snprintf(full,sizeof(full),"@%s",name);
    memset(ufc4_tag.text,0,sizeof(ufc4_tag.text));
    unsigned bit=16,letters=0;
    for (const char *c=full;*name && *c;++c) {
        if (!ufc4_tag_code(0,(unsigned char)*c,bits,0)) continue;
        if (bit+strlen(bits)>ufc4_tag.room*8) break;
        for (const char *b=bits;*b;++b,++bit) if (*b=='1') ufc4_tag.text[bit/8]|=(unsigned char)(128>>bit%8);
        ++letters;
    }
    ufc4_tag.text[1]=(unsigned char)letters;
    ufc4_tag.size=letters ? (bit+7)/8 : 0;
    const unsigned at=letters ? ufc4_tag.spare : ufc4_tag.own;
    for (int i=0;i<4;++i) ufc4_tag.place[i]=(unsigned char)(at>>8*i);
}
/* Adds the small letters and digits of "<key>":"value" to `name`; a value with escapes is left out. */
static void ufc4_tag_field(const char *data,size_t size,const char *key,char *name,size_t room) {
    const size_t k=strlen(key);
    for (const char *p=data,*end=data+size; (p=memchr(p,'"',(size_t)(end-p))); ++p) {
        if ((size_t)(end-p)<k+40) return;
        if (memcmp(p,key,k)) continue;
        const char *v=p+k,*stop=memchr(v,'"',40);
        if (!stop || memchr(v,'\\',(size_t)(stop-v))) return;
        for (size_t n=strlen(name); v<stop && n+1<room; ++v) {
            const char c=(char)(*v>='A' && *v<='Z' ? *v+32 : *v);
            if ((c>='a' && c<='z') || (c>='0' && c<='9')) { name[n++]=c; name[n]=0; }
        }
        return;
    }
}
/* The fighter of the career saved last (CAREERSAVE0 to 4, only read), as the menu writes it. */
static void ufc4_tag_career(char *name,size_t room) {
    char path[1200],best[1200]="";
    struct stat s;
    int64_t newest=0,size=0;
    for (int i=0;i<5;++i) {
        snprintf(path,sizeof(path),"%s/savedata/1/%s/CAREERSAVE%d/DATA",user_root,runtime_savedata_title(),i);
        if (stat(path,&s) || s.st_size<=0 || s.st_size>(64<<20) || (*best && (int64_t)s.st_mtime<=newest)) continue;
        newest=(int64_t)s.st_mtime; size=(int64_t)s.st_size;
        memcpy(best,path,sizeof(best));
    }
    FILE *f=*best ? fopen(best,"rb") : NULL;
    char *data=f ? malloc((size_t)size) : NULL;
    if (data) {
        const size_t n=fread(data,1,(size_t)size,f);
        ufc4_tag_field(data,n,"\"FirstName\":\"",name,room);
        ufc4_tag_field(data,n,"\"LastName\":\"",name,room);
    }
    free(data);
    if (f) fclose(f);
}
static void ufc4_tag_open(const char *guest,int host,int64_t size) {
    const size_t n=strlen(guest);
    if (ufc4_tag.state || !strstr(guest,"/data/kettle/loc/") || n<3 || n>=sizeof(ufc4_tag.path) || strcmp(guest+n-3,".db")) return;
    ufc4_tag.state=-1;
    unsigned char head[0x78];
    if (!getenv("UFC4_UI_DIR") || platform_pread(host,head,sizeof(head),0)!=sizeof(head) || memcmp(head,"DB\0\10",4)) return;
    const unsigned rows=head[0x34]|head[0x35]<<8;
    unsigned char *table=malloc(rows*16u+1);
    if (table && platform_pread(host,table,rows*16u,sizeof(head))==(int64_t)rows*16) {
        ufc4_tag.heap=sizeof(head)+rows*16ll;
        for (unsigned i=0;i<rows;++i) {
            const unsigned char *r=table+i*16;
            const uint32_t hash=ufc4_tag_u32(r+4);
            if (hash==UFC4_TAG_HASH) { ufc4_tag.own=ufc4_tag_u32(r); ufc4_tag.record=(int64_t)sizeof(head)+i*16; }
            for (int q=0;q<2;++q) if (hash==ufc4_tag_quiet[q]) ufc4_tag.quiet[q]=ufc4_tag_u32(r);
            if (hash==UFC4_TAG_SPARE) { ufc4_tag.spare=ufc4_tag_u32(r); ufc4_tag.room=ufc4_tag_u32(r+8)-ufc4_tag.spare; }
        }
        if (ufc4_tag.record && ufc4_tag.spare && ufc4_tag.room>2 && ufc4_tag.room<=sizeof(ufc4_tag.text) &&
            ufc4_tag.heap+ufc4_tag.spare+ufc4_tag.room<=size &&
            platform_pread(host,ufc4_tag.tree,sizeof(ufc4_tag.tree),ufc4_tag.heap)==sizeof(ufc4_tag.tree)) {
            char path[1200],name[32]="",bits[32];
            if (ufc4_tag_code(0,' ',bits,0)) {
                ufc4_tag.blank[1]=1;
                for (const char *b=bits;*b;++b) if (*b=='1') ufc4_tag.blank[2+(b-bits)/8]|=(unsigned char)(128>>(b-bits)%8);
                ufc4_tag.blank_size=2+(unsigned)(strlen(bits)+7)/8;
            }
            ufc4_tag_career(name,21); /* 20 letters, as the menu */
            snprintf(path,sizeof(path),"%s/ufc4mons_tag.txt",user_root);
            FILE *f=*name ? NULL : fopen(path,"rb");
            if (f) { if (fscanf(f,"%31[a-z0-9]",name)!=1) *name=0; fclose(f); }
            snprintf(ufc4_tag.path,sizeof(ufc4_tag.path),"%s",guest);
            ufc4_tag_set(name);
            ufc4_tag.state=1;
        }
    }
    free(table);
    printf("UFC4MONS menu: the player card's tag %s\n",ufc4_tag.state!=1 ? "stays: another text file" :
           ufc4_tag.size ? "starts with the fighter's name" : "can be changed");
}
static unsigned char *ufc4_tag_copy(char *buffer,int64_t offset,int64_t size,int64_t at,const unsigned char *data,unsigned n) {
    if (at<offset || at+n>offset+size) { /* in two reads, or in none */
        for (unsigned i=0;i<n;++i) if (at+i>=offset && at+i<offset+size) buffer[at+i-offset]=(char)data[i];
        return NULL;
    }
    memcpy(buffer+(at-offset),data,n);
    return (unsigned char *)buffer+(at-offset);
}
static void ufc4_tag_patch(int fd,void *buffer,int64_t offset,int64_t size) {
    const File *f=ufc4_tag.state==1 ? get(fd) : NULL;
    if (!f || strcmp(f->path,ufc4_tag.path)) return;
    unsigned char *p=ufc4_tag_copy(buffer,offset,size,ufc4_tag.record,ufc4_tag.place,4);
    if (p) ufc4_tag.seen_record=p;
    for (int q=0;q<2;++q) if (ufc4_tag.quiet[q])
        ufc4_tag_copy(buffer,offset,size,ufc4_tag.heap+ufc4_tag.quiet[q],ufc4_tag.blank,ufc4_tag.blank_size);
    if (!ufc4_tag.size) {
        const int64_t at=ufc4_tag.heap+ufc4_tag.spare;
        if (at>=offset && at+ufc4_tag.room<=offset+size) ufc4_tag.seen_text=(unsigned char *)buffer+(at-offset);
    } else if ((p=ufc4_tag_copy(buffer,offset,size,ufc4_tag.heap+ufc4_tag.spare,ufc4_tag.text,ufc4_tag.size)))
        ufc4_tag.seen_text=p;
}
/* From the menu: the fighter's name in small letters, or "" without a career. */
static void ufc4_tag_name(const char *name) {
    if (ufc4_tag.state!=1) return;
    unsigned char place[4],text[64];
    const unsigned had=ufc4_tag.size;
    memcpy(place,ufc4_tag.place,4); memcpy(text,ufc4_tag.text,sizeof(text));
    ufc4_tag_set(name);
    if (!memcmp(text,ufc4_tag.text,sizeof(text))) return;
    char path[1200];
    snprintf(path,sizeof(path),"%s/ufc4mons_tag.txt",user_root);
    FILE *f=fopen(path,"wb");
    if (f) { fputs(name,f); fclose(f); }
    /* and in the copy the game holds, when it is still where it was read */
    unsigned char *r=ufc4_tag.seen_record,*t=ufc4_tag.seen_text;
    const int live=r && t && !memcmp(r,place,4) && ufc4_tag_u32(r+4)==UFC4_TAG_HASH && (!had || !memcmp(t,text,had));
    if (live) {
        memcpy(t,ufc4_tag.text,ufc4_tag.size);
        memcpy(r,ufc4_tag.place,4);
    }
    printf("UFC4MONS menu: player card tag @%s, %s\n",name,live ? "now" : "at the next start");
}
