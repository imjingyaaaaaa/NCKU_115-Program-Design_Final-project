#pragma once
#include <cmath>

// Practice has its own board and score. The regular movement rules still apply.
struct Tutorial {
    static const int rows=12, cols=20;
    SnakeSeg body[rows*cols+1];
    mapObj grid[rows*cols];
    Food target{};
    int step=0, length=5, points=0;
    Dir dir=Dir::RIGHT;
    ColorMode mode=ColorMode::NORMAL;
    double gpu=0, rainbow=0, nextMove=0, finish=0, retry=0, shot=0;
    bool playing=false, turned=false, second=false;
    const char *result="";
    const char *titles[9]={"Make a turn","First bite","Pink barriers","Mystery box","Two heads","Overclock","Tongue grab","Go diagonal","Ready to play!"};
    const char *instructions[9]={
        "You are facing right.\nTurn up or down with\nW or S.",
        "Press D to start.\nGuide the snake into\nthe red apple.",
        "Avoid the pink edge.\nGo above the apple,\nthen turn down.",
        "Eat the mystery box.\nIt gives one random\nbooster.",
        "Eat the magic wand,\nthen switch heads\nwith E.",
        "Eat the GPU chip to\nunlock two moves\nand double points.",
        "Press F to pull in\nthe apple. Your snake\nwill stay still.",
        "Hold two keys to move\ndiagonally. Try W + D\nto go up and right.",
        "You finished all eight\nlessons. Choose your\nmap and start a run."
    };
    const char *tips[9]={
        "The outlined end is your head.\nYou cannot turn straight back.",
        "Apples give 10 points.\nFood can flee in a real run.",
        "Try W once, D for 4 steps,\nthen S to enter from above.",
        "Speed up, shrink your snake\nor gain an extra life.",
        "In a real run you have 10s\nto switch as often as you like.",
        "The GPU lasts 8 seconds\nin a real game.",
        "Reach up to 4 tiles in any\ndirection with a clear path.",
        "You can also use W+A,\nS+A or S+D.",
        "Keep an eye on the timer bars\nabove the board."
    };

    void clearEffects(){
        wandUntil=speedUntil=protectUntil=tongueUntil=msgUntil=0;
        extraLives=0; tongueLocked=false; waitingTurn=false;
        gpu=rainbow=0;
    }
    void reset(int n){
        clearEffects();
        step=n; playing=turned=second=false;
        finish=retry=shot=nextMove=0; result="";
        dir=Dir::RIGHT; length=5; points=0; mode=ColorMode::NORMAL;
        for(auto &tile:grid) tile=mapObj::EMPTY;
        for(int i=0;i<length;i++){
            body[i]={6,8-i};
            grid[body[i].x*cols+body[i].y]=mapObj::SNAKE;
        }
        Kind kinds[9]={Kind::APPLE,Kind::APPLE,Kind::APPLE,Kind::MYSTERY,Kind::WAND,Kind::GPU,Kind::APPLE,Kind::APPLE,Kind::APPLE};
        target={6,12,kinds[n],0,2,0};
        if(n==2) target.blocking=int(Dir::LEFT);
        if(n==6) target.x=4;
        if(n==0 || n>=7) target.x=target.y=-1;
        else grid[target.x*cols+target.y]=mapObj::FOOD;
        if(n==6 || n==7) gpu=GetTime()+86400;
    }
    void success(const char *text){
        playing=false; result=text;
        finish=GetTime()+(step==3?2.4:1.35);
    }
    bool buttonHit(int x,int y,int w,int h){
        float scale=std::min(GetScreenWidth()/800.f,GetScreenHeight()/450.f);
        float mx=(GetMouseX()-(GetScreenWidth()-800*scale)/2)/scale;
        float my=(GetMouseY()-(GetScreenHeight()-450*scale)/2)/scale;
        return mx>=x && mx<x+w && my>=y && my<y+h;
    }
    void update(Status &status,Sound sounds[]){
        bool click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if(IsKeyPressed(KEY_M) || (click && buttonHit(24,392,144,38))){
            clearEffects(); status=Status::START; return;
        }
        if(IsKeyPressed(KEY_ENTER) || (click && buttonHit(600,392,176,38))){
            clearEffects(); status=Status::INPUT_GRID_SIZE; return;
        }
        if(IsKeyPressed(KEY_R) || (click && buttonHit(184,392,136,38))){
            reset(step==8?0:step); return;
        }
        double now=GetTime();
        if(step==8) return;
        if(finish){
            if(now>=finish) reset(step+1);
            return;
        }
        if(retry>now) return;
        if(step==4 && second){
            if(IsKeyPressed(KEY_E)){
                reverseSnake(body,length,dir);
                success("Heads switched!");
            }
            return;
        }
        if(step==6){
            gpu=now+10;
            if(!shot && IsKeyPressed(KEY_F)){
                shootTongue(body[0],dir,target,grid,rows,cols);
                if(tongueLocked) shot=now;
            }
            if(!shot || now-shot<tongueDuration) return;
        }
        else if(step==7){
            gpu=now+10;
            int dr=IsKeyDown(KEY_S)-IsKeyDown(KEY_W);
            int dc=IsKeyDown(KEY_D)-IsKeyDown(KEY_A);
            if(!dr || !dc) return;
        }
        else {
            if(!turned){
                if(IsKeyPressed(KEY_W) && dir!=Dir::DOWN) {dir=Dir::UP; turned=true;}
                else if(IsKeyPressed(KEY_S) && dir!=Dir::UP) {dir=Dir::DOWN; turned=true;}
                else if(IsKeyPressed(KEY_A) && dir!=Dir::RIGHT) {dir=Dir::LEFT; turned=true;}
                else if(IsKeyPressed(KEY_D) && dir!=Dir::LEFT) {dir=Dir::RIGHT; turned=true;}
            }
            if(turned) playing=true;
            if(!playing || now<nextMove) return;
        }
        SnakeSeg old=body[0];
        if(!moveSnake(body,length,grid,rows,cols,dir,target,points,mode,gpu,rainbow,sounds,Level::EASY)){
            reset(step); retry=now+1.05; return;
        }
        nextMove=now+0.38;
        if(step==2 && body[0].x==5 && (body[0].y==8 || body[0].y==12)){
            playing=false;
            nextMove=0;
        }
        turned=false;
        if(step==0 && old.x!=body[0].x) success("Nice turn!");
        if(step==7 && old.x!=body[0].x && old.y!=body[0].y) success("Diagonal move!");
        if(points==0) return;
        if(step==1) success("Apple collected! +10");
        if(step==2) success("Clear path!");
        if(step==3) success(boosterMsg);
        if(step==4){
            second=true; playing=false; wandUntil=now+86400;
        }
        if(step==5) success("GPU online!");
        if(step==6) success("Apple grabbed!");
    }

    Color bg={18,22,39,255}, panel={32,39,62,255}, mint={103,238,202,255},
          dim={171,186,213,255}, edge={64,77,107,255};
    void label(const char *s,int x,int y,int size,Color c){
        DrawText(s,x,y,size,c);
    }
    void button(int x,int w,const char *text,bool bright){
        bool hover=buttonHit(x,392,w,38);
        DrawRectangle(x,392,w,38,bright?(hover?WHITE:mint):(hover?edge:panel));
        DrawRectangleLines(x,392,w,38,bright?mint:edge);
        label(text,x+(w-MeasureText(text,16))/2,403,16,bright?bg:WHITE);
    }
    void draw(Texture2D skins[],Texture2D foods[]){
        double now=GetTime();
        ClearBackground(bg);
        DrawRectangle(0,0,800,66,panel);
        label("SNAKE",24,15,22,mint);
        label(" /  HOW TO PLAY",104,18,18,WHITE);
        label(TextFormat("STEP  %02d / 08",std::min(step+1,8)),626,18,18,dim);
        for(int i=0;i<8;i++){
            Color c=edge;
            if(i<step || (i==step && finish)) c=mint;
            else if(i==step) c=GOLD;
            DrawRectangle(24+i*95,49,87,5,c);
        }
        const int cell=23, left=24, top=90;
        DrawRectangle(left-3,top-3,466,282,edge);
        for(int r=0;r<rows;r++) for(int c=0;c<cols;c++)
            DrawRectangle(left+c*cell,top+r*cell,cell,cell,
                (c+r)%2?Color{237,242,247,255}:Color{225,233,241,255});
        int cx=left+body[0].y*cell+11, cy=top+body[0].x*cell+11;
        int tx=left+target.y*cell+11, ty=top+target.x*cell+11;
        if(step==2 && !finish){
            for(int i=0;i<=4;i++) DrawCircle(left+(8+i)*cell+11,top+5*cell+11,3,Color{43,148,135,255});
        }
        if(step==0 && !finish){
            for(int d:{-1,1}){
                DrawLineEx({float(cx),float(cy+18*d)},{float(cx),float(cy+55*d)},3,DARKBLUE);
                for(int i=0;i<9;i++) DrawRectangle(cx-i,cy+(62-i)*d,i*2+1,1,DARKBLUE);
                label(d<0?"W":"S",cx-6,cy+d*80-9,18,DARKBLUE);
            }
        }
        if(step==7 && !finish){
            for(int i=1;i<5;i++) DrawCircle(cx+i*cell,cy-i*cell,4,DARKBLUE);
        }
        if(step==8){
            for(int i=0;i<7;i++) DrawTexturePro(foods[i],{0,0,float(foods[i].width),float(foods[i].height)},
                {float(63+56*i),165,38,38},{0,0},0,WHITE);
            label("8 / 8   COMPLETE",155,280,22,DARKBLUE);
        }
        if(target.x>=0 && points==0){
            int radius=18+int(2*sin(now*5));
            DrawCircleLines(tx,ty,radius,Color{103,88,187,255});
            drawFood(target,foods,rows,cols,cell,0.8f,508,456);
        }
        drawSnake(body,length,skins,rows,cols,cell,508,456,mode,gpu>now || step==7,step==8);
        DrawRectangleLinesEx({float(cx-13),float(cy-13),27,27},2,Color{22,137,108,255});
        if(shot && !finish){
            float t=(now-shot)/tongueDuration;
            float reach=4*t*(1-t);
            DrawLineEx({float(cx),float(cy)},{cx+(tx-cx)*reach,cy+(ty-cy)*reach},4,MAROON);
        }
        DrawRectangle(504,87,272,282,panel);
        DrawRectangle(504,87,4,282,mint);
        label(step==8?"ALL CLEAR":"YOUR TASK",524,104,14,mint);
        label(titles[step],524,128,24,WHITE);
        const char *task=instructions[step];
        if(step==4 && second) task="Now press E to take\ncontrol of the other\nhead.";
        if(step==0 && playing) task="Turn now! Press W\nor S before the wall.";
        SetTextLineSpacing(7);
        label(task,524,171,17,dim);
        const char *action[]={"W   /   S","D   MOVE","W   D   S","D   MOVE","D   MOVE","D   MOVE","F   GRAB","W  +  D","ENTER   PLAY"};
        const char *key=action[step];
        if(step==4 && second) key="E   SWITCH";
        if(step==2 && !playing && body[0].x==5){
            if(body[0].y==8) key="D   TURN RIGHT";
            if(body[0].y==12) key="S   TURN DOWN";
        }
        if(playing && step!=0 && step!=2) key="W A S D   STEER";
        if(finish) key=result;
        if(retry>now) key="Try again!";
        Color accent=finish?mint:(retry>now?PINK:GOLD);
        DrawRectangle(524,252,232,36,bg);
        label(key,640-MeasureText(key,16)/2,262,16,accent);
        SetTextLineSpacing(6);
        label(tips[step],524,309,14,dim);
        SetTextLineSpacing(2);
        button(24,144,"[M]  Menu",false);
        button(184,136,step==8?"[R] Replay":"[R] Retry",false);
        button(600,176,step==8?"[Enter]  Play":"[Enter]  Skip",true);
    }
};
