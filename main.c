// Ядро получает состояние игры из ВМ. Размер кадра и палитра общие для SDL и браузера.
#include "vm.h"
#define W 336
#define H 272
#define GREEN 0x71f797
#define WHITE 0xd7f9e9
#define DIM 0x71aba2
#define RED 0xff596c
// Один пиксель занимает 4 байта. Весь кадр можно передать одной операцией.
static uint32_t pixels[H][W];

static void box(int x,int y,int w,int h,unsigned rgb){
    // На целевых платформах младший байт идёт первым. Переставляем RGB в порядок байтов RGBA.
    unsigned c=0xff000000u|(rgb>>16)|(rgb&0xff00)|((rgb&255)<<16);
    for(int j=y;j<y+h;j++)
        for(int i=x;i<x+w;i++) pixels[j][i]=c;
}

// Шрифт 3×5 хранится в коде. Каждая цифра от 0 до 7 задаёт три бита одной строки.
static const char *font[]={
"75557","26227","71747","71717","55711","74717","74757","71111","75757","75717",
"25755","65656","74447","65556","74647","74644","74557","55755","72227","11157",
"55655","44447","57755","57775","75557","75744","75573","75655","74717","72222",
"55557","55552","55775","55255","55222","71247"};
// Рисуем каждый включённый бит квадратом k × k. Четвёртый столбец оставляем для пробела.
static void label(int x,int y,const char *s,int k,unsigned c){
    for(;*s;s++,x+=4*k){
        if(*s==' ') continue;
        // В таблице сначала идут цифры 0–9, за ними буквы A–Z.
        const char *g=font[*s>='A'?*s-'A'+10:*s-'0'];
        for(int j=0;j<5;j++) for(int i=0;i<3;i++)
            if((g[j]-'0')&(4>>i)) box(x+i*k,y+j*k,k,k,c);
    }
}
// Собираем кадр заново, чтобы на поле не оставались следы предыдущего хода.
static void draw(void){
    box(0,0,W,H,0x08151b);
    label(17,12,"RETRO",3,WHITE); label(89,12,"SNAKE",3,GREEN);
    label(226,16,"SCORE",2,DIM);
    unsigned n=v[V_score];
    // Разбираем счёт на сотни, десятки и единицы без библиотек форматирования в WASM.
    char digits[]={'0'+n/100,'0'+n/10%10,'0'+n%10,0};
    label(285,12,digits,3,GREEN);
    // Поле 30 × 20. Остаток от деления номера клетки на 30 даёт столбец, частное — строку.
    box(16,36,304,204,0x347065);
    box(18,38,300,200,0x10252b);
    for(int i=0;i<600;i++)
        box(18+i%30*10,38+i/30*10,1,1,0x28504b);
    int f=v[V_food];
    // При победе всё поле занято, поэтому яблоко больше не рисуем.
    if(v[V_state]!=4){
        int x=18+f%30*10,y=38+f/30*10;
        box(x+2,y+2,7,7,RED); box(x+5,y,3,2,GREEN);
        box(x+3,y+3,2,2,WHITE);
    }
    // Идём от хвоста к голове. На клетку отведено 10 пикселей, сегмент занимает 9.
    for(int i=v[V_len]-1;i>=0;i--){
        int x=18+cells[i]%30*10,y=38+cells[i]/30*10;
        box(x,y,9,9,i?GREEN:0xd9ff88);
        box(x,y+7,9,2,0x39bc81);
        if(!i){
            // Сдвигаем глаза к переднему краю головы в зависимости от направления.
            int d=v[V_dir],dx=d==1?6:d==3?1:2,dy=d==2?6:d==0?1:2;
            box(x+dx,y+dy,2,2,0);
            box(x+dx+(d%2?0:4),y+dy+(d%2?4:0),2,2,0);
        }
    }
    // Индекс сообщения совпадает с кодом состояния в snake.vm.
    const char *msg[]={"PRESS SPACE","", "PAUSED","GAME OVER","YOU WIN"};
    int state=v[V_state];
    if(state!=1){
        const char *s=msg[state]; int len=0;
        while(s[len])len++;
        box(90,173,156,31,0x08151b);
        label(169-6*len,181,s,3,state==3?RED:WHITE);
    }
    label(17,251,"ARROWS WASD",2,DIM);
    label(127,251,"SPACE PAUSE",2,DIM);
    label(251,251,"R RESET",2,DIM);
}
// Общая точка входа для SDL и Web. Возвращаем адрес кадра или ноль при ошибке.
uint32_t *frame(unsigned key,unsigned time){
    // После первого кадра неподвижное поле можно вернуть без повторной отрисовки.
    if(pc && !key && v[V_state]!=1) return pixels[0];
    // Время задаёт начальное значение генератора для размещения яблок.
    if(!seed) seed=time;
    // Исполняем один такт и проверяем границы данных до обращения к пикселям.
    if(!run(key)||v[V_len]>600||v[V_state]>4||v[V_food]>=600) return 0;
    for(int i=0;i<v[V_len];i++) if(cells[i]>=600)return 0;
    draw();
    return pixels[0];
}

// В браузере окно, ввод и таймер обслуживает web.html. SDL нужна только настольным сборкам.
#ifndef __wasm__
// Используем обычную main и сами сообщаем SDL о готовности приложения.
#define SDL_MAIN_HANDLED
#include <SDL.h>
int main(void){
    SDL_SetMainReady();
    if(SDL_Init(SDL_INIT_VIDEO)) return 1;
    SDL_Window *win=SDL_CreateWindow("Retro Snake",SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,W*2,H*2,SDL_WINDOW_RESIZABLE);
    if(!win)return 1;
    SDL_Renderer *r=SDL_CreateRenderer(win,-1,0);
    if(!r)return 1;
    // Фиксируем логический размер, чтобы при растягивании окна сохранялись пропорции поля.
    SDL_RenderSetLogicalSize(r,W,H);
    // Потоковая текстура подходит для частой замены всего кадра.
    SDL_Texture *tex=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,W,H);
    if(!tex)return 1;
    // Сдвиг времени позволяет показать стартовый экран сразу, без ожидания первого такта.
    const unsigned step=125;
    unsigned key=0,last=SDL_GetTicks()-step;
    int running=1;
    while(running){
        SDL_Event e;
        // Опрашиваем очередь чаще, чем обновляем поле. До такта запоминаем последнюю команду.
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_QUIT) running=0;
            if(e.type!=SDL_KEYDOWN||e.key.repeat) continue;
            // Скан-код обозначает физическую клавишу, поэтому WASD работает и в русской раскладке.
            switch(e.key.keysym.scancode){
            case SDL_SCANCODE_ESCAPE: running=0; break;
            case SDL_SCANCODE_UP: case SDL_SCANCODE_W: key=1; break;
            case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_D: key=2; break;
            case SDL_SCANCODE_DOWN: case SDL_SCANCODE_S: key=3; break;
            case SDL_SCANCODE_LEFT: case SDL_SCANCODE_A: key=4; break;
            case SDL_SCANCODE_SPACE: key=5; break;
            case SDL_SCANCODE_R: key=6; break;
            default: break;
            }
        }
        unsigned now=SDL_GetTicks();
        // 125 мс на шаг дают около восьми ходов в секунду.
        if(now-last>=step){
            if(!frame(key,now))return 2;
            key=0; last=now;
            // В одной строке W пикселей по 4 байта. Копируем кадр в текстуру и выводим на экран.
            SDL_UpdateTexture(tex,NULL,pixels,W*4);
            SDL_RenderClear(r);
            SDL_RenderCopy(r,tex,NULL,NULL);
            SDL_RenderPresent(r);
        }else{
            // Ждём ввода или следующего шага. Событие останется в очереди для PollEvent.
            SDL_WaitEventTimeout(NULL,step-(now-last));
        }
    }
    // Освобождаем ресурсы в обратном порядке создания.
    SDL_DestroyTexture(tex); SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win); SDL_Quit();
    return 0;
}
#endif
