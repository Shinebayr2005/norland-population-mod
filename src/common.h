/* Shared by every Norland mod of this family: file forwarding, game calls, the "Mod" button and its window.
   Each mod is its own DLL. The first one loaded adds the button and draws the window; every mod adds
   its rows: first a title with a checkbox that turns the mod on or off, then its settings.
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
static RV call(RV*obj,void*other,u32 slot,int argc,RV**argv){
 RV m=UNDEF,res=UNDEF;
 ((int(*)(RV*,u32,u32,RV*))AT(0x5cb4040))(obj,ID(slot),0x80000000u,&m);
 return *((RV*(*)(void*,void*,RV*,int,RV*,RV**))AT(0x5cafe60))(toinst(obj),other,&res,argc,&m,argv);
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
/* Added later, in the unused rest of the same memory page (Windows gives whole zeroed pages), so mods made before it still fit.
   0: a row of an older mod, 1: title of a mod (its text is "On" or "Off", step changes it), 2: setting of the title above */
typedef struct {Hub h;u8 kind[MAXROWS];int flat;const char*hint[MAXROWS];} Hub2; /* hint: what the row does, shown when the pointer rests on it (NULL: nothing) */
#define KIND(i) (((Hub2*)g_hub)->kind[i])
#define FLAT (((Hub2*)g_hub)->flat)
#define HINT(i) (((Hub2*)g_hub)->hint[i])
#define HUB_NAME "Local\\NorlandModMenu1-"
static Hub*g_hub;
static int open_hub(void){ /* named memory that only this game process uses; Windows frees it when the game closes */
 char n[64]=HUB_NAME;u32 p=GetCurrentProcessId(),l=len(n);for(int i=28;i>=0;i-=4)n[l++]="0123456789abcdef"[p>>i&15];n[l]=0;
 void*h=CreateFileMappingA((void*)-1,NULL,4,0,sizeof(Hub2),n);if(h)g_hub=MapViewOfFile(h,2,0,0,0);
 return g_hub!=NULL&&g_hub->count<MAXROWS;
}

/* ---------- window ---------- */
static int g_open; /* window is showing: prevents stacking a second one */
static RV g_group[MAXROWS]; /* for each title: the part of the window that holds its settings */
static int is_on(int i){return g_hub->row[i].text()[1]=='n';}
static int title_of(int i){while(i>=0&&KIND(i)==2)i--;return i>=0&&KIND(i)==1?i:-1;}
static int usable(int i){int t=KIND(i)==2?title_of(i):-1;return t<0||is_on(t);} /* settings of a switched off mod are locked */
static void draw_group(void*self,void*other,int t);
static void toggle(void*self,void*other,int i){g_hub->row[i].step(1);call(&g_group[i],other,0x8508f88,0,NULL);draw_group(self,other,i);} /* clear, then draw again */
static RV* show_hint(void*self,void*other,RV*r,int i);
#define EACH(X) X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7)
#define CB(i) static RV* cb_text_##i(void*s,void*o,RV*r,int n,RV**a){ret_undef(r);mkstr(r,g_hub->row[i].text());return r;} \
 static RV* cb_prev_##i(void*s,void*o,RV*r,int n,RV**a){if(usable(i))g_hub->row[i].step(-1);return ret_undef(r);} \
 static RV* cb_next_##i(void*s,void*o,RV*r,int n,RV**a){if(usable(i))g_hub->row[i].step(1);return ret_undef(r);} \
 static RV* cb_can_##i(void*s,void*o,RV*r,int n,RV**a){return ret_num(r,usable(i),13);} \
 static RV* cb_on_##i(void*s,void*o,RV*r,int n,RV**a){return ret_num(r,is_on(i),13);} \
 static RV* cb_flip_##i(void*s,void*o,RV*r,int n,RV**a){toggle(s,o,i);return ret_undef(r);} \
 static RV* cb_hint_##i(void*s,void*o,RV*r,int n,RV**a){return show_hint(s,o,r,i);}
EACH(CB)
#define ROWCB(i) {cb_text_##i,cb_prev_##i,cb_next_##i,cb_can_##i,cb_on_##i,cb_flip_##i,cb_hint_##i},
static const Script row_cb[MAXROWS][7]={EACH(ROWCB)};
static void close_modal(void*self,void*other){g_open=0;RV w={{0},0,6};w.p=self;call(&w,other,S_close,0,NULL);}
static RV* cb_save(void*s,void*o,RV*r,int n,RV**a){for(int i=0;i<g_hub->count;i++)g_hub->row[i].save();close_modal(s,o);return ret_undef(r);}
static RV* cb_cancel(void*s,void*o,RV*r,int n,RV**a){close_modal(s,o);return ret_undef(r);}

#define ROW_H 36   /* height of a line */
#define TITLE_X 72 /* where a title and the names below it begin */
/* The game's own selector and checkbox leave room around them and for a caption, which is not used here:
   the first FLAT sizes they ask for become 0 */
static Script o_px;
static RV* h_px(void*self,void*other,RV*r,int n,RV**a){if(FLAT<=0||n<1)return o_px(self,other,r,n,a);FLAT--;RV z=NUM(0);RV*v[1]={&z};return o_px(self,other,r,1,v);}
static void add_stack(void*self,void*other,RV*parent,RV*out,int vertical){RV*v[1]={parent};create(self,other,out,0x8406138,1,v);set_size(self,other,out,FILL,1,AUTO,1);set_direction(other,out,vertical);}
static void add_label(void*self,void*other,RV*row,const char*s,double left,double w,double hgt,u32 font){
 RV label=UNDEF,name=UNDEF,style=UNDEF,al=UNDEF,f=UNDEF,h=INT(0),m=INT(1);
 mkstr(&name,s);RV*vl[2]={row,&name};create(self,other,&label,0x8409588,2,vl);
 set_size(self,other,&label,PX,w,PX,hgt);set_margin(self,other,&label,left,0,0,0);
 RV*va[2]={&h,&m};create(self,other,&al,0x84455c8,2,va);getvar(&label,0x8405658,&style);setvar(&style,0x8455ce8,&al); /* left, middle */
 getvar(global(0x841b228),font,&f);setvar(&style,0x8407328,&f);
}
/* the explanation of row i: its first line is the title, an empty line is a gap, long lines are wrapped here */
#define HINT_W 440
#define HINT_CHARS 62
static RV* show_hint(void*self,void*other,RV*r,int i){
 RV in=UNDEF,st=UNDEF,no={{0},0,13},wide=NUM(HINT_W+32);RV*b[2]={&no,&wide};ret_undef(r);create(self,other,r,0x847c508,2,b); /* gui_HintBaseSimple(belongs to another hint, width) */getvar(r,0x84001d8,&in);
 RV*v[1]={&in};create(self,other,&st,0x8406138,1,v);set_size(self,other,&st,AUTO,1,AUTO,1);set_margin(self,other,&st,16,10,16,12);set_direction(other,&st,1);
 static char line[64][HINT_CHARS+1];static u32 at; /* the game keeps the address of a text: these lines must outlive the hint, which has at most 20 */
 int title=1,first=1,in2=0;for(const char*s=HINT(i);*s;){
  if(*s=='\n'){add_label(self,other,&st,"",0,HINT_W,10,0x8427018);s++;continue;}
  int n=0,cut=0;while(s[n]&&s[n]!='\n'&&n<HINT_CHARS){if(s[n]==' ')cut=n;n++;}
  if(s[n]&&s[n]!='\n'&&cut)n=cut;
  if(first){in2=0;for(int k=0;k<n;k++)if(s[k]==':')in2=14;} /* "Value: meaning" goes on a little to the right */
  char*t=line[at++%64];memcpy(t,s,n);t[n]=0;add_label(self,other,&st,t,first?0:in2,HINT_W-(first?0:in2),title?30:21,title?0x8430918:0x8427018);
  s+=n;first=*s=='\n';if(first)title=0;if(*s)s++;
 }
 return r;}
/* a line of the window; the whole line is a button that does nothing but show the explanation of row i */
static void add_line(void*self,void*other,RV*stack,RV*row,int i,double top){
 RV b=UNDEF,f=UNDEF,res=UNDEF,far=NUM(20),place=INT(2);RV*v[1]={stack},*w[4]={&b,&f,&far,&place}; /* 20: the game's usual value, 2: to the right */
 if(!HINT(i)){add_stack(self,other,stack,row,0);set_size(self,other,row,FILL,1,PX,ROW_H);set_margin(self,other,row,0,top,0,0);return;}
 create(self,other,&b,0x8409a88,1,v);set_size(self,other,&b,FILL,1,PX,ROW_H);set_margin(self,other,&b,0,top,0,0);
 mkfun(&f,(void*)row_cb[i][6],toinst(&b));/* the hint takes its place from the button */((Script)AT(0x36be640))(self,other,&res,4,w);
 add_stack(self,other,&b,row,0);set_size(self,other,row,FILL,1,PX,ROW_H);
}
/* one setting: name on the left, < value > on the right, a gap at both edges */
static void draw_row(void*self,void*other,RV*stack,int i){
 RV row=UNDEF,box=UNDEF,none=UNDEF;int sub=KIND(i)==2;
 add_line(self,other,stack,&row,i,0);
 add_label(self,other,&row,g_hub->row[i].label,sub?TITLE_X:30,sub?230-TITLE_X:200,ROW_H,usable(i)?0x8427018:0x8457098); /* white or gray */
 RV*vb[1]={&row};create(self,other,&box,0x8406138,1,vb);
 set_size(self,other,&box,PX,240,AUTO,1);set_margin(self,other,&box,0,7,0,0);set_direction(other,&box,1);
 RV res=UNDEF,text=UNDEF,prev=UNDEF,next=UNDEF,can=UNDEF,u[4]={UNDEF,UNDEF,UNDEF,UNDEF};
 mkstr(&none,"");mkfun(&text,(void*)row_cb[i][0],self);mkfun(&prev,(void*)row_cb[i][1],self);mkfun(&next,(void*)row_cb[i][2],self);mkfun(&can,(void*)row_cb[i][3],self);
 RV*v[10]={&box,&none,&prev,&next,&text,&can, /* stack, caption, left, right, text, can it be used */ &u[0],&u[1],&u[2],&u[3]};
 FLAT=4;((Script)AT(0x25be390))(self,other,&res,10,v);FLAT=0;
}
static void draw_group(void*self,void*other,int t){for(int i=t+1;i<g_hub->count&&KIND(i)==2;i++)draw_row(self,other,&g_group[t],i);}
/* checkbox and name of a mod, with its settings below */
static void draw_title(void*self,void*other,RV*stack,int i){
 RV row=UNDEF,box=UNDEF,res=UNDEF,none=UNDEF,flip=UNDEF,on=UNDEF;
 add_line(self,other,stack,&row,i,i?16:4);
 RV*vb[1]={&row};create(self,other,&box,0x8406138,1,vb);set_size(self,other,&box,PX,TITLE_X-30,AUTO,1);set_margin(self,other,&box,30,5,0,0);set_direction(other,&box,1);
 mkstr(&none,"");mkfun(&flip,(void*)row_cb[i][5],self);mkfun(&on,(void*)row_cb[i][4],self);
 RV*v[4]={&box,&none,&flip,&on};FLAT=2;((Script)AT(0x25afbe0))(self,other,&res,4,v);FLAT=0;
 add_label(self,other,&row,g_hub->row[i].label,0,300,ROW_H,0x8430918);
 g_group[i]=(RV)UNDEF;add_stack(self,other,stack,&g_group[i],1);draw_group(self,other,i);
}
#ifdef PROBE
static void*g_win;
#endif
static RV* cb_content(void*self,void*other,RV*r,int n,RV**a){
 ret_undef(r);if(n<1)return r;
#ifdef PROBE
 g_win=self;
#endif
 for(int i=0;i<g_hub->count;i++){if(KIND(i)==1)draw_title(self,other,a[0],i);else if(title_of(i)<0)draw_row(self,other,a[0],i);}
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
static void* hook(u32 rva,void*to,int n){ /* n: length of the whole instructions at the start that cover 5 bytes; they must not use their own address */
 u8*t=B+rva,*tr=g_page+g_used,*st=tr+32;g_used+=64;u32 old;
 memcpy(tr,t,n);put_jmp(tr+n,t+n);put_jmp(st,to);
 VirtualProtect(t,5,0x40,&old);t[0]=0xe9;*(int*)(t+1)=(int)(st-(t+5));VirtualProtect(t,5,old,&old);
 FlushInstructionCache(GetCurrentProcess(),t,5);return tr;
}
static int same(u32 rva,const u8*p,int n){for(int i=0;i<n;i++)if(B[rva+i]!=p[i])return 0;return 1;}
static int mod_start(void*self); /* the mod's own part: check, load settings, hook; returns 0 if it cannot run */
static void add_row(const Row*r,int kind,const char*hint){
 if(g_hub->count==0){o_px=hook(PX,h_px,5);o_button=hook(0x381ab50,h_button,5);} /* first mod loaded: owns the button and window */
 KIND(g_hub->count)=(u8)kind;HINT(g_hub->count)=hint;g_hub->row[g_hub->count++]=*r;
}
static int supported(void){
 u32 pe=*(u32*)(B+60);if(*(u32*)(B+pe+8)!=0x6ae1d124u||*(u32*)(B+pe+24+56)!=0x9167000u)return 0;
 static const u8 m[]={0x48,0x89,0x5c,0x24,8,0x4c,0x89,0x44},c[]={0xe8},w[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74};
 return same(0x388bb80,c,1)&&(g_hub->count||(same(0x381ab50,m,8)&&same(PX,w,8))); /* already changed when another mod came first */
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
