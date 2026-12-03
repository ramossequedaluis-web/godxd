#include <nds.h>
#include <nds/arm9/sound.h>
#include "gfx/caminar.h"
#include "gfx/animaciones.h"

#define SW 256
#define SH 192
#define PW 32
#define PH 56
#define WORLD 2048
#define FLOOR 160
#define NPLAT 12
#define NENEMY 5

#define BG ARGB16(1,2,5,8)
#define FAR ARGB16(1,4,9,13)
#define GROUND ARGB16(1,11,17,12)
#define TOP ARGB16(1,18,25,17)
#define STONE ARGB16(1,16,23,17)
#define WHITE ARGB16(1,31,31,29)
#define BLACK ARGB16(1,1,2,3)
#define HERO ARGB16(1,26,27,23)
#define RED ARGB16(1,28,8,9)
#define GOLD ARGB16(1,29,22,9)
#define MUSH ARGB16(1,23,12,21)
#define LEAF ARGB16(1,7,19,12)

typedef struct { int x,y,w,h; } Platform;
typedef struct { int x,y,dir,alive; } Enemy;

static const Platform plats[NPLAT] = {
 {190,128,62,8},{310,108,58,8},{430,132,76,8},{590,118,70,8},
 {735,94,64,8},{880,126,90,8},{1050,108,70,8},{1205,130,72,8},
 {1390,104,84,8},{1550,122,68,8},{1710,94,78,8},{1870,126,90,8}
};
static Enemy foes[NENEMY] = {
 {365,144,1,1},{690,144,-1,1},{1010,144,1,1},{1450,144,-1,1},{1790,144,1,1}
};
static const int foeMin[NENEMY]={330,650,970,1410,1750};
static const int foeMax[NENEMY]={410,730,1050,1490,1830};

static u16 *fb,*subfb;
static int px,py,vy,cam,face=1,onGround=1;
static int masks=5,invuln=0,attack=0,frame=0,anim=0,hurtTimer=0;
static int benchX=535,checkpoint=0,won=0;

static unsigned int worldTick=0;
#define AMBIENCE_SAMPLES 8192
static s8 forestAmbience[AMBIENCE_SAMPLES];
static s8 sfxJump[320],sfxAttack[256],sfxHurt[420],sfxEnemy[520],sfxBench[640],sfxWin[900];
static void box(int x,int y,int w,int h,u16 c);
static void clearFB(void);
static void text5(int x,int y,const char *s,u16 c);
static void makeTone(s8 *dst,int count,int period,int volume){
 for(int i=0;i<count;i++){
  int p=i%period,half=period/2;
  int wave=(p<half)?(-64+(p*128/(half?half:1))):(64-((p-half)*128/(half?half:1)));
  int env=(count-i)*volume/count;
  dst[i]=(s8)(wave*env/127);
 }
}
static void initAudio(void){
 for(int i=0;i<AMBIENCE_SAMPLES;i++){
  int a=i%251,b=i%337;
  int ta=a<125?a*8-500:500-(a-125)*8;
  int tb=b<168?b*5-420:420-(b-168)*5;
  int chirp=((i/1100)%7==0&&(i%1100)<130)?((i%1100)<65?(i%1100)*2:260-(i%1100)*2):0;
  forestAmbience[i]=(s8)((ta+tb+chirp)/42);
 }
 makeTone(sfxJump,320,34,110); makeTone(sfxAttack,256,19,100);
 makeTone(sfxHurt,420,47,115); makeTone(sfxEnemy,520,29,105);
 makeTone(sfxBench,640,73,85); makeTone(sfxWin,900,61,100);
 soundEnable();
 soundPlaySample(forestAmbience,SoundFormat_8Bit,AMBIENCE_SAMPLES,11025,26,64,true,0);
}
static void playSfx(int which){
 switch(which){
  case 0: soundPlaySample(sfxJump,SoundFormat_8Bit,sizeof(sfxJump),15000,90,64,false,0); break;
  case 1: soundPlaySample(sfxAttack,SoundFormat_8Bit,sizeof(sfxAttack),18000,85,64,false,0); break;
  case 2: soundPlaySample(sfxHurt,SoundFormat_8Bit,sizeof(sfxHurt),12000,95,64,false,0); break;
  case 3: soundPlaySample(sfxEnemy,SoundFormat_8Bit,sizeof(sfxEnemy),13000,90,64,false,0); break;
  case 4: soundPlaySample(sfxBench,SoundFormat_8Bit,sizeof(sfxBench),15000,85,64,false,0); break;
  case 5: soundPlaySample(sfxWin,SoundFormat_8Bit,sizeof(sfxWin),16000,100,64,false,0); break;
 }
}
static void loading(void){
 clearFB(); text5(86,75,"CARGANDO",WHITE); text5(48,96,"BOSQUE DE LOS SUSURROS",GOLD);
 box(38,122,180,8,STONE);
 for(int i=0;i<16;i++){box(40+i*11,124,9,4,LEAF);swiWaitForVBlank();}
}


static void box(int x,int y,int w,int h,u16 c) {
 int x0=x<0?0:x, y0=y<0?0:y;
 int x1=x+w>SW?SW:x+w, y1=y+h>SH?SH:y+h;
 for(int yy=y0;yy<y1;yy++) for(int xx=x0;xx<x1;xx++) fb[yy*256+xx]=c;
}
static void clearFB(void){ for(int i=0;i<256*192;i++) fb[i]=BG; }
static void subBox(int x,int y,int w,int h,u16 c){
 int x0=x<0?0:x,y0=y<0?0:y,x1=x+w>SW?SW:x+w,y1=y+h>SH?SH:y+h;
 for(int yy=y0;yy<y1;yy++)for(int xx=x0;xx<x1;xx++)subfb[yy*256+xx]=c;
}
static void bottomScreen(void){
 for(int i=0;i<256*192;i++)subfb[i]=ARGB16(1,1,3,7);
 subBox(8,8,240,176,STONE);subBox(10,10,236,172,BG);
 subBox(18,18,220,8,FAR);
 /* Mapa general del Bosque de los Susurros */
 subBox(22,42,212,76,BLACK);subBox(24,44,208,72,ARGB16(1,3,7,11));
 for(int i=0;i<NPLAT;i++){
  int mx=25+(plats[i].x*198)/WORLD;
  int my=105-(plats[i].y/3);
  if(my<50)my=50;if(my>108)my=108;
  subBox(mx,my,5,2,STONE);
 }
 for(int i=0;i<NENEMY;i++)if(foes[i].alive){
  int ex=25+(foes[i].x*198)/WORLD;subBox(ex,112,3,3,RED);
 }
 int playerX=25+(px*198)/WORLD;subBox(playerX-2,109,7,6,GOLD);
 subBox(22,132,212,2,TOP);
 /* Máscaras y reserva de alma */
 for(int i=0;i<5;i++){
  u16 col=i<masks?WHITE:STONE;
  subBox(26+i*18,146,10,9,col);subBox(29+i*18,143,4,3,col);
 }
 subBox(132,147,96,8,BLACK);subBox(134,149,checkpoint?70:42,4,GOLD);
 subBox(22,166,212,1,FAR);
 /* Icono de banco y estado de exploración */
 subBox(24,174,8,4,checkpoint?GOLD:STONE);
 subBox(37,174,playerX>25?playerX-25:0,3,LEAF);
}
static void text5(int x,int y,const char *s,u16 c) {
 static const unsigned char g[26][5]={
 {126,17,17,17,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
 {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
 {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
 {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
 {62,65,81,33,94},{127,9,25,41,70},{70,73,73,73,49},{1,1,127,1,1},
 {63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},
 {7,8,112,8,7},{97,81,73,69,67}};
 while(*s){ char ch=*s++; if(ch==' '){x+=6;continue;}
  if(ch>='A'&&ch<='Z'){int n=ch-'A';for(int col=0;col<5;col++)for(int row=0;row<7;row++)if(g[n][col]&(1<<row))box(x+col,y+row,1,1,c);}
  x+=6;
 }
}
static int hit(int ax,int ay,int aw,int ah,int bx,int by,int bw,int bh){
 return ax<bx+bw&&ax+aw>bx&&ay<by+bh&&ay+ah>by;
}
static void background(void){
 clearFB();
 for(int i=0;i<10;i++){int x=(i*83-cam/3)%300;if(x< -40)x+=300;box(x,38+(i%3)*12,32,3,FAR);box(x+5,41+(i%3)*12,3,20,FAR);}
 for(int wx=20;wx<WORLD;wx+=145){int x=wx-cam;if(x< -35||x>SW+20)continue;
  box(x+10,48,8,112,FAR);box(x,65,28,5,FAR);box(x-4,55,14,4,FAR);box(x+16,78,17,4,FAR);}
 box(0,FLOOR,SW,SH-FLOOR,GROUND);box(0,FLOOR,SW,3,TOP);
 for(int i=0;i<NPLAT;i++){int x=plats[i].x-cam;if(x> -100&&x<SW+100){box(x,plats[i].y,plats[i].w,plats[i].h,STONE);box(x,plats[i].y,plats[i].w,2,TOP);}}
 for(int wx=95;wx<WORLD;wx+=230){int x=wx-cam;if(x> -20&&x<SW+20){box(x,148,3,12,LEAF);box(x-5,144,13,5,MUSH);box(x-2,142,7,2,GOLD);}}
 for(int i=0;i<9;i++){int fx=(i*37+(int)(worldTick/2)%290-cam/5)%290;if(fx<0)fx+=290;int fy=42+(i*19)%82+(int)((worldTick+i*7)%9==0);box(fx,fy,2,2,(worldTick/12+i)%3?GOLD:WHITE);}
}
static void player(void){
 int x=px-cam;if(invuln>0&&(invuln&4))return;
 const u16 *spr=caminar[frame%CAMINAR_FRAMES];
 if(hurtTimer>0) spr=anim_dano[(worldTick/3)%DANO_FRAMES];
 else if(attack>0) spr=anim_ataque[((10-attack)/2)%ATAQUE_FRAMES];
 else if(!onGround) spr=anim_salto[(worldTick/4)%SALTO_FRAMES];
 for(int y=0;y<ANIM_H;y++)for(int x0=0;x0<ANIM_W;x0++){
  int col=face?x0:ANIM_W-1-x0;u16 p=spr[y*ANIM_W+col];
  if(p)box(x+x0,py+y,1,1,p);
 }
}
static void drawFoes(void){
 for(int i=0;i<NENEMY;i++)if(foes[i].alive){int x=foes[i].x-cam;if(x> -24&&x<SW+24){box(x+3,151,20,5,BLACK);box(x+6,145,14,12,RED);box(x+8,148,3,3,WHITE);box(x+16,148,3,3,WHITE);
  if((worldTick/9+i)%2){box(x+4,157,7,2,BLACK);box(x+16,157,7,2,BLACK);}else{box(x+7,157,3,2,BLACK);box(x+18,157,3,2,BLACK);}}}
}
static void hud(void){
 text5(6,6,"BOSQUE DE LOS SUSURROS",WHITE);
 for(int i=0;i<5;i++){u16 c=i<masks?WHITE:BLACK;box(8+i*13,21,9,7,c);box(10+i*13,19,5,2,c);}
 if(won)text5(76,82,"NIVEL COMPLETO",GOLD);
}
static void render(void){
 background();
 int bx=benchX-cam;if(bx> -40&&bx<SW+40){box(bx,143,36,5,GOLD);box(bx+4,148,4,12,BLACK);box(bx+28,148,4,12,BLACK);box(bx+12,137,12,6,WHITE);}
 drawFoes();player();hud();bottomScreen();
}
static void title(void){
 clearFB();box(0,130,SW,62,GROUND);
 for(int i=0;i<6;i++){box(18+i*42,70+(i%3)*10,5,60,FAR);box(10+i*42,78+(i%3)*10,22,4,FAR);}
 text5(86,42,"HOLLOW NIGHTDS",WHITE);
 text5(53,62,"FAN PORT PARA NINTENDO DS",GOLD);
 text5(68,104,"BOSQUE DE LOS SUSURROS",WHITE);
 text5(73,154,"A SALTA B GOLPEA",WHITE);text5(73,174,"PULSA START",GOLD);
 while(1){scanKeys();if(keysDown()&KEY_START){playSfx(4);break;}swiWaitForVBlank();}
}
static void respawn(void){px=checkpoint?benchX:36;py=FLOOR-PH;vy=0;masks=5;invuln=70;}

int main(void){
 lcdMainOnTop();
 videoSetMode(MODE_5_2D | DISPLAY_BG2_ACTIVE);
 vramSetBankA(VRAM_A_MAIN_BG);
 bgInit(2,BgType_Bmp16,BgSize_B16_256x256,0,0);
 bgShow(2);
 bgSetPriority(2,0);
 fb=bgGetGfxPtr(2);
 videoSetModeSub(MODE_5_2D | DISPLAY_BG2_ACTIVE);
 vramSetBankC(VRAM_C_SUB_BG);
 bgInitSub(2,BgType_Bmp16,BgSize_B16_256x256,0,0);
 REG_DISPCNT_SUB |= DISPLAY_BG2_ACTIVE;
 subfb=bgGetGfxPtr(2);
 initAudio();loading();title();px=36;py=FLOOR-PH;
 while(pmMainLoop()){
  scanKeys();int held=keysHeld(),down=keysDown();
  if(won){if(down&KEY_START){won=0;px=36;cam=0;for(int i=0;i<NENEMY;i++)foes[i].alive=1;}render();swiWaitForVBlank();continue;}
  int oldX=px;
  if(held&KEY_LEFT){px-=2;face=0;}if(held&KEY_RIGHT){px+=2;face=1;}
  if(px<0)px=0;if(px>WORLD-PW)px=WORLD-PW;
  if((down&KEY_A)&&onGround){vy=-10;onGround=0;playSfx(0);}
  if((down&KEY_B)&&!attack){attack=10;playSfx(1);}if(attack)attack--;
  vy++;if(vy>8)vy=8;int nextY=py+vy;onGround=0;
  if(vy>=0)for(int i=0;i<NPLAT;i++)if(px+PW>plats[i].x&&px<plats[i].x+plats[i].w&&py+PH<=plats[i].y+4&&nextY+PH>=plats[i].y){nextY=plats[i].y-PH;vy=0;onGround=1;break;}
  if(nextY+PH>=FLOOR){nextY=FLOOR-PH;vy=0;onGround=1;}py=nextY;
  for(int i=0;i<NENEMY;i++)if(foes[i].alive){
   Enemy *e=&foes[i];e->x+=e->dir;if(e->x<foeMin[i]||e->x>foeMax[i])e->dir=-e->dir;
   if(attack&&hit(face?px+24:px-20,py+27,28,28,e->x,144,26,20)){e->alive=0;playSfx(3);}
   if(!invuln&&hit(px+5,py+8,PW-10,PH-8,e->x,144,26,20)){masks--;invuln=70;hurtTimer=18;vy=-5;playSfx(2);if(masks<=0)respawn();}
  }
  if((held&KEY_UP)&&px>benchX-55&&px<benchX+45&&onGround&&!checkpoint){checkpoint=1;playSfx(4);}
  cam=px-112;if(cam<0)cam=0;if(cam>WORLD-SW)cam=WORLD-SW;
  if(px>WORLD-90&&!won){won=1;playSfx(5);}
  if(invuln)invuln--;if(hurtTimer)hurtTimer--;
  if(px!=oldX&&onGround&&attack==0&&hurtTimer==0){if(++anim>7){anim=0;frame=(frame+1)%CAMINAR_FRAMES;}}else if(onGround&&attack==0&&hurtTimer==0){frame=0;}
  worldTick++;render();swiWaitForVBlank();
 }
 return 0;
}
