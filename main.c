#include <pspkernel.h>
#include <pspdisplay.h>
#include <psppower.h>
#include <systemctrl.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("FpsTempOverlay",0x1000, 1, 0);      //genero la macro del PSP SDK, cosi la legge e la interpreta il loader. 

//creo il mio puntatore alla funzione originale da intercettare
static int (*orig_sceDisplaySetFrameBuf)(void *topaddr, int bufferwidth, int pixelformat, int sync) = NULL;

//variabili per il calcolo degli FPS e della temperatura
static int frame_count = 0;         //conta quanti frame sono stati disegnati dall'ultimo aggiornamento del calcolo degli FPS
static int current_fps = 0;         //memorizza l'ultimo valore degli FPS calcolato 
static int current_temp = 0;        //memorizza l'ultima temperatura letta
static u32 last_time = 0;           //memorizza il timestamp dell'ultimo campionamento temporale

//funzione di disegno
void draw_overlay(void *vram, int bufferwidth, int pixelformat, const char *text);

//La MIA funzione che sostituisce sceDisplaySetFrameBuf
int my_sceDisplaySetFrameBuf(void *topaddr, int bufferwidth, int pixelformat, int sync) {
    //1. incremento il contatore ad ogni frame inviato allo schermo
    frame_count++;

    //2. leggo il timer hardware in microsecondi
    u32 now = sceKernelGetSystemTimeLow();      //leggo i 32 bit bassi del contatore di tempo di sistema
    if (last_time == 0) last_time=now; 
    
    //ogni secondo aggiorno FPS e temperatura
    if ((now - last_time)>=1000000) {
        current_fps = frame_count;
        frame_count = 0; 
        last_time = now; 
        //leggo la temperatura in gradi celsius:
        current_temp = scePowerGetBatteryTemp();
    }

    //3. disegno l'overlay in meoria prima che vada a schermo, solo se il framebuffer e' disponibile
    if (topaddr!=0 && bufferwidth > 0){
        char overlay_text[32];
        snprintf(overlay_text, sizeof(overlay_text), "FPS:%d TEMP:%dC", current_fps, current_temp);
        draw_overlay(topaddr, bufferwidth, pixelformat, overlay_text);
    }

    //4. chiamo la funzione di sony per mostrare il frame
    return orig_sceDisplaySetFrameBuf(topaddr, bufferwidth, pixelformat, sync);

} 


// definisco i miei punti di ingresso del mio modulo kernel

int module_start(SceSize args, void *argp) {
    //cerco a runtime l'indirizzo in memoria della funzione sceDisplay_Service (che gestisce il display)
    orig_sceDisplaySetFrameBuf = (void*)sctrlHENFindFunction("sceDisplay_Service", "sceDisplay", 0x289D82FE);

    if (orig_sceDisplaySetFrameBuf != NULL) {
        //sostituisco la syscall nella tabella del kernel con la mia funzione
        sctrlHENPatchSyscall(orig_sceDisplaySetFrameBuf, my_sceDisplaySetFrameBuf);
    }

    return 0;
}

//ripristino il puntatore originale
int module_stop(SceSize args, void *argp) {
    if (orig_sceDisplaySetFrameBuf != NULL) {
        sctrlHENPatchSyscall(my_sceDisplaySetFrameBuf, orig_sceDisplaySetFrameBuf); 
    }
    return 0;
}



//IMPLEMENTAZIONE GRAFICA

//mini font 8x8 (ogni byte e' una riga orizzontale di 8 pixel)
//I numeri da 0 a 9:
static const u8 font_digits[10][8] = {
    {0x3C, 0x66, 0x6E, 0x76, 0x66, 0x66, 0x3C, 0x00}, // 0
    {0x18, 0x38, 0x18, 0x18, 0x18, 0x18, 0x7E, 0x00}, // 1
    {0x3C, 0x66, 0x06, 0x1C, 0x30, 0x66, 0x7E, 0x00}, // 2
    {0x3C, 0x66, 0x06, 0x1C, 0x06, 0x66, 0x3C, 0x00}, // 3
    {0x0C, 0x1C, 0x3C, 0x6C, 0x7E, 0x0C, 0x0C, 0x00}, // 4
    {0x7E, 0x60, 0x7C, 0x06, 0x06, 0x66, 0x3C, 0x00}, // 5
    {0x3C, 0x60, 0x7C, 0x66, 0x66, 0x66, 0x3C, 0x00}, // 6
    {0x7E, 0x66, 0x0C, 0x18, 0x18, 0x18, 0x18, 0x00}, // 7
    {0x3C, 0x66, 0x66, 0x3C, 0x66, 0x66, 0x3C, 0x00}, // 8
    {0x3C, 0x66, 0x66, 0x3E, 0x06, 0x66, 0x3C, 0x00}  // 9
};

//le lettere F,P,S,T,E,M,C
static const u8 font_F[8] = {0x7E, 0x60, 0x60, 0x7C, 0x60, 0x60, 0x60, 0x00};
static const u8 font_P[8] = {0x7C, 0x66, 0x66, 0x7C, 0x60, 0x60, 0x60, 0x00};
static const u8 font_S[8] = {0x3C, 0x66, 0x60, 0x3C, 0x06, 0x66, 0x3C, 0x00};
static const u8 font_T[8] = {0x7E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x00};
static const u8 font_E[8] = {0x7E, 0x60, 0x60, 0x7C, 0x60, 0x60, 0x7E, 0x00};
static const u8 font_M[8] = {0x63, 0x77, 0x7F, 0x6B, 0x63, 0x63, 0x63, 0x00};
static const u8 font_C[8] = {0x3C, 0x66, 0x60, 0x60, 0x60, 0x66, 0x3C, 0x00};

//lo spazio e i due punti (:)
static const u8 font_colon[8] = {0x00, 0x18, 0x18, 0x00, 0x18, 0x18, 0x00, 0x00};
static const u8 font_space[8] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

//restituisco il puntatore alla bitmap 8x8 corrispondente al carattere c desiderato
const u8* get_char_bitmap(char c) {
    if (c>='0' && c<='9') return font_digits[c-'0'];
    switch (c){
        case 'F': return font_F;
        case 'P': return font_P;
        case 'S': return font_S;
        case 'T': return font_T;
        case 'E': return font_E;
        case 'M': return font_M;
        case 'C': return font_C;
        case ':': return font_colon;
        default: return font_space;
    } 
}

//funzioni:

//per scrivere un singolo pixel in VRAM gestendo i diversi formati colore della PSP
void draw_pixel(void *vram, int bufferwidth, int pixelformat, int x, int y, int is_white) {
    //calcolo l'offset della posizione del pixel
    int offset = y*bufferwidth + x; 

    //riconosco il formato
    if (pixelformat == PSP_DISPLAY_PIXEL_FORMAT_8888) {
        //0xFFFFFFFF bianco, 0xFF000000 nero
        u32 *vram32 = (u32 *)vram;
        vram32[offset] = is_white ? 0xFFFFFFFF : 0xFF000000;
    }
    else {
        //per gli altri 3 formati (565, 5551, 4444) --> 0xFFFF bianco, 0x000 nero
        u16 *vram16 = (u16 *)vram;
        vram16[offset] = is_white ? 0xFFFF : 0x0000;
    }

}


//per disegnare un carattere 8x8 secondo certe coordinate
void draw_char(void *vram, int bufferwidth, int pixelformat, int start_x, int start_y, char c) {
    //riprendo il puntatore a 8 bit che punta al carattere di c
    const u8 *chrt = get_char_bitmap(c);
    
    for (int r=0; r<8; r++) {
        u8 line = chrt[r];
        for(int col=0; col<8; col++) {
            //controllo il bit corrispondente portandolo in shift verso il meno significativo e mascherandolo con un &
            int bitset = (line >> (7-col)) & 1;
            draw_pixel(vram, bufferwidth, pixelformat, start_x + col, start_y + r, bitset);
        }
    }
}


//disegno l'overlay completo sullo schermo
void draw_overlay(void *vram, int bufferwidth, int pixelformat, const char *text) {
    int x = 10; 
    int y = 10;
    u32 fuoricache_vram = ((u32)vram) | 0x40000000;        //vado a scrivere direttamente sulla parte uncached della vram sommando all'indirizzo base della vram il valore 0x40000000

    //genero la mia stringa di caratteri
    for(int i=0; text[i]!='\0'; i++) {
        draw_char((void *)fuoricache_vram, bufferwidth, pixelformat, x, y, text[i]);
        x += 8;
    }
}