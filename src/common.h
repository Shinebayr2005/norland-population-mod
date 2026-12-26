/* Shared by every Norland mod of this family: file forwarding, game calls, the "Mod" button and its window.
   Each mod is its own DLL. The first one loaded adds the button and draws the window; every mod adds one row.
   Before including this, define FN(X) (the forwarded functions), SYSTEM_DLL and MOD_FILE.
   Keep Hub and Row unchanged between mods, or raise HUB_NAME's number. */
typedef unsigned char u8; typedef unsigned int u32; typedef unsigned long long u64; typedef long long i64;
#define NULL ((void*)0)
#define IMP __declspec(dllimport)
IMP void* __stdcall GetModuleHandleA(const char*);
IMP void* __stdcall LoadLibraryA(const char*);
IMP void* __stdcall GetProcAddress(void*,const char*);
IMP u32   __stdcall GetSystemDirectoryA(char*,u32);
IMP u32   __stdcall GetModuleFileNameA(void*,char*,u32);
IMP int   __stdcall VirtualProtect(void*,u64,u32,u32*);
IMP void* __stdcall VirtualAlloc(void*,u64,u32,u32);
IMP int   __stdcall FlushInstructionCache(void*,void*,u64);
IMP void* __stdcall GetCurrentProcess(void);
IMP int   __stdcall DisableThreadLibraryCalls(void*);
IMP u32   __stdcall GetPrivateProfileIntA(const char*,const char*,int,const char*);
IMP int   __stdcall WritePrivateProfileStringA(const char*,const char*,const char*,const char*);
IMP void* __stdcall CreateFileA(const char*,u32,u32,void*,u32,u32,void*);
IMP int   __stdcall WriteFile(void*,const void*,u32,u32*,void*);
IMP int   __stdcall CloseHandle(void*);
IMP void* __stdcall CreateFileMappingA(void*,void*,u32,u32,u32,const char*);
IMP void* __stdcall MapViewOfFile(void*,u32,u32,u32,u64);
IMP u32   __stdcall GetCurrentProcessId(void);

void* memcpy(void*d,const void*s,u64 n){u8*a=d;const u8*b=s;while(n--)*a++=*b++;return d;}
void* memset(void*d,int c,u64 n){u8*a=d;while(n--)*a++=(u8)c;return d;}

/* ---------- forwarding to the real Windows DLL ---------- */
#define STUB(n) void* p_##n; __attribute__((naked)) void x_##n(void){__asm__("jmp *p_" #n "(%rip)");}
FN(STUB)

/* ---------- paths, log, settings ---------- */
static char g_ini[600], g_log[600];
static u32 len(const char*s){u32 n=0;while(s[n])n++;return n;}
static void cat(char*d,const char*s){memcpy(d+len(d),s,len(s)+1);}
static void logs(const char*s){u32 w;void*h=CreateFileA(g_log,4,3,NULL,4,0x80,NULL);if(h==(void*)-1)return;WriteFile(h,s,len(s),&w,NULL);WriteFile(h,"\r\n",2,&w,NULL);CloseHandle(h);}

/* ---------- game runtime ---------- */
typedef struct {union{double d;void*p;i64 i;};u32 flags,kind;} RV;
typedef RV* (*Script)(void*self,void*other,RV*res,int argc,RV**argv);
static u8*B;
#define AT(rva) ((void*)(B+(rva)))
#define ID(rva) (*(u32*)(B+(rva)))
#define S_newobj 0x8463e18
#define S_modal  0x85190c8
#define S_inline 0x83f23d8
#define S_addbtn 0x851df68
static u32 S_open=0x8520138,S_close=0x8407fd8;
#define UNDEF {{0},0,5}
static void mkstr(RV*o,const char*s){((RV*(*)(RV*,const char*))AT(0x5caf700))(o,s);}
static void mkfun(RV*o,void*f,void*self){((void(*)(RV*,void*,void*))AT(0x5cb0df0))(o,f,self);}
static void* toinst(RV*o){return ((void*(*)(RV*))AT(0x199410))(o);}
static void call(RV*obj,void*other,u32 slot,int argc,RV**argv){
 RV m=UNDEF,res=UNDEF;
 ((int(*)(RV*,u32,u32,RV*))AT(0x5cb4040))(obj,ID(slot),0x80000000u,&m);
 ((RV*(*)(void*,void*,RV*,int,RV*,RV**))AT(0x5cafe60))(toinst(obj),other,&res,argc,&m,argv);
}
/* the game's own layout pieces */
#define NUM(x) {{(double)(x)},0,0}
#define INT(x) {{.i=(x)},0,10}
static void create(void*self,void*other,RV*out,u32 script,int argc,RV**args){ /* new script(args...) */
 RV c=UNDEF;RV*v[4]={&c};for(int i=0;i<argc;i++)v[i+1]=args[i];
 ((void(*)(RV*,u32))AT(0x16aca0))(&c,ID(script)|0x5000000u);
 RV*w=((RV*(*)(void*,void*,RV*,int,u32,RV**))AT(0x5cafd30))(self,other,out,argc+1,ID(S_newobj),v);if(w!=out)*out=*w;
}
static void unit(void*self,void*other,RV*out,u32 fn,double n){RV a=NUM(n);RV*v[1]={&a};RV*w=((Script)AT(fn))(self,other,out,1,v);if(w!=out)*out=*w;}
#define PX 0x3ab9fa0   /* gw_ABSV */
#define FILL 0x3b7fe90 /* gw_REL */
#define AUTO 0x3ad0310 /* gw_AUTO */
static void set_size(void*self,void*other,RV*o,u32 wf,double w,u32 hf,double h){RV a=UNDEF,b=UNDEF;unit(self,other,&a,wf,w);unit(self,other,&b,hf,h);RV*v[2]={&a,&b};call(o,other,0x8462968,2,v);}
static void set_margin(void*self,void*other,RV*o,double left,double top,double right,double bottom){
 RV m[4]={UNDEF,UNDEF,UNDEF,UNDEF};double d[4]={left,top,right,bottom};RV*v[4];for(int i=0;i<4;i++){unit(self,other,&m[i],PX,d[i]);v[i]=&m[i];}call(o,other,0x8407fb8,4,v);}
static void set_direction(void*other,RV*o,int vertical){RV d=INT(vertical);RV*v[1]={&d};call(o,other,0x8408ce8,1,v);}
static int getvar(RV*o,u32 slot,RV*out){return ((int(*)(RV*,u32,u32,RV*))AT(0x5cb4040))(o,ID(slot),0x80000000u,out);}
static void setvar(RV*o,u32 slot,RV*val){((int(*)(RV*,u32,u32,RV*))AT(0x5cb43d0))(o,ID(slot),0x80000000u,val);}
static RV* global(u32 slot){void**g=*(void***)AT(0x8a62d50);return ((RV*(*)(void*,u32))(*(void***)g)[1])(g,ID(slot));}
static RV* ret_undef(RV*r){r->p=NULL;r->flags=0;r->kind=5;return r;}
static RV* ret_num(RV*r,double d,u32 k){r->d=d;r->flags=0;r->kind=k;return r;}

/* ---------- list of rows shared by all loaded mods ---------- */
typedef struct {
 const char*label;           /* left side of the row */
 const char*(*text)(void);   /* value being edited */
 void (*step)(int dir);      /* arrow pressed: -1 or +1 */
 void (*begin)(void);        /* window opens: start from the active value */
 void (*save)(void);         /* Save pressed */
} Row;
#define MAXROWS 8
typedef struct {i64 count;Row row[MAXROWS];} Hub;
#define HUB_NAME "Local\\NorlandModMenu1-"
static Hub*g_hub;
static int open_hub(void){ /* named memory that only this game process uses; Windows frees it when the game closes */
 char n[64]=HUB_NAME;u32 p=GetCurrentProcessId(),l=len(n);for(int i=28;i>=0;i-=4)n[l++]="0123456789abcdef"[p>>i&15];n[l]=0;
 void*h=CreateFileMappingA((void*)-1,NULL,4,0,sizeof(Hub),n);if(h)g_hub=MapViewOfFile(h,2,0,0,sizeof(Hub));
 return g_hub!=NULL&&g_hub->count<MAXROWS;
}

/* ---------- window ---------- */
static int g_open; /* window is showing: prevents stacking a second one */
#define EACH(X) X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7)
#define CB(i) static RV* cb_text_##i(void*s,void*o,RV*r,int n,RV**a){ret_undef(r);mkstr(r,g_hub->row[i].text());return r;} \
 static RV* cb_prev_##i(void*s,void*o,RV*r,int n,RV**a){g_hub->row[i].step(-1);return ret_undef(r);} \
 static RV* cb_next_##i(void*s,void*o,RV*r,int n,RV**a){g_hub->row[i].step(1);return ret_undef(r);}
EACH(CB)
#define ROWCB(i) {cb_text_##i,cb_prev_##i,cb_next_##i},
static const Script row_cb[MAXROWS][3]={EACH(ROWCB)};
static void close_modal(void*self,void*other){g_open=0;RV w={{0},0,6};w.p=self;call(&w,other,S_close,0,NULL);}
static RV* cb_save(void*s,void*o,RV*r,int n,RV**a){for(int i=0;i<g_hub->count;i++)g_hub->row[i].save();close_modal(s,o);return ret_undef(r);}
static RV* cb_cancel(void*s,void*o,RV*r,int n,RV**a){close_modal(s,o);return ret_undef(r);}

/* one line: name on the left, < value > on the right, a gap at both edges */
static void draw_row(void*self,void*other,RV*stack,int i){
 RV row=UNDEF,label=UNDEF,box=UNDEF,name=UNDEF,none=UNDEF;
 RV*vr[1]={stack};create(self,other,&row,0x8406138,1,vr);
 set_size(self,other,&row,FILL,1,AUTO,1);set_direction(other,&row,0);
 mkstr(&name,g_hub->row[i].label);RV*vl[2]={&row,&name};create(self,other,&label,0x8409588,2,vl);
 set_size(self,other,&label,PX,200,PX,25);set_margin(self,other,&label,30,33,0,0);
 RV style=UNDEF,al=UNDEF,white=UNDEF,h=INT(0),m=INT(1);RV*va[2]={&h,&m};
 create(self,other,&al,0x84455c8,2,va);getvar(&label,0x8405658,&style);setvar(&style,0x8455ce8,&al); /* left, middle */
 getvar(global(0x841b228),0x8427018,&white);setvar(&style,0x8407328,&white);
 RV*vb[1]={&row};create(self,other,&box,0x8406138,1,vb);
 set_size(self,other,&box,PX,240,AUTO,1);set_direction(other,&box,1);
 RV res=UNDEF,text=UNDEF,prev=UNDEF,next=UNDEF,u[5]={UNDEF,UNDEF,UNDEF,UNDEF,UNDEF};
 mkstr(&none,"");mkfun(&text,(void*)row_cb[i][0],self);mkfun(&prev,(void*)row_cb[i][1],self);mkfun(&next,(void*)row_cb[i][2],self);
 RV*v[10]={&box,&none,&prev,&next,&text, /* stack, caption, left, right, text */ &u[0],&u[1],&u[2],&u[3],&u[4]};
 ((Script)AT(0x25be390))(self,other,&res,10,v);
}
static RV* cb_content(void*self,void*other,RV*r,int n,RV**a){
 ret_undef(r);if(n<1)return r;
 for(int i=0;i<g_hub->count;i++)draw_row(self,other,a[0],i);
 return r;
}
static RV* cb_open(void*self,void*other,RV*r,int n,RV**a){
 if(g_open)return ret_undef(r);
 for(int i=0;i<g_hub->count;i++)g_hub->row[i].begin();
 RV win=UNDEF,ctor=UNDEF,title=UNDEF,body=UNDEF,u=UNDEF,w={{500.0},0,0};
 ((void(*)(RV*,u32))AT(0x16aca0))(&ctor,ID(S_modal)|0x5000000u);
 mkstr(&title,"Mod");mkstr(&body,"");
 RV*v[5]={&ctor,&title,&body,&u,&w};
 RV*wr=((RV*(*)(void*,void*,RV*,int,u32,RV**))AT(0x5cafd30))(self,other,&win,5,ID(S_newobj),v);
 void*inst=toinst(wr);
 if(!inst){logs("ERROR: window was not created");return ret_undef(r);}
 RV f=UNDEF,g=UNDEF,h=UNDEF,t1=UNDEF,t2=UNDEF,k1={{13.0},0,0},k2={{27.0},0,0};
 mkfun(&f,cb_content,inst);RV*i1[1]={&f};call(wr,other,S_inline,1,i1);
 mkstr(&t1,"Save");mkfun(&g,cb_save,inst);RV*b1[3]={&t1,&g,&k1};call(wr,other,S_addbtn,3,b1);
 mkstr(&t2,"Cancel");mkfun(&h,cb_cancel,inst);RV*b2[3]={&t2,&h,&k2};call(wr,other,S_addbtn,3,b2);
 call(wr,other,S_open,0,NULL);g_open=1;
 return ret_undef(r);
}

/* ---------- hooks ---------- */
static Script o_button;
static RV* h_button(void*self,void*other,RV*res,int argc,RV**argv){
 int is_settings=(u8*)__builtin_return_address(0)==B+0x388bb85;
 RV*out=o_button(self,other,res,argc,argv);
 if(is_settings&&argc==4){g_open=0; /* menu was rebuilt */ RV r2=UNDEF,t=UNDEF,f=UNDEF,u=UNDEF;mkstr(&t,"Mod");mkfun(&f,cb_open,self);
  RV*v[4]={argv[0],&t,&f,&u};o_button(self,other,&r2,4,v);}
 return out;
}
static u8*g_page;static int g_used;
static void put_jmp(u8*at,void*to){at[0]=0xff;at[1]=0x25;*(u32*)(at+2)=0;*(void**)(at+6)=to;}
static void* hook(u32 rva,void*to){ /* every target starts with a 5-byte position-independent mov */
 u8*t=B+rva,*tr=g_page+g_used,*st=tr+32;g_used+=64;u32 old;
 memcpy(tr,t,5);put_jmp(tr+5,t+5);put_jmp(st,to);
 VirtualProtect(t,5,0x40,&old);t[0]=0xe9;*(int*)(t+1)=(int)(st-(t+5));VirtualProtect(t,5,old,&old);
 FlushInstructionCache(GetCurrentProcess(),t,5);return tr;
}
static int same(u32 rva,const u8*p,int n){for(int i=0;i<n;i++)if(B[rva+i]!=p[i])return 0;return 1;}
static int mod_start(void*self); /* the mod's own part: check, load settings, hook; returns 0 if it cannot run */
static void add_row(const Row*r){
 if(g_hub->count==0)o_button=hook(0x381ab50,h_button); /* first mod loaded: owns the button and window */
 g_hub->row[g_hub->count++]=*r;
}
static int supported(void){
 u32 pe=*(u32*)(B+60);if(*(u32*)(B+pe+8)!=0x6ae1d124u||*(u32*)(B+pe+24+56)!=0x9167000u)return 0;
 static const u8 m[]={0x48,0x89,0x5c,0x24,8,0x4c,0x89,0x44},c[]={0xe8};
 return same(0x388bb80,c,1)&&(g_hub->count||same(0x381ab50,m,8)); /* already changed when another mod came first */
}
static void init(void*self){
 char p[600];u32 n=GetModuleFileNameA(self,p,500);while(n&&p[n-1]!='\\')n--;p[n]=0;
 g_ini[0]=g_log[0]=0;cat(g_ini,p);cat(g_ini,MOD_FILE ".ini");cat(g_log,p);cat(g_log,MOD_FILE ".log");
 B=GetModuleHandleA(NULL);
 if(!open_hub()){logs("ERROR: could not join the Mod menu");return;}
 if(!supported()){logs("This game version is not supported. The mod did nothing.");return;}
 for(u64 a=((u64)B+0xb000000)&~0xffffull;a<(u64)B+0x60000000&&!g_page;a+=0x100000)g_page=VirtualAlloc((void*)a,4096,0x3000,0x40);
 if(!g_page){logs("ERROR: no memory near the game");return;}
 if(!mod_start(self))logs("This game version is not supported. The mod did nothing.");
}
int __stdcall DllMain(void*h,u32 why,void*r){
 if(why==1){DisableThreadLibraryCalls(h);char s[600];u32 n=GetSystemDirectoryA(s,500);s[n]=0;cat(s,"\\" SYSTEM_DLL);
  void*v=LoadLibraryA(s);if(!v)return 0;
#define GET(n) p_##n=GetProcAddress(v,#n);
  FN(GET)
  init(h);}
 return 1;
}
