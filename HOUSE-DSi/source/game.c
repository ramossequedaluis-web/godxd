#include <stdio.h>
#include <string.h>
#include "game.h"
#include "save.h"

#define W 256
#define H 192
#define FLOOR_Y 158
#define COL(r,g,b) ((u16)(BIT(15) | RGB15((r),(g),(b))))

static u16 room_cache[W * H];
static bool room_ready = false;
static bool ui_dirty = true;
static uint8_t shown_minute = 255;
static uint8_t shown_hour = 255;
static GameState shown_state = (GameState)-1;
static uint16_t shown_room = 0xFFFF;
static int shown_selection = -99;
static bool shown_diary = false;

static inline void px(int x, int y, u16 c) {
    if ((unsigned)x < W && (unsigned)y < H) g_top_pixels[y * 256 + x] = c;
}

static void rect(int x, int y, int w, int h, u16 c) {
    if (w <= 0 || h <= 0) return;
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
    int x1 = x + w > W ? W : x + w, y1 = y + h > H ? H : y + h;
    for (int yy = y0; yy < y1; yy++) {
        u16 *p = g_top_pixels + yy * 256 + x0;
        for (int xx = x0; xx < x1; xx++) *p++ = c;
    }
}

static void hline(int x, int y, int w, u16 c) { rect(x, y, w, 1, c); }
static void vline(int x, int y, int h, u16 c) { rect(x, y, 1, h, c); }

static inline void bpx(int x,int y,u16 c) {
    if((unsigned)x<256 && (unsigned)y<192) g_bottom_pixels[y*256+x]=c;
}
static void brect(int x,int y,int w,int h,u16 c) {
    if(w<=0||h<=0)return;
    int x0=x<0?0:x, y0=y<0?0:y, x1=x+w>256?256:x+w, y1=y+h>192?192:y+h;
    for(int yy=y0;yy<y1;yy++) {
        u16 *p=g_bottom_pixels+yy*256+x0;
        for(int xx=x0;xx<x1;xx++)*p++=c;
    }
}
static void bhline(int x,int y,int w,u16 c){brect(x,y,w,1,c);}
static void bvline(int x,int y,int h,u16 c){brect(x,y,1,h,c);}
static void draw_clock_widget(int cx,int cy,int radius) {
    u16 rim=COL(13,10,10), face=COL(5,4,7), mark=COL(15,12,10), hand=COL(13,3,4);
    for(int y=-radius;y<=radius;y++)for(int x=-radius;x<=radius;x++) {
        int d=x*x+y*y;
        if(d<=radius*radius && d>=(radius-3)*(radius-3)) bpx(cx+x,cy+y,rim);
        else if(d<(radius-3)*(radius-3)) bpx(cx+x,cy+y,face);
    }
    for(int i=0;i<12;i++) {
        int x=0,y=0;
        if(i==0){x=0;y=-radius+6;} else if(i==3){x=radius-6;y=0;}
        else if(i==6){x=0;y=radius-6;} else if(i==9){x=-radius+6;y=0;}
        else if(i==1){x=radius/2;y=-radius/2;} else if(i==2){x=radius/2+2;y=-radius/3;}
        else if(i==4){x=radius/2;y=radius/2;} else if(i==5){x=radius/3;y=radius/2+2;}
        else if(i==7){x=-radius/2;y=radius/2;} else if(i==8){x=-radius/2-2;y=radius/3;}
        else if(i==10){x=-radius/2;y=-radius/2;} else {x=-radius/3;y=-radius/2-2;}
        bpx(cx+x,cy+y,mark);
    }
    int minute=g_game.clock.minute, hour=g_game.clock.hour%12;
    int hx=(hour>=3&&hour<9)?(hour<6?5:-5):0;
    int hy=(hour<3||hour>=9)?(hour<6?-10:10):0;
    bhline(cx-1,cy+hy,3,hand); bvline(cx+hx,cy-1,3,hand);
    bpx(cx,cy,COL(15,13,11));
}
static void draw_item_icon(int x,int y,int item) {
    u16 edge=COL(2,2,4), light=COL(14,11,9), red=COL(12,3,4), blue=COL(5,9,13);
    switch(item) {
        case ITEM_KEYS:
            bhline(x+8,y+13,17,light); bvline(x+8,y+10,7,light);
            bvline(x+20,y+13,6,light); bvline(x+24,y+13,5,light);
            bpx(x+8,y+9,red); break;
        case ITEM_MILK:
            brect(x+12,y+5,12,20,light); brect(x+15,y+2,6,4,red);
            bhline(x+14,y+11,8,blue); break;
        case ITEM_BOWLING_BALL:
            brect(x+9,y+7,18,18,blue); bpx(x+14,y+12,light);
            bpx(x+20,y+11,light); bpx(x+18,y+18,edge); break;
        default:
            brect(x+10,y+8,16,16,edge); brect(x+13,y+11,10,10,light);
            bpx(x+17,y+15,red); break;
    }
}
static void draw_inventory_slot(int index) {
    int x=7+(index%4)*45, y=39+(index/4)*35;
    u16 border=COL(11,8,9), inside=COL(4,3,6), selected=COL(14,3,4);
    brect(x,y,41,31,border); brect(x+2,y+2,37,27,inside);
    if(g_game.inventory.selected==index) {
        brect(x,y,41,2,selected); brect(x,y+29,41,2,selected);
        brect(x,y,2,31,selected); brect(x+39,y,2,31,selected);
    }
    if(index<g_game.inventory.count) draw_item_icon(x+7,y+2,g_game.inventory.items[index]);
    else {
        brect(x+17,y+12,7,7,COL(7,6,8));
        bpx(x+19,y+14,COL(12,9,10));
    }
}
static void draw_bottom_ui(void) {
    u16 bg=COL(2,2,5), panel=COL(6,4,8), trim=COL(12,8,9), muted=COL(8,6,9);
    brect(0,0,256,192,bg);
    brect(4,4,248,184,trim); brect(6,6,244,180,panel);
    if(g_game.state==STATE_LOADING) {
        // Pantalla gráfica de transición: caracol y rastro, sin tipografía.
        brect(70,144,116,2,muted);
        brect(91,103,48,31,COL(12,8,9)); brect(99,94,36,39,COL(14,10,10));
        brect(108,103,19,21,COL(5,4,7)); brect(112,107,11,13,COL(15,12,11));
        brect(136,119,32,17,COL(13,9,10)); brect(157,110,9,13,COL(13,9,10));
        bvline(157,100,12,trim); bvline(168,102,10,trim);
        bpx(157,98,trim); bpx(168,100,trim); bpx(164,115,bg);
        for(int i=0;i<4;i++) brect(79+i*9,151,4,2,((g_game.scene_timer/6+i)&1)?trim:muted);
        return;
    }
    if(g_game.state==STATE_INTRO) {
        // Panel ilustrado del dormitorio y la cama.
        brect(19,26,218,140,COL(3,3,7)); brect(25,32,206,128,COL(9,6,10));
        brect(42,47,172,96,COL(5,4,8)); brect(48,53,160,84,COL(12,8,10));
        brect(58,61,144,18,COL(14,11,11)); brect(58,82,144,52,COL(7,5,9));
        brect(66,82,128,4,trim);
        if(g_game.scene_timer<80) {
            brect(108,83,39,23,COL(3,2,5)); brect(114,79,25,19,COL(13,9,9));
            brect(109,77,7,8,COL(2,2,4)); brect(137,77,7,8,COL(2,2,4));
        } else if(g_game.scene_timer<155) {
            brect(111,68,30,48,COL(2,2,4)); brect(116,72,22,39,COL(13,9,9));
            brect(105,106,45,12,COL(6,4,8));
        } else {
            brect(116,65,22,54,COL(2,2,4)); brect(120,68,14,47,COL(13,9,9));
            brect(108,113,39,7,COL(5,4,8));
        }
        draw_clock_widget(215,151,19);
        return;
    }
    if(g_game.state==STATE_TITLE) {
        // Menú ilustrado: emblema de casa y botones representados por iconos.
        brect(92,23,72,4,trim); brect(78,27,100,4,trim);
        brect(91,31,74,48,COL(3,2,5)); brect(99,39,58,40,COL(10,5,8));
        brect(111,50,34,29,COL(3,2,5)); brect(119,57,18,22,COL(14,8,8));
        brect(113,87,30,5,trim);
        for(int i=0;i<3;i++) {
            int yy=108+i*22;
            brect(45,yy,166,17,COL(12,8,9)); brect(48,yy+2,160,13,COL(4,3,6));
            if(i==0){brect(60,yy+5,3,7,trim); brect(63,yy+3,3,11,trim);}
            else if(i==1){brect(59,yy+5,12,7,muted); bpx(65,yy+8,trim);}
            else {brect(60,yy+4,10,9,muted); bpx(63,yy+7,trim);}
        }
        return;
    }
    if(g_game.state==STATE_TIME_RESET) {
        draw_clock_widget(128,86,45);
        brect(126,39,4,34,COL(2,2,5)); brect(127,84,3,29,COL(13,3,4));
        brect(91,143,74,4,trim); brect(102,151,52,3,muted);
        return;
    }
    if(g_game.diary_open) {
        // Diario como objeto ilustrado, sin renglones de texto.
        brect(38,29,180,132,COL(2,2,4)); brect(43,33,83,124,COL(13,10,9));
        brect(130,33,83,124,COL(11,8,9)); bvline(127,33,124,COL(4,3,6));
        for(int i=0;i<6;i++) {
            bhline(53,51+i*15,61,COL(8,7,8));
            bhline(140,51+i*15,60,COL(7,6,8));
        }
        brect(119,36,8,116,COL(5,3,6));
        return;
    }
    // HUD gráfico: inventario en la pantalla inferior y reloj analógico.
    brect(8,9,174,20,COL(3,2,5)); brect(11,12,168,14,COL(10,7,9));
    brect(17,16,14,7,COL(3,2,5)); brect(21,11,6,5,trim);
    for(int i=0;i<16;i++) draw_inventory_slot(i);
    brect(190,32,57,124,COL(3,2,5)); brect(193,35,51,118,COL(10,7,9));
    draw_clock_widget(218,91,31);
    // Indicadores gráficos de los cuatro miembros de la familia.
    for(int i=0;i<4;i++) {
        int x=194+i*13;
        brect(x,145,10,13,COL(3,2,5));
        bool alive=(i==0?g_game.family.lisa.alive:i==1?g_game.family.melody.alive:i==2?g_game.family.james.alive:g_game.family.neighbor.alive);
        brect(x+2,147,6,8,alive?COL(12,9,8):COL(5,3,5));
        bpx(x+4,149,alive?COL(14,11,10):COL(2,2,4));
    }
}

static void draw_window(void) {
    const u16 black=COL(1,1,3), night=COL(3,5,11), moon=COL(13,13,12);
    rect(18,29,65,75,black);
    rect(22,33,57,67,COL(8,4,7));
    rect(26,37,49,59,night);
    // Luna y estrellas en píxeles deliberados.
    rect(59,43,9,9,moon); rect(64,40,7,9,night);
    px(36,47,COL(13,13,11)); px(44,57,COL(12,12,10));
    px(72,69,COL(13,13,11)); px(34,79,COL(12,12,10));
    rect(49,37,2,59,COL(5,3,5)); rect(26,65,49,2,COL(5,3,5));
    rect(14,26,7,81,COL(8,2,4)); rect(80,26,7,81,COL(8,2,4));
    rect(12,24,10,5,COL(12,4,5)); rect(79,24,10,5,COL(12,4,5));
    rect(14,105,73,4,COL(2,1,3));
}

static void draw_picture(void) {
    rect(112,31,43,38,COL(1,1,3));
    rect(115,34,37,32,COL(10,6,5));
    rect(118,37,31,26,COL(2,2,5));
    // Silueta familiar en un retrato antiguo.
    rect(123,43,8,10,COL(12,9,8)); rect(136,41,8,12,COL(11,8,7));
    rect(121,53,13,7,COL(5,3,5)); rect(134,53,13,7,COL(4,3,5));
    hline(115,35,37,COL(14,9,5)); hline(115,64,37,COL(5,2,3));
}

static void draw_living_room(void) {
    const u16 wall=COL(7,5,8), floor=COL(5,4,6), dark=COL(2,2,4);
    rect(0,0,W,H,wall);
    // Escenario lateral: pared continua, zoclo y suelo horizontal.
    rect(0,0,256,132,COL(8,5,9));
    for(int y=8;y<126;y+=24) hline(0,y,256,COL(9,6,10));
    rect(0,128,256,8,COL(13,8,9));
    rect(0,136,256,56,floor);
    for(int x=0;x<256;x+=32) vline(x,137,55,COL(7,5,7));
    hline(0,165,256,COL(3,2,4));
    // Ventana al fondo, vista frontal.
    rect(20,25,62,69,dark); rect(24,29,54,61,COL(3,6,12));
    rect(49,29,4,61,COL(8,5,8)); hline(24,58,54,COL(8,5,8));
    px(64,40,COL(15,14,11)); px(35,73,COL(13,13,12));
    // Retrato colgado.
    rect(111,19,43,48,dark); rect(115,23,35,40,COL(12,8,7));
    rect(119,27,27,31,COL(3,2,5));
    rect(124,31,7,10,COL(13,9,8)); rect(136,30,7,11,COL(12,8,8));
    rect(122,43,12,11,COL(5,3,5)); rect(135,42,12,12,COL(4,3,5));
    hline(115,23,35,COL(14,10,7));
    // Sofá de frente, con respaldo, brazos y cojines.
    rect(19,91,91,43,dark); rect(24,82,81,31,COL(12,7,9));
    rect(29,88,71,38,COL(10,6,8));
    rect(33,92,29,26,COL(14,9,10)); rect(66,92,29,26,COL(13,8,9));
    rect(15,104,12,29,COL(7,4,6)); rect(102,104,12,29,COL(7,4,6));
    // Mesa baja y alfombra.
    rect(119,120,88,8,COL(3,2,4)); rect(126,106,74,18,COL(11,7,8));
    rect(132,110,62,10,COL(14,9,8));
    // Aparador y lámpara.
    rect(210,79,33,57,dark); rect(214,84,25,48,COL(10,5,7));
    hline(214,106,25,COL(15,9,8)); rect(222,92,5,4,COL(14,10,7));
    rect(177,75,17,8,COL(14,10,6)); rect(182,83,7,16,COL(8,5,4));
    // Puerta de salida al extremo derecho.
    rect(235,61,21,75,dark); rect(239,65,15,71,COL(8,4,7));
    rect(249,99,3,3,COL(14,10,6));
}

static void draw_kitchen(void) {
    const u16 dark=COL(2,2,4);
    rect(0,0,W,H,COL(8,6,8));
    // Cocina lateral con pared y suelo en un único plano horizontal.
    rect(0,0,256,130,COL(7,5,8));
    for(int y=12;y<126;y+=24) hline(0,y,256,COL(9,6,9));
    rect(0,128,256,8,COL(14,9,9)); rect(0,136,256,56,COL(8,6,7));
    for(int x=0;x<256;x+=32) vline(x,137,55,COL(5,4,6));
    // Gabinetes altos y campana.
    rect(17,24,61,52,dark); rect(21,28,53,44,COL(12,9,9));
    vline(47,29,42,COL(5,4,6)); rect(92,19,65,18,dark);
    rect(97,23,55,10,COL(12,9,9));
    // Encimera y fregadero de frente.
    rect(10,82,236,13,dark); rect(14,78,228,8,COL(14,12,11));
    rect(26,80,48,5,COL(5,7,9)); rect(42,73,15,8,COL(11,12,12));
    // Estufa con cuatro quemadores.
    rect(91,42,56,37,dark); rect(96,47,46,27,COL(12,10,10));
    for(int yy=0;yy<2;yy++)for(int xx=0;xx<2;xx++){
        rect(102+xx*20,51+yy*11,10,7,COL(3,3,5));
        rect(105+xx*20,53+yy*11,4,3,COL(9,8,8));
    }
    // Refrigerador frontal.
    rect(183,17,53,118,dark); rect(188,22,43,108,COL(13,13,13));
    hline(188,76,43,COL(4,4,6)); vline(222,31,33,COL(4,4,6));
    // Mesa y sillas al frente.
    rect(89,116,83,7,dark); rect(96,105,69,13,COL(12,8,8));
    rect(102,108,57,6,COL(14,9,8));
    rect(79,122,8,24,COL(6,4,6)); rect(174,122,8,24,COL(6,4,6));
    // Puerta de paso.
    rect(0,54,13,82,dark); rect(3,58,8,74,COL(9,5,7));
}

static const char *tabby_pixels[28] = {
".......KKKKKK.......",
".....KKKKKKKKKK.....",
"....KKKKKKKKKKKK....",
"...KKKKKKKKKKKKKK...",
"..KKKKKKKKKKKKKKKK..",
"..KKKKSSSSSSSSKKKK..",
".KKKSSSSSSSSSSSSKKK.",
".KKKSSSSSESSSSSSSKKK.",
".KKKSSSSSSSSSSSSSKKK.",
"..KKKSSSSSSSSSSSKKK..",
"...KKKKSSSSSSKKKK....",
".....KKKKKKKKKK......",
"......KKRRKK..........",
".....KKRRRRKK.........",
"....KKDDDDDDKK........",
"...KKDDDDDDDDKK.......",
"...KDDDDDDDDDDK.......",
"..KKDDDDDDDDDDKK......",
"..KKDDDDDDDDDDKK......",
"..KKDDDDDDDDDDKK......",
"...KDDDDDDDDDDK.......",
"...KDDDDDDDDDDK.......",
"...KKWW....WWKK.......",
"...KKWW....WWKK.......",
"....KKK....KKK........",
"....KBB....BBK........",
"....KKK....KKK........",
"......................"
};

static void draw_tabby(int x, int y, int frame) {
    const u16 outline=COL(2,2,4), skin=COL(14,10,9), dress=COL(5,5,9);
    const u16 red=COL(13,2,3), white=COL(14,13,12), black=COL(1,1,2);
    for(int py=0;py<28;py++) {
        for(int pxl=0;pxl<22 && tabby_pixels[py][pxl] != '\0';pxl++) {
            char c=tabby_pixels[py][pxl];
            u16 color=0;
            switch(c) {
                case 'K': color=outline; break;
                case 'S': color=skin; break;
                case 'D': color=dress; break;
                case 'R': color=red; break;
                case 'W': color=white; break;
                case 'B': color=black; break;
                case 'E': color=black; break;
                default: break;
            }
            if(color) px(x+pxl,y+py,color);
        }
    }
    // Ojos y pequeños cambios de pose en los pies.
    px(x+8,y+8,black); px(x+15,y+8,black);
    if(frame) {
        rect(x+5,y+22,4,3,outline); rect(x+14,y+23,4,2,outline);
    }
    // Sombra de contacto.
    rect(x+3,y+27,17,2,COL(3,2,4));
}

static void draw_title_scene(void) {
    rect(0,0,W,H,COL(1,1,3));
    rect(0,137,W,55,COL(3,2,5));
    // Casa en silueta.
    rect(42,70,172,92,COL(2,1,4)); rect(29,66,198,12,COL(2,1,4));
    rect(56,48,144,22,COL(2,1,4));
    rect(74,92,31,42,COL(8,2,4)); rect(150,88,28,31,COL(6,6,10));
    rect(158,96,10,10,COL(13,10,6));
    draw_tabby(117,123,0);
}


static void draw_bedroom_scene(void) {
    rect(0,0,W,H,COL(6,4,8));
    // Dormitorio lateral: pared plana, piso horizontal y cama de perfil.
    rect(0,0,256,132,COL(8,5,9));
    for(int y=10;y<126;y+=24) hline(0,y,256,COL(9,6,10));
    rect(0,128,256,8,COL(14,8,9)); rect(0,136,256,56,COL(7,5,8));
    for(int x=0;x<256;x+=32) vline(x,137,55,COL(5,3,6));
    // Ventana nocturna en la pared.
    rect(192,15,48,67,COL(2,2,4)); rect(197,20,38,57,COL(3,6,12));
    rect(215,20,2,57,COL(9,6,9)); hline(197,47,38,COL(9,6,9));
    px(226,29,COL(15,14,12)); px(204,62,COL(13,13,12));
    // Cuadro en pared.
    rect(24,21,38,45,COL(2,2,4)); rect(28,25,30,37,COL(12,8,8));
    rect(32,29,22,29,COL(3,2,5)); rect(37,34,7,9,COL(13,9,8));
    // Cabecera, colchón, almohada y colcha.
    rect(59,77,12,69,COL(2,2,4)); rect(70,90,119,43,COL(2,2,4));
    rect(72,83,111,43,COL(12,8,10)); rect(77,87,101,34,COL(7,5,10));
    rect(79,88,35,18,COL(14,12,12)); rect(78,108,102,14,COL(8,5,10));
    hline(78,107,102,COL(15,10,12));
    // Patas visibles y mesita.
    rect(76,125,7,13,COL(3,2,4)); rect(174,125,7,13,COL(3,2,4));
    rect(17,91,34,45,COL(3,2,4)); rect(21,95,26,37,COL(11,6,7));
    rect(29,83,13,9,COL(14,10,7)); rect(33,86,5,4,COL(8,5,5));
    // Alfombra.
    rect(64,145,139,19,COL(4,3,6)); rect(70,149,127,11,COL(10,6,9));
}

static void draw_sleeping_tabby(int phase) {
    // Pose acostada; luego se incorpora y finalmente se pone de pie.
    if(phase<80) {
        rect(105,91,49,21,COL(2,2,4));
        rect(110,87,34,18,COL(5,5,9));
        rect(108,84,22,17,COL(13,9,8));
        rect(105,83,7,8,COL(2,2,4)); rect(126,83,7,8,COL(2,2,4));
        rect(113,90,3,2,COL(1,1,2));
        rect(136,91,17,15,COL(5,5,9));
    } else if(phase<155) {
        draw_tabby(116,83,0);
        rect(109,105,39,12,COL(8,5,10));
    } else {
        draw_tabby(116,phase<205?79:72,(phase/8)&1);
        if(phase>=205) {
            rect(106,151,44,4,COL(3,2,4));
        }
    }
}
static void draw_loading_snail(void) {
    rect(0,0,W,H,COL(1,1,3));
    // Caracol pixel art original para las transiciones de HOUSE DSi.
    rect(69,126,119,3,COL(5,4,7));
    rect(90,94,59,34,COL(11,7,9));
    rect(98,87,43,40,COL(13,9,10));
    rect(108,96,22,22,COL(6,4,8));
    rect(112,100,14,14,COL(14,10,11));
    rect(117,104,4,4,COL(6,4,8));
    rect(143,112,29,15,COL(12,9,10));
    rect(160,105,8,12,COL(12,9,10));
    px(165,108,COL(1,1,2)); px(170,114,COL(1,1,2));
    rect(148,126,5,8,COL(7,5,7)); rect(165,126,5,8,COL(7,5,7));
    // Antenas.
    vline(158,96,12,COL(12,9,10)); vline(169,98,10,COL(12,9,10));
    px(157,94,COL(14,12,11)); px(169,96,COL(14,12,11));
    // Pequeños pasos del caracol.
    if((g_game.scene_timer/7)&1) px(77,123,COL(8,6,9));
    else px(82,123,COL(8,6,9));
    draw_bottom_ui();
}
static void draw_intro_scene(void) {
    draw_bedroom_scene();
    draw_sleeping_tabby(g_game.scene_timer);
    draw_bottom_ui();
}

static void build_room(void) {
    if(g_game.current_room==0) draw_living_room();
    else draw_kitchen();
    memcpy(room_cache,g_top_pixels,sizeof(room_cache));
    room_ready=true;
}

static void restore_player(int x, int y) {
    int left=x-2, right=x+24;
    if(left<0) left=0;
    if(right>W) right=W;
    int top=y-2, bottom=y+31;
    if(top<0) top=0;
    if(bottom>H) bottom=H;
    for(int yy=top;yy<bottom;yy++) {
        memcpy(&g_top_pixels[yy*W+left],&room_cache[yy*W+left],
               (size_t)(right-left)*sizeof(u16));
    }
}

void Game_Init(void) {
    memset(&g_game,0,sizeof(g_game));
    Save_Init();
    g_game.state=STATE_TITLE;
    g_game.clock.hour=20;
    g_game.inventory.selected=-1;
    g_game.family.lisa.alive=true; g_game.family.melody.alive=true;
    g_game.family.james.alive=true; g_game.family.neighbor.alive=true;
    room_ready=false; ui_dirty=true; shown_state=(GameState)-1;
}

void Game_StartNewRun(void) {
    g_game.state=STATE_LOADING; g_game.clock.hour=20; g_game.clock.minute=0;
    g_game.clock.frame_counter=0; g_game.clock.frozen=false; g_game.current_room=0;
    g_game.player_x=112; g_game.player_y=143; g_game.walk_frame=0; g_game.diary_open=false;
    g_game.scene_timer=0; g_game.loading_target_room=0; g_game.loading_to_intro=true;
    g_game.inventory.count=0; g_game.inventory.selected=-1;
    memset(&g_game.endings,0,sizeof(g_game.endings));
    g_game.family.lisa.alive=true; g_game.family.melody.alive=true;
    g_game.family.james.alive=true; g_game.family.neighbor.alive=true;
    room_ready=false; ui_dirty=true; shown_state=(GameState)-1;
}

void Game_UpdateClock(void) {
    if(g_game.clock.frozen)return;
    if(++g_game.clock.frame_counter<HOUSE_FRAMES_PER_MINUTE)return;
    g_game.clock.frame_counter=0;
    if(++g_game.clock.minute>=60) {
        g_game.clock.minute=0;
        if(++g_game.clock.hour>=24) {
            g_game.clock.hour=0; g_game.state=STATE_TIME_RESET;
            room_ready=false; ui_dirty=true;
        }
    }
    ui_dirty=true;
}

void Game_HandleTouch(void) {
    if(!(keysDown()&KEY_TOUCH))return;
    touchPosition t; touchRead(&t);
    for(int i=0;i<g_game.inventory.count;i++) {
        int x=7+(i%4)*45, y=39+(i/4)*35;
        if(t.px>=x&&t.px<x+41&&t.py>=y&&t.py<y+31) {
            if(g_game.inventory.selected!=i) {
                g_game.inventory.selected=(int8_t)i; ui_dirty=true;
            }
            break;
        }
    }
}

void Game_Update(void) {
    int down=keysDown(), held=keysHeld();
    if(g_game.state==STATE_TITLE) {
        if(down&(KEY_START|KEY_A)) {
            Game_StartNewRun();
        } else if((down&KEY_B) && Save_Load(&g_game)) {
            room_ready=false;
            ui_dirty=true;
            shown_state=(GameState)-1;
        }
        return;
    }
    if(g_game.state==STATE_LOADING) {
        if(++g_game.scene_timer>=42) {
            g_game.scene_timer=0;
            if(g_game.loading_to_intro) {
                g_game.state=STATE_INTRO;
            } else {
                g_game.current_room=g_game.loading_target_room;
                g_game.state=STATE_GAMEPLAY;
                room_ready=false;
                Save_Write(&g_game);
            }
            ui_dirty=true;
        }
        return;
    }
    if(g_game.state==STATE_INTRO) {
        if((down&KEY_A) || ++g_game.scene_timer>=240) {
            g_game.scene_timer=0; g_game.state=STATE_GAMEPLAY; room_ready=false; ui_dirty=true;
            Save_Write(&g_game);
        }
        return;
    }
    if(g_game.state==STATE_TIME_RESET) {
        if(down&(KEY_A|KEY_START))Game_StartNewRun();
        return;
    }
    if(g_game.state!=STATE_GAMEPLAY)return;
    if(down&KEY_START) Save_Write(&g_game);
    if(down&KEY_SELECT){g_game.diary_open=!g_game.diary_open;ui_dirty=true;}
    if(down&KEY_B){if(g_game.diary_open)ui_dirty=true;g_game.diary_open=false;}
    int old_x=g_game.player_x, old_y=g_game.player_y, moved=0;
    if(held&KEY_LEFT){g_game.player_x-=1;moved=1;}
    if(held&KEY_RIGHT){g_game.player_x+=1;moved=1;}
    g_game.player_y=143;
    if(g_game.player_x<3)g_game.player_x=3;
    if(g_game.player_x>231)g_game.player_x=231;
    if(moved)g_game.walk_frame++;
    if(g_game.player_x>=228 && (down&KEY_A)) {
        g_game.loading_target_room=(g_game.current_room+1)%2; g_game.loading_to_intro=false;
        g_game.scene_timer=0; g_game.state=STATE_LOADING; g_game.player_x=18; g_game.player_y=145;
        room_ready=false; ui_dirty=true;
    } else if(g_game.player_x<=5 && (down&KEY_A)) {
        g_game.loading_target_room=(g_game.current_room+1)%2; g_game.loading_to_intro=false;
        g_game.scene_timer=0; g_game.state=STATE_LOADING; g_game.player_x=225; g_game.player_y=145;
        room_ready=false; ui_dirty=true;
    }
    if((old_x!=g_game.player_x || old_y!=g_game.player_y) && room_ready) {
        restore_player(old_x,old_y);
        draw_tabby(g_game.player_x,g_game.player_y,(g_game.walk_frame/6)&1);
    }
    Game_HandleTouch();
    uint8_t old_minute=g_game.clock.minute, old_hour=g_game.clock.hour;
    Game_UpdateClock();
    if(old_minute!=g_game.clock.minute||old_hour!=g_game.clock.hour)ui_dirty=true;
}

void Game_Draw(void) {
    if(g_game.state==STATE_LOADING) {
        draw_loading_snail(); shown_state=STATE_LOADING; ui_dirty=false;
        return;
    } else if(g_game.state==STATE_INTRO) {
        if(shown_state!=STATE_INTRO || (g_game.scene_timer%4)==0) draw_intro_scene();
        shown_state=STATE_INTRO; ui_dirty=false;
        return;
    } else if(g_game.state==STATE_TITLE) {
        if(shown_state!=STATE_TITLE) {
            draw_title_scene(); room_ready=false; shown_state=STATE_TITLE; ui_dirty=true;
        }
    } else if(g_game.state==STATE_TIME_RESET) {
        if(shown_state!=STATE_TIME_RESET) {
            rect(0,0,W,H,COL(1,1,3));
            rect(38,55,180,82,COL(3,2,5));
            rect(48,65,160,3,COL(8,2,4));
            shown_state=STATE_TIME_RESET; room_ready=false; ui_dirty=true;
        }
    } else {
        if(!room_ready||shown_state!=STATE_GAMEPLAY||shown_room!=g_game.current_room) {
            build_room();
            draw_tabby(g_game.player_x,g_game.player_y,0);
            shown_state=STATE_GAMEPLAY; shown_room=g_game.current_room;
            ui_dirty=true;
        }
    }

    if(!ui_dirty && shown_minute==g_game.clock.minute &&
       shown_hour==g_game.clock.hour && shown_selection==g_game.inventory.selected &&
       shown_diary==g_game.diary_open && shown_state==g_game.state) return;

    draw_bottom_ui();
    shown_minute=g_game.clock.minute; shown_hour=g_game.clock.hour;
    shown_selection=g_game.inventory.selected; shown_diary=g_game.diary_open;
    ui_dirty=false;
}
