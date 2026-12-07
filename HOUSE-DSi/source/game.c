#include <stdio.h>
#include <string.h>
#include "game.h"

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
    const u16 wall=COL(7,5,8), floor=COL(9,6,7), dark=COL(2,2,4);
    rect(0,0,W,H,wall);
    // Vista oblicua desde arriba: pared posterior y dos laterales.
    rect(0,0,256,57,COL(5,3,7));
    for(int x=5;x<256;x+=24) { vline(x,5,48,COL(8,5,9)); px(x+5,12,COL(10,6,9)); }
    rect(0,54,256,7,COL(14,8,8));
    // Suelo en perspectiva diagonal con juntas alternadas.
    rect(0,61,256,131,floor);
    for(int y=65;y<192;y+=18) {
        hline(0,y,256,COL(5,3,5));
        int offset=((y/18)&1)?-16:0;
        for(int x=offset;x<256;x+=32) vline(x,y,18,COL(6,3,5));
    }
    // Ventana sobre la pared del fondo.
    rect(22,13,59,39,dark); rect(26,16,51,32,COL(4,7,13));
    rect(49,16,3,32,COL(8,5,7)); hline(26,31,51,COL(8,5,7));
    px(63,22,COL(15,14,11)); px(35,40,COL(14,13,11));
    // Retrato en la pared.
    rect(112,11,39,35,dark); rect(116,15,31,27,COL(11,7,6));
    rect(121,20,9,11,COL(12,9,8)); rect(134,19,9,12,COL(12,9,8));
    rect(119,31,14,8,COL(4,3,5)); rect(132,31,14,8,COL(4,3,5));
    // Sofá visto desde arriba, con respaldo y cojines.
    rect(16,76,83,39,dark); rect(20,70,75,13,COL(13,8,9));
    rect(22,84,71,27,COL(11,6,8)); vline(57,85,25,COL(5,3,6));
    rect(25,89,28,17,COL(14,8,9)); rect(62,89,27,17,COL(14,8,9));
    // Mesa baja y alfombra.
    rect(102,80,89,66,COL(6,3,6));
    rect(110,87,73,52,COL(12,7,8));
    rect(119,96,55,34,COL(7,4,7));
    rect(126,101,41,24,COL(10,6,8));
    // Aparador en la pared derecha.
    rect(207,66,35,89,dark); rect(202,70,39,80,COL(10,5,7));
    hline(207,94,31,COL(15,9,8)); hline(207,122,31,COL(15,9,8));
    rect(218,81,4,3,COL(14,10,7)); rect(218,109,4,3,COL(14,10,7));
    // Lámpara y puerta.
    rect(174,75,17,17,COL(14,10,6)); rect(179,80,7,7,COL(8,5,4));
    rect(0,147,15,45,COL(3,2,4)); rect(0,151,11,37,COL(8,4,6));
    rect(2,166,4,3,COL(14,10,6));
}

static void draw_kitchen(void) {
    const u16 dark=COL(2,2,4);
    rect(0,0,W,H,COL(6,5,8));
    rect(0,0,256,57,COL(5,4,7));
    for(int x=0;x<256;x+=32) { vline(x,4,49,COL(9,6,9)); hline(x,4,32,COL(8,5,8)); }
    rect(0,54,256,7,COL(14,9,9));
    rect(0,61,256,131,COL(10,8,9));
    for(int y=65;y<192;y+=18) {
        hline(0,y,256,COL(5,4,6));
        int off=((y/18)&1)?-16:0;
        for(int x=off;x<256;x+=32)vline(x,y,18,COL(6,4,6));
    }
    // Encimera y fregadero, vistos desde arriba.
    rect(13,68,69,35,dark); rect(17,72,61,27,COL(13,11,10));
    rect(27,76,37,18,COL(5,7,9)); rect(39,79,13,12,COL(11,12,12));
    // Estufa.
    rect(96,67,52,43,dark); rect(101,72,42,33,COL(12,10,10));
    for(int yy=0;yy<2;yy++)for(int xx=0;xx<2;xx++){
        rect(107+xx*19,77+yy*14,11,8,COL(3,3,5));
        rect(110+xx*19,79+yy*14,5,4,COL(9,8,8));
    }
    // Refrigerador en la esquina superior derecha.
    rect(185,63,55,65,dark); rect(190,68,45,55,COL(13,13,13));
    hline(190,96,45,COL(4,4,6)); vline(228,74,17,COL(4,4,6));
    // Mesa central y sillas.
    rect(82,120,93,55,dark); rect(88,126,81,43,COL(11,7,7));
    rect(98,135,61,25,COL(14,9,8));
    rect(66,130,12,28,COL(7,4,6)); rect(179,130,12,28,COL(7,4,6));
    rect(111,111,34,8,COL(8,5,7)); rect(111,176,34,8,COL(8,5,7));
    // Armarios inferiores.
    rect(0,108,49,51,dark); rect(4,112,41,43,COL(9,5,7));
    for(int y=118;y<153;y+=17)hline(5,y,39,COL(14,8,7));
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
    rect(0,0,W,H,COL(4,3,7));
    rect(0,0,W,56,COL(6,4,9));
    for(int x=0;x<256;x+=32) vline(x,4,48,COL(8,5,10));
    rect(0,53,256,7,COL(13,8,9));
    rect(0,60,256,132,COL(9,6,9));
    for(int y=64;y<192;y+=20) hline(0,y,256,COL(5,3,6));
    // Cama, cabecera y colcha.
    rect(63,68,132,105,COL(2,2,4));
    rect(69,72,120,96,COL(12,8,10));
    rect(75,78,108,87,COL(6,5,10));
    rect(80,82,98,25,COL(14,12,12));
    rect(80,111,98,48,COL(8,5,10));
    rect(80,111,98,3,COL(15,10,12));
    // Mesita y lámpara.
    rect(19,89,36,48,COL(3,2,4)); rect(23,93,28,39,COL(11,6,7));
    rect(31,81,13,10,COL(14,10,7)); rect(35,84,5,5,COL(8,5,5));
    // Ventana nocturna.
    rect(193,12,47,43,COL(2,2,4)); rect(197,16,39,35,COL(3,6,12));
    rect(215,16,2,35,COL(9,6,9)); hline(197,32,39,COL(9,6,9));
    px(226,23,COL(15,14,12)); px(204,42,COL(13,13,12));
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
    consoleSelect(&g_bottom_console); consoleClear();
    iprintf("             HOUSE\n\n");
    iprintf("       CARGANDO...\n\n");
    iprintf("   . . .  ");
    iprintf("%s",((g_game.scene_timer/8)&1)?"   ":"...");
}
static void draw_intro_scene(void) {
    draw_bedroom_scene();
    draw_sleeping_tabby(g_game.scene_timer);
    consoleSelect(&g_bottom_console); consoleClear();
    iprintf("HOUSE                         20:00\n");
    iprintf("--------------------------------\n");
    if(g_game.scene_timer<80) iprintf("Tabby esta dormida...\n");
    else if(g_game.scene_timer<155) iprintf("Tabby comienza a despertar.\n");
    else if(g_game.scene_timer<205) iprintf("Se levanta de la cama...\n");
    else iprintf("La noche acaba de comenzar.\n");
    iprintf("\nA: CONTINUAR");
}

static void build_room(void) {
    if(g_game.current_room==0) draw_living_room();
    else draw_kitchen();
    memcpy(room_cache,g_top_pixels,sizeof(room_cache));
    room_ready=true;
}

static void restore_player(int x, int y) {
    int left=x-2, right=x+24;
    if(left<0)left=0; if(right>W)right=W;
    int top=y-2, bottom=y+31; if(top<0)top=0; if(bottom>H)bottom=H;
    for(int yy=top;yy<bottom;yy++) {
        memcpy(&g_top_pixels[yy*W+left],&room_cache[yy*W+left],
               (size_t)(right-left)*sizeof(u16));
    }
}

void Game_Init(void) {
    memset(&g_game,0,sizeof(g_game));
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
        int x=8+(i%4)*62, y=48+(i/4)*54;
        if(t.px>=x&&t.px<x+48&&t.py>=y&&t.py<y+42) {
            if(g_game.inventory.selected!=i) {
                g_game.inventory.selected=(int8_t)i; ui_dirty=true;
            }
            break;
        }
    }
}

void Game_Update(void) {
    int down=keysDown(), held=keysHeld();
    if(g_game.state==STATE_LOADING) {
        if(shown_state!=STATE_LOADING || ui_dirty) { draw_loading_snail(); shown_state=STATE_LOADING; ui_dirty=false; }
        return;
    } else if(g_game.state==STATE_INTRO) {
        if(shown_state!=STATE_INTRO || ui_dirty || (g_game.scene_timer%4)==0) { draw_intro_scene(); shown_state=STATE_INTRO; ui_dirty=false; }
        return;
    } else if(g_game.state==STATE_TITLE) {
        if(down&(KEY_START|KEY_A))Game_StartNewRun();
        return;
    }
    if(g_game.state==STATE_LOADING) {
        if(++g_game.scene_timer>=42) {
            g_game.scene_timer=0;
            if(g_game.loading_to_intro) g_game.state=STATE_INTRO;
            else { g_game.current_room=g_game.loading_target_room; g_game.state=STATE_GAMEPLAY; room_ready=false; }
            ui_dirty=true;
        }
        return;
    }
    if(g_game.state==STATE_INTRO) {
        if((down&KEY_A) || ++g_game.scene_timer>=240) {
            g_game.scene_timer=0; g_game.state=STATE_GAMEPLAY; room_ready=false; ui_dirty=true;
        }
        return;
    }
    if(g_game.state==STATE_TIME_RESET) {
        if(down&(KEY_A|KEY_START))Game_StartNewRun();
        return;
    }
    if(g_game.state!=STATE_GAMEPLAY)return;
    if(down&KEY_SELECT){g_game.diary_open=!g_game.diary_open;ui_dirty=true;}
    if(down&KEY_B){if(g_game.diary_open)ui_dirty=true;g_game.diary_open=false;}
    int old_x=g_game.player_x, old_y=g_game.player_y, moved=0;
    if(held&KEY_LEFT){g_game.player_x-=1;moved=1;}
    if(held&KEY_RIGHT){g_game.player_x+=1;moved=1;}
    if(held&KEY_UP){g_game.player_y-=1;moved=1;}
    if(held&KEY_DOWN){g_game.player_y+=1;moved=1;}
    if(g_game.player_x<3)g_game.player_x=3;
    if(g_game.player_x>231)g_game.player_x=231;
    if(g_game.player_y<65)g_game.player_y=65;
    if(g_game.player_y>160)g_game.player_y=160;
    if(moved)g_game.walk_frame++;
    if(g_game.player_x>=228 && g_game.player_y<100 && (down&KEY_A)) {
        g_game.loading_target_room=(g_game.current_room+1)%2; g_game.loading_to_intro=false;
        g_game.scene_timer=0; g_game.state=STATE_LOADING; g_game.player_x=18; g_game.player_y=145;
        room_ready=false; ui_dirty=true;
    } else if(g_game.player_x<=5 && g_game.player_y<100 && (down&KEY_A)) {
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
    if(g_game.state==STATE_TITLE) {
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

    consoleSelect(&g_bottom_console);
    consoleClear();
    if(g_game.state==STATE_TITLE) {
        iprintf("HOUSE                         20:00\n");
        iprintf("--------------------------------\n");
        iprintf("       A / START: COMENZAR\n");
        iprintf("Una noche en una casa extrana.\n");
    } else if(g_game.state==STATE_TIME_RESET) {
        iprintf("       LA NOCHE SE REPITE\n\n");
        iprintf("El reloj ha llegado a medianoche.\n");
        iprintf("Pulsa A para comenzar otra vez.\n");
    } else if(g_game.diary_open) {
        iprintf("HOUSE                         %02u:%02u\n",g_game.clock.hour,g_game.clock.minute);
        iprintf("--------------------------------\n");
        iprintf("DIARIO\n\nLa casa esta demasiado silenciosa.\nDebo averiguar que sucede.\n\nB: CERRAR\n");
    } else {
        iprintf("HOUSE                         %02u:%02u\n",g_game.clock.hour,g_game.clock.minute);
        iprintf("--------------------------------\n");
        iprintf("INVENTARIO  %u/16\n",(unsigned)g_game.inventory.count);
        for(int i=0;i<8;i++) {
            if(i<g_game.inventory.count)
                iprintf("%c[%02d] OBJETO %d  ",g_game.inventory.selected==i?'>':' ',i+1,(int)g_game.inventory.items[i]);
            else iprintf(" [%02d] ---       ",i+1);
            if((i&1)==1)iprintf("\n");
        }
        iprintf("\nCRUCETA: MOVER  A: INTERACTUAR\nSELECT: DIARIO     B: CERRAR\n");
    }
    shown_minute=g_game.clock.minute; shown_hour=g_game.clock.hour;
    shown_selection=g_game.inventory.selected; shown_diary=g_game.diary_open;
    ui_dirty=false;
}
