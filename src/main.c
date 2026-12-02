#include "raylib.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SCREEN_W 1100
#define SCREEN_H 760
#define BOARD_W 10
#define BOARD_H 20
#define CELL 30
#define BOARD_X 250
#define BOARD_Y 72
#define PREVIEW_X 650
#define PREVIEW_Y 170
#define PREVIEW_CELL 22
#define BAG_SIZE 7

typedef struct { int x, y; } Point;
typedef struct {
    Point p[4];
    Color color;
    const char *name;
} PieceDef;

typedef struct {
    int type;
    int rotation;
    int x, y;
} Piece;

static const PieceDef SHAPES[7] = {
    {{{0,1},{1,1},{2,1},{3,1}}, (Color){ 55,220,255,255}, "I"},
    {{{1,0},{2,0},{1,1},{2,1}}, (Color){255,220, 65,255}, "O"},
    {{{1,0},{0,1},{1,1},{2,1}}, (Color){180,105,255,255}, "T"},
    {{{1,0},{2,0},{0,1},{1,1}}, (Color){ 75,235,145,255}, "S"},
    {{{0,0},{1,0},{1,1},{2,1}}, (Color){255, 85,115,255}, "Z"},
    {{{0,0},{0,1},{1,1},{2,1}}, (Color){ 80,135,255,255}, "J"},
    {{{2,0},{0,1},{1,1},{2,1}}, (Color){255,155, 65,255}, "L"}
};

static int board[BOARD_H][BOARD_W];
static int bag[BAG_SIZE];
static int bagIndex = BAG_SIZE;
static Piece current, nextPiece;
static int holdType = -1;
static bool holdUsed = false;
static int score = 0, lines = 0, level = 1;
static float fallTimer = 0.0f, fallInterval = 0.75f;
static float repeatLeft = 0.0f, repeatRight = 0.0f;
static bool started = false, paused = false, gameOver = false;
static float clearFlash = 0.0f;

static Color WithAlpha(Color c, unsigned char a) { c.a = a; return c; }
static void DrawCentered(const char *s, int y, int size, Color c) {
    DrawText(s, SCREEN_W/2 - MeasureText(s, size)/2, y, size, c);
}

static void ShuffleBag(void) {
    for (int i=0;i<BAG_SIZE;i++) bag[i]=i;
    for (int i=BAG_SIZE-1;i>0;i--) {
        int j=GetRandomValue(0,i); int t=bag[i]; bag[i]=bag[j]; bag[j]=t;
    }
    bagIndex=0;
}
static int NextType(void) {
    if (bagIndex >= BAG_SIZE) ShuffleBag();
    return bag[bagIndex++];
}
static Point RotatedPoint(Point p, int rotation) {
    for (int i=0;i<(rotation&3);i++) { int x=p.x, y=p.y; p.x=2-y; p.y=x; }
    return p;
}
static Point PieceCell(Piece piece, int i) {
    Point p=SHAPES[piece.type].p[i];
    if (piece.type==1) return p;
    return RotatedPoint(p,piece.rotation);
}
static bool IsValid(Piece piece) {
    for (int i=0;i<4;i++) {
        Point p=PieceCell(piece,i); int x=piece.x+p.x, y=piece.y+p.y;
        if (x<0 || x>=BOARD_W || y>=BOARD_H) return false;
        if (y>=0 && board[y][x]) return false;
    }
    return true;
}
static void SpawnPiece(void) {
    current=nextPiece; current.x=3; current.y=-1; current.rotation=0;
    nextPiece=(Piece){NextType(),0,3,-1};
    holdUsed=false; fallTimer=0;
    if (!IsValid(current)) gameOver=true;
}
static void ResetGame(void) {
    memset(board,0,sizeof(board));
    score=0; lines=0; level=1; fallInterval=0.75f; fallTimer=0;
    holdType=-1; holdUsed=false; gameOver=false; paused=false; clearFlash=0;
    bagIndex=BAG_SIZE;
    current=(Piece){NextType(),0,3,-1};
    nextPiece=(Piece){NextType(),0,3,-1};
    SpawnPiece();
    started=true;
}
static void LockPiece(void) {
    for (int i=0;i<4;i++) {
        Point p=PieceCell(current,i); int x=current.x+p.x, y=current.y+p.y;
        if (y<0) { gameOver=true; return; }
        if (x>=0 && x<BOARD_W && y>=0 && y<BOARD_H) board[y][x]=current.type+1;
    }
    int cleared=0;
    for (int y=BOARD_H-1;y>=0;) {
        bool full=true;
        for (int x=0;x<BOARD_W;x++) if (!board[y][x]) { full=false; break; }
        if (full) {
            cleared++;
            for (int yy=y;yy>0;yy--) memcpy(board[yy],board[yy-1],sizeof(board[yy]));
            memset(board[0],0,sizeof(board[0]));
        } else y--;
    }
    if (cleared) {
        static const int points[5]={0,100,300,500,800};
        score += points[cleared]*level;
        lines += cleared;
        level = lines/10 + 1;
        fallInterval=0.75f-(level-1)*0.055f;
        if (fallInterval<0.09f) fallInterval=0.09f;
        clearFlash=0.16f;
    }
    SpawnPiece();
}
static void MoveHorizontal(int dx) {
    Piece test=current; test.x+=dx;
    if (IsValid(test)) current=test;
}
static void RotatePiece(void) {
    if (current.type==1) return;
    Piece test=current; test.rotation=(test.rotation+1)&3;
    const int kicks[]={0,-1,1,-2,2};
    for (int i=0;i<5;i++) { Piece candidate=test; candidate.x+=kicks[i]; if (IsValid(candidate)) { current=candidate; return; } }
}
static void HardDrop(void) {
    int distance=0;
    while (true) { Piece test=current; test.y++; if (!IsValid(test)) break; current=test; distance++; }
    score += distance*2;
    LockPiece();
}
static void HoldPiece(void) {
    if (holdUsed) return;
    int old=current.type;
    if (holdType<0) { holdType=old; SpawnPiece(); }
    else { current=(Piece){holdType,0,3,-1}; holdType=old; if (!IsValid(current)) gameOver=true; }
    holdUsed=true;
}
static void DrawBlock(float x, float y, int size, Color color, bool ghost) {
    Rectangle r={x+2,y+2,(float)size-4,(float)size-4};
    if (ghost) {
        DrawRectangleRounded(r,0.18f,5,WithAlpha(color,45));
        DrawRectangleRoundedLines(r,0.18f,5,WithAlpha(color,150));
    } else {
        DrawRectangleRounded((Rectangle){r.x-2,r.y-2,r.width+4,r.height+4},0.18f,5,WithAlpha(color,35));
        DrawRectangleRounded(r,0.18f,5,color);
        DrawRectangle(r.x+4,r.y+4,r.width-8,3,WithAlpha(WHITE,75));
        DrawRectangle(r.x+4,r.y+r.height-5,r.width-8,2,WithAlpha(BLACK,45));
    }
}
static void DrawPiece(Piece p, int originX, int originY, int size, bool ghost) {
    for (int i=0;i<4;i++) {
        Point q=PieceCell(p,i);
        DrawBlock((float)(originX+(p.x+q.x)*size),(float)(originY+(p.y+q.y)*size),size,SHAPES[p.type].color,ghost);
    }
}
static void DrawPreview(int type, int x, int y) {
    if (type<0) return;
    int minX=3,minY=3,maxX=0,maxY=0;
    for (int i=0;i<4;i++) { Point p=SHAPES[type].p[i]; if(p.x<minX)minX=p.x; if(p.y<minY)minY=p.y; if(p.x>maxX)maxX=p.x; if(p.y>maxY)maxY=p.y; }
    int w=(maxX-minX+1)*PREVIEW_CELL, h=(maxY-minY+1)*PREVIEW_CELL;
    int ox=x+(130-w)/2, oy=y+(90-h)/2;
    for(int i=0;i<4;i++){Point p=SHAPES[type].p[i];DrawBlock((float)(ox+(p.x-minX)*PREVIEW_CELL),(float)(oy+(p.y-minY)*PREVIEW_CELL),PREVIEW_CELL,SHAPES[type].color,false);}
}
static void DrawPanel(int x,int y,int w,int h,const char *title) {
    DrawRectangleRounded((Rectangle){(float)x,(float)y,(float)w,(float)h},0.08f,10,(Color){20,23,42,255});
    DrawRectangleRoundedLines((Rectangle){(float)x,(float)y,(float)w,(float)h},0.08f,10,(Color){57,66,105,255});
    DrawText(title,x+16,y+13,15,(Color){145,157,195,255});
}
static void DrawGame(void) {
    ClearBackground((Color){10,12,25,255});
    for(int x=0;x<SCREEN_W;x+=40) DrawLine(x,0,x,SCREEN_H,(Color){18,22,39,255});
    for(int y=0;y<SCREEN_H;y+=40) DrawLine(0,y,SCREEN_W,y,(Color){18,22,39,255});
    DrawText("TETRIS",BOARD_X,22,28,RAYWHITE);
    DrawText("NEON ARCADE",BOARD_X+118,31,12,(Color){70,210,255,255});
    DrawRectangle(BOARD_X-8,BOARD_Y-8,BOARD_W*CELL+16,BOARD_H*CELL+16,(Color){25,29,50,255});
    DrawRectangle(BOARD_X,BOARD_Y,BOARD_W*CELL,BOARD_H*CELL,(Color){12,15,29,255});
    for(int y=0;y<BOARD_H;y++) for(int x=0;x<BOARD_W;x++) {
        Rectangle r={(float)(BOARD_X+x*CELL),(float)(BOARD_Y+y*CELL),CELL-1,CELL-1};
        DrawRectangleRec(r,(Color){21,25,43,255});
        if(board[y][x]) DrawBlock((float)(BOARD_X+x*CELL),(float)(BOARD_Y+y*CELL),CELL,SHAPES[board[y][x]-1].color,false);
    }
    if(started && !gameOver) {
        Piece ghost=current;
        while(true){Piece t=ghost;t.y++;if(!IsValid(t))break;ghost=t;}
        DrawPiece(ghost,BOARD_X,BOARD_Y,CELL,true);
        DrawPiece(current,BOARD_X,BOARD_Y,CELL,false);
    }
    DrawPanel(PREVIEW_X,BOARD_Y,190,145,"NEXT PIECE"); DrawPreview(nextPiece.type,PREVIEW_X+30,BOARD_Y+38);
    DrawPanel(PREVIEW_X,BOARD_Y+160,190,115,"HOLD"); DrawPreview(holdType,PREVIEW_X+30,BOARD_Y+195);
    DrawPanel(PREVIEW_X,BOARD_Y+290,190,100,"SCORE"); DrawText(TextFormat("%07d",score),PREVIEW_X+16,BOARD_Y+333,27,RAYWHITE);
    DrawPanel(PREVIEW_X,BOARD_Y+405,190,80,"LEVEL"); DrawText(TextFormat("%02d",level),PREVIEW_X+16,BOARD_Y+440,27,(Color){70,220,255,255});
    DrawPanel(PREVIEW_X,BOARD_Y+500,190,80,"LINES"); DrawText(TextFormat("%03d",lines),PREVIEW_X+16,BOARD_Y+535,27,(Color){180,125,255,255});
    DrawText("LEFT / RIGHT MOVE     UP ROTATE     DOWN SOFT DROP",BOARD_X-5,BOARD_Y+BOARD_H*CELL+22,13,(Color){150,160,190,255});
    DrawText("SPACE HARD DROP     C HOLD     P PAUSE",BOARD_X-5,BOARD_Y+BOARD_H*CELL+43,13,(Color){150,160,190,255});
    if(clearFlash>0) DrawRectangle(BOARD_X,BOARD_Y,BOARD_W*CELL,BOARD_H*CELL,WithAlpha(WHITE,(unsigned char)(clearFlash*1800)));
    if(!started) {
        DrawRectangle(0,0,SCREEN_W,SCREEN_H,WithAlpha(BLACK,175));
        DrawCentered("TETRIS",230,64,(Color){70,220,255,255});
        DrawCentered("NEON ARCADE",300,19,(Color){180,125,255,255});
        DrawCentered("PRESS ENTER TO PLAY",390,22,RAYWHITE);
        DrawCentered("ARROW KEYS  MOVE / ROTATE     SPACE  DROP",445,15,(Color){170,180,205,255});
        DrawCentered("C  HOLD PIECE       P  PAUSE",472,15,(Color){170,180,205,255});
    }
    if(paused && started && !gameOver) {
        DrawRectangle(BOARD_X,BOARD_Y,BOARD_W*CELL,BOARD_H*CELL,WithAlpha(BLACK,170));
        DrawCentered("PAUSED",330,40,(Color){70,220,255,255});
        DrawCentered("PRESS P TO RESUME",385,17,RAYWHITE);
    }
    if(gameOver) {
        DrawRectangle(BOARD_X,BOARD_Y,BOARD_W*CELL,BOARD_H*CELL,WithAlpha(BLACK,190));
        DrawCentered("GAME OVER",300,38,(Color){255,90,120,255});
        DrawCentered(TextFormat("SCORE  %d",score),355,22,RAYWHITE);
        DrawCentered("PRESS R TO RESTART",410,17,(Color){70,220,255,255});
    }
}
int main(void) {
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_W,SCREEN_H,"Tetris 2D - Neon Arcade");
    SetTargetFPS(60);
    SetRandomSeed((unsigned int)time(NULL));
    started=false;
    nextPiece=(Piece){NextType(),0,3,-1};
    while(!WindowShouldClose()) {
        float dt=GetFrameTime();
        if(!started && IsKeyPressed(KEY_ENTER)) ResetGame();
        if(started && gameOver && IsKeyPressed(KEY_R)) ResetGame();
        if(started && !gameOver && IsKeyPressed(KEY_P)) paused=!paused;
        if(started && !paused && !gameOver) {
            if(IsKeyPressed(KEY_LEFT)) { MoveHorizontal(-1); repeatLeft=0.14f; }
            if(IsKeyPressed(KEY_RIGHT)) { MoveHorizontal(1); repeatRight=0.14f; }
            if(IsKeyDown(KEY_LEFT)) { repeatLeft-=dt; if(repeatLeft<=0){MoveHorizontal(-1);repeatLeft=0.055f;} }
            else repeatLeft=0;
            if(IsKeyDown(KEY_RIGHT)) { repeatRight-=dt; if(repeatRight<=0){MoveHorizontal(1);repeatRight=0.055f;} }
            else repeatRight=0;
            if(IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_X)) RotatePiece();
            if(IsKeyPressed(KEY_Z) && current.type!=1) { current.rotation=(current.rotation+3)&3; if(!IsValid(current)){current.rotation=(current.rotation+1)&3;} }
            if(IsKeyPressed(KEY_C) || IsKeyPressed(KEY_LEFT_SHIFT)) HoldPiece();
            if(IsKeyPressed(KEY_SPACE)) HardDrop();
            fallTimer+=dt;
            float interval=IsKeyDown(KEY_DOWN)?0.045f:fallInterval;
            if(fallTimer>=interval) {
                fallTimer=0; Piece test=current; test.y++;
                if(IsValid(test)){current=test;if(IsKeyDown(KEY_DOWN))score++;}
                else LockPiece();
            }
        }
        if(clearFlash>0) clearFlash-=dt;
        BeginDrawing(); DrawGame(); EndDrawing();
    }
    CloseWindow();
    return 0;
}
