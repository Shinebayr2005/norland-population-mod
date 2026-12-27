/* Norland Population Mod - loads as version.dll next to Norland.exe.
   Nothing on disk belonging to the game is modified; delete the DLL to uninstall. */
#define SYSTEM_DLL "version.dll"
#define MOD_FILE "population_mod"
#define FN(X) X(GetFileVersionInfoA) X(GetFileVersionInfoByHandle) X(GetFileVersionInfoExA) X(GetFileVersionInfoExW) \
 X(GetFileVersionInfoSizeA) X(GetFileVersionInfoSizeExA) X(GetFileVersionInfoSizeExW) X(GetFileVersionInfoSizeW) \
 X(GetFileVersionInfoW) X(VerFindFileA) X(VerFindFileW) X(VerInstallFileA) X(VerInstallFileW) \
 X(VerLanguageNameA) X(VerLanguageNameW) X(VerQueryValueA) X(VerQueryValueW)
#include "common.h"

typedef struct {const char*name;int n;double thr[6],pen[6];} Level;
static const Level LV[]={
 {"Peaceful",0,{0},{0}},
 {"Very easy",5,{200,250,300,350,400},{-2,-4,-6,-8,-10}},
 {"Easy",5,{150,200,250,300,350},{-3,-7,-11,-15,-20}},
 {"Normal",5,{125,150,175,200,225},{-5,-10,-15,-20,-25}},
 {"Hard",5,{100,125,150,175,200},{-5,-10,-16,-23,-30}},
 {"Very hard",5,{75,100,125,150,175},{-8,-16,-25,-35,-45}},
};
#define NLV 6
#define EASY 2
#define NORMAL 3 /* the game's own rules */
static int g_on=1,g_lv=EASY;          /* active */
static int e_lv,e_on;                    /* being edited in the window */
static void load_cfg(void){g_on=GetPrivateProfileIntA("mod","enabled",1,g_ini)!=0;
 /* 1.0 stored "level" without Peaceful, so its numbers are one lower */
 g_lv=(int)GetPrivateProfileIntA("mod","difficulty",(int)GetPrivateProfileIntA("mod","level",EASY-1,g_ini)+1,g_ini);if(g_lv<0||g_lv>=NLV)g_lv=EASY;}
static void save_cfg(void){char b[2]={(char)('0'+g_lv),0};
 int ok=WritePrivateProfileStringA("mod","enabled",g_on?"1":"0",g_ini)&WritePrivateProfileStringA("mod","difficulty",b,g_ini);
 logs(ok?"settings saved":"ERROR: settings could not be written");}

static const char* row_text(void){return LV[e_lv].name;}
static void row_step(int d){e_lv=(e_lv+NLV+d)%NLV;}
static void row_begin(void){e_lv=g_lv;}
static void row_save(void){g_lv=e_lv;save_cfg();}
static const char* on_text(void){return e_on?"On":"Off";}
static void on_step(int d){e_on=!e_on;}
static void on_begin(void){e_on=g_on;}
static void on_save(void){g_on=e_on;} /* written to the file together with the difficulty */
static const Row TITLE={"Overpopulation",on_text,on_step,on_begin,on_save},ROW={"Difficulty",row_text,row_step,row_begin,row_save};
/* shown when the pointer rests on the row: what it does, what each value means, what is different from the game */
static const char TITLE_HINT[]="Population Mod\nIn a crowded town everybody's mood drops. This mod lets you choose how strongly.\n\nOn: the Difficulty below is used.\nOff: the game's own rules.\n\nNothing else in the game is changed.",
 ROW_HINT[]="Difficulty\nHow many residents a town can hold before mood drops, and by how much.\n\nPeaceful: never drops.\nVery easy: -2 over 200 residents, down to -10 over 400.\nEasy: -3 over 150, down to -20 over 350.\nNormal: -5 over 125, down to -25 over 225. Same as the game without the mod.\nHard: -5 over 100, down to -30 over 200.\nVery hard: -8 over 75, down to -45 over 175.\n\nThe game updates this mood once a day.";

static Script o_factor,o_threshold;
static RV* h_threshold(void*self,void*other,RV*res,int argc,RV**argv){
 if(!g_on||g_lv==NORMAL)return o_threshold(self,other,res,argc,argv);
 return ret_num(res,LV[g_lv].n?LV[g_lv].thr[0]:1000000.0,0);
}
static RV* h_factor(void*self,void*other,RV*res,int argc,RV**argv){
 if(!g_on||g_lv==NORMAL)return o_factor(self,other,res,argc,argv);
 RV p=UNDEF;((Script)AT(0x45269c0))(self,other,&p,0,NULL);
 double pop=p.kind==0||p.kind==13?p.d:p.kind==7?(double)(int)p.i:p.kind==10?(double)p.i:0,out=0;
 const Level*l=&LV[g_lv];for(int i=0;i<l->n;i++)if(pop>l->thr[i])out=l->pen[i];
 return ret_num(res,out,0);
}
static int mod_start(void*self){
 static const u8 m1[]={0x48,0x89,0x5c,0x24,8,0x4c,0x89,0x44},m2[]={0x48,0x89,0x5c,0x24,8,0x48,0x89,0x74};
 if(!same(0x4526270,m1,8)||!same(0x45268d0,m2,8))return 0;
 load_cfg();o_threshold=hook(0x45268d0,h_threshold,5);o_factor=hook(0x4526270,h_factor,5);add_row(&TITLE,1,TITLE_HINT);add_row(&ROW,2,ROW_HINT);
 logs(g_on?"loaded, mod is ON":"loaded, mod is OFF");return 1;
}
