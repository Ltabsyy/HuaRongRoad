//#define _WIN32_WINNT 0x0600//使用SetProcessDPIAware()
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "graphics.h"
#include "native_desktop.hpp"

// Windows clock() is already in milliseconds; on native Unix use EGE's
// high-resolution elapsed clock (seconds) rather than process CPU ticks.
static int game_clock_ms() {
#ifdef _WIN32
    return static_cast<int>(clock());
#else
    return static_cast<int>(ege::fclock() * 1000.0);
#endif
}

int difficulty = 10;
int sideLength = 96;
int** board = 0;
int rZero, cZero;
int colorStyle = 0;
int countStep = 0;

#define heightOfChar sideLength*7/8//sideLength*7/16
#define xOfChar sideLength/12
#define dxOfChar heightOfChar/4//数字每缺一位时的向右偏移量
#define yOfChar sideLength/16//sideLength*9/32
#define SolveAnimation 100//求解动画，-1跳过，否则为每步延时

color_t color[19] = {
	WHITE,//0
	SALMON,//r1
	LIGHTRED,//c1
	GOLD,//r2
	ORANGE,//c2
	PALEGREEN,//r3
	SPRINGGREEN,//c3
	LIGHTSKYBLUE,//r4
	DEEPSKYBLUE,//c4
	MEDIUMORCHID,//r5
	BLUEVIOLET,//c5
	VIOLET,//r6
	LIGHTMAGENTA,//c6
	TAN,//r7
	SIENNA,//c7
	GRAY,//r8，深灰
	BLACK,//c8，黑
	WHITE,//r9，白
	LIGHTGRAY//c9，浅灰
};

void SetColor(int n)
{
	int r, c;
	int fontColor, fillColor;
	int halfDiff = (difficulty+1)/2;
	if(n == 0)
	{
		setfillcolor(color[0]);
		return;
	}
	n--;
	r = n / difficulty;
	c = n % difficulty;
	//填充颜色
	if(colorStyle == 0)//降阶
	{
		//0 r1 c1 r2 c2
		//0  1  2  3  4
		if(r == c) fillColor = 2*r%18+1;
		else if(r < c) fillColor = 2*r%18+1;
		else fillColor = 2*c%18+2;
	}
	else if(colorStyle == 1)//按行
	{
		fillColor = 2*r%18+2;
	}
	else if(colorStyle == 2)//四分降阶
	{
		//16 15 黑 深
		//18 17 浅 白
		//if(difficulty == 3) halfDiff--;
		fillColor = 15+2*(r>=halfDiff)+(c<halfDiff);
	}
	else//统一
	{
		fillColor = 7;
	}
	//字体颜色
	if(colorStyle == 2)
	{
		r %= halfDiff;
		c %= halfDiff;
		if(r == c) fontColor = 2*r%18+1;
		else if(r < c) fontColor = 2*r%18+1;
		else fontColor = 2*c%18+2;
		if(difficulty < 8)
		{
			if(fillColor == 15) fontColor = 2*r%18+1;
			else if(fillColor == 18) fontColor = 2*c%18+2;
		}
		if(fontColor == fillColor)
		{
			if(fillColor % 2 == 1) fontColor++;
			else fontColor--;
		}
	}
	else
	{
		if(fillColor < 9 || fillColor > 16) fontColor = 16;//黑
		else fontColor = 17;//白
	}
	setcolor(color[fontColor]);
	setfillcolor(color[fillColor]);
}

int RightNumber(int r, int c)
{
	return (r == difficulty-1 && c == difficulty-1) ? 0 : r*difficulty+c+1;
}
/*
int RightR(int n)
{
	return (n == 0) ? difficulty-1 : (n-1)/difficulty;
}

int RightC(int n)
{
	return (n == 0) ? difficulty-1 : (n-1)%difficulty;
}
*/
void DrawSelection()
{
	int r, c, n;
	for(n=3; n<=10; n++)
	{
		r = (n-3)/4;
		c = (n-3)%4;
		setcolor(n == 10 ? WHITE : BLACK);
		setfillcolor(color[(n-2)*2]);
		ege_fillrect(c*sideLength, r*sideLength, sideLength, sideLength);
		if(n < 10) xyprintf(c*sideLength+xOfChar+dxOfChar, r*sideLength+yOfChar, "%d", n);
		else xyprintf(c*sideLength+xOfChar, r*sideLength+yOfChar, "%d", n);
	}
}

void DrawBoard()
{
	int r, c, n;
	for(r=0; r<difficulty; r++)
	{
		for(c=0; c<difficulty; c++)
		{
			n = board[r][c];
			//n = RightNumber(r, c);
			SetColor(n);
			ege_fillrect(c*sideLength, r*sideLength, sideLength, sideLength);
			if(n == 0);
			else if(n < 10) xyprintf(c*sideLength+xOfChar+dxOfChar, r*sideLength+yOfChar, "%d", n);
			else if(n < 100) xyprintf(c*sideLength+xOfChar, r*sideLength+yOfChar, "%d", n);
			else//设置难度鼠标在界外松开时可设置为超10阶华容
			{
				setfont(heightOfChar/2, 0, "Consolas");
				if(n < 1000) xyprintf(c*sideLength+xOfChar+dxOfChar/2, r*sideLength+yOfChar+dxOfChar, "%d", n);
				else xyprintf(c*sideLength+xOfChar, r*sideLength+yOfChar+dxOfChar, "%d", n);
				setfont(heightOfChar, 0, "Consolas");
			}
		}
	}
}

void InitWindow(int mode)
{
	int screenHeight, screenWidth;
#ifdef _WIN32
	DEVMODE dm;
	dm.dmSize = sizeof(DEVMODE);
	if(EnumDisplaySettings(NULL, ENUM_CURRENT_SETTINGS, &dm) == 0)//无法获取显示屏分辨率
	{
		screenWidth = 1920;
		screenHeight = 1080;
	}
	else
	{
		screenWidth = dm.dmPelsWidth;
		screenHeight = dm.dmPelsHeight;
	}
#else
	if (!native_desktop::screen_size(screenWidth, screenHeight))
	{
		fprintf(stderr, "Cannot determine the native desktop size. Run in a graphical session.\n");
		exit(EXIT_FAILURE);
	}
#endif
	if(mode == 0)
	{
		if(screenHeight >= 2160) sideLength = 192;
		else if(screenHeight >= 1440) sideLength = 128;
		else if(screenHeight >= 1080) sideLength = 96;
		else sideLength = 72;
		setcaption("HuaRong Road");
#ifdef _WIN32
		SetProcessDPIAware();
#endif
		//3 4 5 6
		//7 8 9 10
		initgraph(sideLength*4, sideLength*2, INIT_RENDERMANUAL);
		setbkcolor(WHITE);
		setfont(heightOfChar, 0, "Consolas");
		setbkmode(TRANSPARENT);
		ege_enable_aa(true);
	}
	else
	{
		while(sideLength*difficulty > screenWidth || sideLength*difficulty > screenHeight*10/11)
		{
			sideLength -= 8;
		}
		if(sideLength < 16) sideLength = 16;
		resizewindow(sideLength*difficulty, sideLength*difficulty);
		setfont(heightOfChar, 0, "Consolas");
	}
}

void Resize(char mode)//调整显示大小
{
	if(mode == '+')//16-48时每格调整8，192+时32
	{
		if(sideLength >= 192) sideLength += 32;
		else sideLength += 8;
	}
	else if(mode == '-')
	{
		if(sideLength > 192) sideLength -= 32;
		else if(sideLength > 16) sideLength -= 8;
	}
}

int CapsLk()
{
#ifdef _WIN32
	BYTE lpKeyState[256];
	if(GetKeyboardState(lpKeyState))
	{
		return lpKeyState[VK_CAPITAL];
	}
	else return 0;
#else
	return native_desktop::caps_lock() ? 1 : 0;
#endif
}

int IsSolvable()//丢丢hamburger算法
{
	int r1, c1, r2, c2, n = 0;
	for(r1=0; r1<difficulty; r1++)
	{
		for(c1=0; c1<difficulty; c1++)
		{
			if(board[r1][c1] == 0) continue;
			for(r2=0; r2<=r1; r2++)
			{
				for(c2=0; c2<difficulty; c2++)
				{
					if(r1 == r2 && c1 == c2) break;
					if(board[r1][c1] < board[r2][c2] || board[r2][c2] == 0)
					{
						n++;
					}
				}
			}
		}
	}
	return n%2 == (rZero+cZero)%2;
}

void InitBoard(int seed)
{
	int r, c, n;
	srand(seed);
	while(1)
	{
		for(r=0; r<difficulty; r++)
		{
			for(c=0; c<difficulty; c++)
			{
				board[r][c] = -1;
			}
		}
		rZero = rand() % difficulty;
		cZero = rand() % difficulty;
		board[rZero][cZero] = 0;
		for(n=1; n<difficulty*difficulty; )
		{
			r = rand() % difficulty;
			c = rand() % difficulty;
			if(board[r][c] == -1)
			{
				board[r][c] = n;
				n++;
			}
		}
		if(IsSolvable()) break;//判断可解性
	}
}
/*
int ManhattanDistance()//曼哈顿距离
{
	int r, c, n, d, sum = 0;
	for(r=0; r<difficulty; r++)
	{
		for(c=0; c<difficulty; c++)
		{
			n = board[r][c];
			if(n == 0) n = difficulty*difficulty-1;
			else n--;
			d = n/difficulty - r;
			if(d < 0) d *= -1;
			sum += d;
			d = n%difficulty - c;
			if(d < 0) d *= -1;
			sum += d;
		}
	}
	return sum;
}

int IsRestored(int r0, int c0)//根据着色风格判断方块已还原
{
	int r, c;
	if(r0<0 || r0>=difficulty || c0<0 || c0>difficulty) return 1;
	if(board[r0][c0] != RightNumber(r0, c0)) return 0;
	if(colorStyle == 0)//降阶
	{
		//判断该层和之前层都被还原
		if(r0 <= c0)
		{
			for(r=0; r<=r0; r++)
			{
				for(c=0; c<difficulty; c++)
				{
					if(board[r][c] != RightNumber(r, c)) return 0;
				}
			}
			for(r=r0+1; r<difficulty; r++)
			{
				for(c=0; c<r0; c++)
				{
					if(board[r][c] != RightNumber(r, c)) return 0;
				}
			}
		}
		else
		{
			for(r=0; r<=c0; r++)
			{
				for(c=0; c<difficulty; c++)
				{
					if(board[r][c] != RightNumber(r, c)) return 0;
				}
			}
			for(r=c0+1; r<difficulty; r++)
			{
				for(c=0; c<=c0; c++)
				{
					if(board[r][c] != RightNumber(r, c)) return 0;
				}
			}
		}
		return 1;
	}
	else if(colorStyle == 1)//按行
	{
		//判断该行和之前行都被还原
		for(r=0; r<=r0; r++)
		{
			for(c=0; c<difficulty; c++)
			{
				if(board[r][c] != RightNumber(r, c)) return 0;
			}
		}
		return 1;
	}
	else if(colorStyle == 2)//四分降阶
	{
		//判断该区和左上区都被还原
		int halfDiff = (difficulty+1)/2;
		if(r0 >= halfDiff && c0 >= halfDiff) return 0;//右下区必不被还原
		for(r=0; r<halfDiff; r++)//左上区必定被判断
		{
			for(c=0; c<halfDiff; c++)
			{
				if(board[r][c] != RightNumber(r, c)) return 0;
			}
		}
		if(r0 < halfDiff && c0 >= halfDiff)//判断右上区
		{
			for(r=0; r<halfDiff; r++)
			{
				for(c=halfDiff; c<difficulty; c++)
				{
					if(board[r][c] != RightNumber(r, c)) return 0;
				}
			}
		}
		if(r0 >= halfDiff && c0 < halfDiff)//判断左下区
		{
			for(r=halfDiff; r<difficulty; r++)
			{
				for(c=0; c<halfDiff; c++)
				{
					if(board[r][c] != RightNumber(r, c)) return 0;
				}
			}
		}
		return 1;
	}
	else//统一
	{
		return 0;
	}
}
*/
int CheckEnd()
{
	int r, c;
	for(r=0; r<difficulty; r++)
	{
		for(c=0; c<difficulty; c++)
		{
			if((r == difficulty-2 && c == difficulty-1) || (r == difficulty-1 && c == difficulty-2));
			else if(board[r][c] != RightNumber(r, c)) return 0;
		}
	}
	return 1;
}

void Move(int rt, int ct)//移动空白块到目标位置
{
	int r, c;
	if(rt == rZero)
	{
		if(ct < cZero && ct >= 0)
		{
			for(c=cZero; c>ct; c--)
			{
				board[rt][c] = board[rt][c-1];
			}
			board[rt][ct] = 0;
			cZero = ct;
		}
		else if(ct > cZero && ct < difficulty)
		{
			for(c=cZero; c<ct; c++)
			{
				board[rt][c] = board[rt][c+1];
			}
			board[rt][ct] = 0;
			cZero = ct;
		}
	}
	else if(ct == cZero)
	{
		if(rt < rZero && rt >= 0)
		{
			for(r=rZero; r>rt; r--)
			{
				board[r][ct] = board[r-1][ct];
			}
			board[rt][ct] = 0;
			rZero = rt;
		}
		else if(rt > rZero && rt < difficulty)
		{
			for(r=rZero; r<rt; r++)
			{
				board[r][ct] = board[r+1][ct];
			}
			board[rt][ct] = 0;
			rZero = rt;
		}
	}
	countStep++;
}

void MoveChar(char direction)
{
	if(direction == 'W') Move(rZero-1, cZero);
	else if(direction == 'A') Move(rZero, cZero-1);
	else if(direction == 'S') Move(rZero+1, cZero);
	else if(direction == 'D') Move(rZero, cZero+1);
}

void MoveString(const char* s)
{
	for(; *s; s++)
	{
		MoveChar(*s);
		if(SolveAnimation != -1)
		{
			DrawBoard();
			delay_ms(SolveAnimation);
		}
	}
}

int IsRestoredOrder(int prevOrder)//计算该坐标所在阶是否还原
{
	int r, c;
	for(c=prevOrder; c<difficulty; c++)
	{
		if(board[prevOrder][c] != RightNumber(prevOrder, c)) return 0;
	}
	for(r=prevOrder+1; r<difficulty; r++)
	{
		if(board[r][prevOrder] != RightNumber(r, prevOrder)) return 0;
	}
	return 1;
}

int RestoredOrder()//计算已还原阶数
{
	int order = 0;
	while(order < difficulty && IsRestoredOrder(order)) order++;
	return order;
}

void MoveZeroTo(int rt, int ct, int r1, int c1, int r2, int c2, int r3, int c3)//在限制范围内移动空白块(0)
{
	//降阶法就近寻路，0本身应该不会越到左上还原区去，不过需要避开一些格，由参数决定
	//(r1,c1)为左上角初步决定移动范围，(r2,c2)拓展限制，(r3,c3)为中部需要避开的单格
	//拓展限制至多有一坐标(r2或c2)与对应的(r1,c1)不同，满足则1到2的线避开
	int r, c;
	static int** wall = 0;
	//static int r1cache, c1cache;
	if(rZero == rt && cZero == ct) return;//已经在了
	if(!wall)
	{
		wall =(int**) calloc(difficulty, sizeof(int*));
		for(r=0; r<difficulty; r++)
		{
			wall[r] = (int*) calloc(difficulty, sizeof(int));
		}
		//r1cache = 0;
		//c1cache = 0;
	}
	/*if(r1 != r1cache || c1 != c1cache)//r1,c1变化较少，使用缓存减少初始化
	{
		for(r=0; r<r1; r++)
		{
			for(c=0; c<difficulty; c++)
			{
				wall[r][c] = 1;
			}
		}
		for(r=r1; r<difficulty; r++)
		{
			for(c=0; c<c1; c++)
			{
				wall[r][c] = 1;
			}
			for(c=c1; c<difficulty; c++)
			{
				wall[r][c] = 0;
			}
		}
		r1cache = r1;
		c1cache = c1;
	}*///(r1,c1)右下以外的部分用不到，无需是1
	//计算墙
	for(r=r1; r<difficulty; r++)
	{
		for(c=c1; c<difficulty; c++)
		{
			wall[r][c] = 0;
		}
	}
	if(r1 != r2 && c1 != c2);
	else if(r1 == r2 && c1 == c2) wall[r1][c1] = 1;
	else if(r1 == r2 && c1 != c2)//c1 < c2
	{
		for(c=c1; c<=c2; c++)
		{
			wall[r1][c] = 1;
		}
	}
	else if(r1 != r2 && c1 == c2)//r1 < r2
	{
		for(r=r1; r<=r2; r++)
		{
			wall[r][c1] = 1;
		}
	}
	if(r3 >= 0 && r3 < difficulty && c3 >= 0 && c3 < difficulty) wall[r3][c3] = 1;
	//直接冲可能挡一点(r3,c3)，还是朴素的搞从终点开始不断指向后续那一套罢(doge)
	static int** nextR = 0;//用的多，只分配一次，顺便初始化-1，以-1表示未访问
	static int** nextC = 0;
	static int* queueR =(int*) calloc(difficulty*difficulty, sizeof(int));
	static int* queueC =(int*) calloc(difficulty*difficulty, sizeof(int));
	if(!nextR)
	{
		nextR =(int**) calloc(difficulty, sizeof(int*));
		for(r=0; r<difficulty; r++)
		{
			nextR[r] = (int*) calloc(difficulty, sizeof(int));
		}
	}
	if(!nextC)
	{
		nextC =(int**) calloc(difficulty, sizeof(int*));
		for(r=0; r<difficulty; r++)
		{
			nextC[r] = (int*) calloc(difficulty, sizeof(int));
		}
	}
	for(r=r1; r<difficulty; r++)//只需用到右下部分
	{
		for(c=c1; c<difficulty; c++)
		{
			nextR[r][c] = -1;
			nextC[r][c] = -1;
		}
	}
	//0寻路算法
	const int dr[4] = {-1, 0, 1, 0};//WASD
	const int dc[4] = {0, -1, 0, 1};
	int front = 0, rear = 0, i, ra, ca;
	queueR[rear] = rt;
	queueC[rear] = ct;
	rear++;//终点入队
	while(front < rear)//队列非空
	{
		r = queueR[front];
		c = queueC[front];
		front++;//队首出队
		if(r == rZero && c == cZero) break;//0已访问可提前退出优化性能
		for(i=0; i<4; i++)
		{
			ra = r + dr[i];
			ca = c + dc[i];
			if(ra < r1 || ra >= difficulty || ca < c1 || ca >= difficulty) continue;//不能出界
			if(wall[ra][ca] == 1) continue;//不能是墙
			if(nextR[ra][ca] != -1 || nextC[ra][ca] != -1) continue;//不能已访问
			//入队
			nextR[ra][ca] = r;
			nextC[ra][ca] = c;
			queueR[rear] = ra;
			queueC[rear] = ca;
			rear++;
		}
	}
	//移动
	while(rZero != rt || cZero != ct)
	{
		//一格格移动以展示动画，其实很多时候可以两下移完
		Move(nextR[rZero][cZero], nextC[rZero][cZero]);
		if(SolveAnimation != -1)
		{
			DrawBoard();
			delay_ms(SolveAnimation/2);
		}
	}
}

int SearchNumber(int n, int* rn, int* cn, int r1, int c1)//搜索数字位置，可限制范围
{
	int r, c;
	for(r=r1; r<difficulty; r++)
	{
		for(c=c1; c<difficulty; c++)
		{
			if(board[r][c] == n)
			{
				*rn = r;
				*cn = c;
				return 1;
			}
		}
	}
	return 0;
}

void MoveNumberTo(int n, int rt, int ct, int r1, int c1, int r2, int c2)//在限制范围内移动数字
{
	int rn, cn, dr, dc;
	if(!SearchNumber(n, &rn, &cn, r1, c1)) return;//在范围内搜索数字位置，找不到则退出
	while(1)
	{
		//数字寻路算法，决定数字到目的地的移动方向
		//0寻路一般需绕行数字(r3,c3)，数字无需，可直来直往，故无需队列
		dr = rt-rn;
		dc = ct-cn;
		if(dr == 0 && dc == 0) break;//判断已到
		else if(dr == 0) dc = (dc > 0) - (dc < 0);//dc != 0，列向单方向，取符号
		else if(dc == 0) dr = (dr > 0) - (dr < 0);//行向单方向，降阶法不可能存在已还原块阻挡
		else//存在2方向，必须避开已还原块
		{
			//避障方向处理：含符号比较，而不是绝对值比较
			//都是正数，往更长方向；都负数，往短；一正一负，选正方向，故降阶法无需避障(r2,c2)
			if(dr > dc) dc = 0;
			else if(dr < dc) dr = 0;
			else dc = 0;//往正左上或右下方，按行
			dr = (dr > 0) - (dr < 0);//取符号，if(dr) dr = (dr < 0) ? -1 : 1;
			dc = (dc > 0) - (dc < 0);
		}
		//0寻路到数字的该方向
		MoveZeroTo(rn+dr, cn+dc, r1, c1, r2, c2, rn, cn);
		if(SolveAnimation != -1)//MoveZeroTo已有动画，此处仅加强节奏感
		{
			//DrawBoard();
			delay_ms(SolveAnimation);
		}
		//0移向数字以移动
		Move(rZero-dr, cZero-dc);
		if(SolveAnimation != -1)
		{
			DrawBoard();
			delay_ms(SolveAnimation);
		}
		//更新数字位置
		rn += dr;
		cn += dc;
	}
}

void ReduceOrder(int order)//降阶算法，降阶一次
{
	if(order >= difficulty-1 || order < 0) return;//不可能只剩一个空白块没还原
	else if(order == difficulty-2)//2阶
	{
		//回旋，实际表现为将左上数字还原并使空白块居于右下
		MoveNumberTo(RightNumber(order, order), order, order, order, order, -1, -1);
		MoveZeroTo(difficulty-1, difficulty-1, order, order, -1, -1, order, order);
	}
	else//3阶及以上
	{
		int r, c;
		/*还原行，已知
		替换法：
		先不归位倒数第二格，而是最后一格归到倒数第二格的位置，
		然后倒数第二格被带到该位置下方，然后空格在此处回旋即可归位
		但如果倒数第二格在最后一格就没法带出
		让位法：
		让行首往前下垂一格，给出行尾空间，带块归入，再空格从行尾移到行首，使整行归位
		不过行首的下垂可能需要避障的考虑更多
		参考下来，选择决策：
		先还原1~n-2，然后n到n-1的位置；
		如果n-1不在n的位置，n-1到该位置下方，0到n，然后AS；
		否则0到n下方，WDSSAAWWDSDWAAS
		注意可能原本n-1不在n的位置，而0在n的位置，一动就在了*/
		for(c=order; c<difficulty-2; c++)
		{
			MoveNumberTo(RightNumber(order, c), order, c, order, order, order, c-1);//避开还原格
		}
		if(board[order][difficulty-2] == RightNumber(order, difficulty-2)
			&& board[order][difficulty-1] == RightNumber(order, difficulty-1));//可能最后2格已自然还原，不多动
		else
		{
			MoveNumberTo(RightNumber(order, difficulty-1), order, difficulty-2, order, order, order, difficulty-3);
			if(board[order][difficulty-1] == 0 && board[order+1][difficulty-1] == RightNumber(order, difficulty-2))
			{
				MoveString("S");//0被堵角，先下来，使用String版启用动画
			}
			if(board[order][difficulty-1] != RightNumber(order, difficulty-2))
			{
				MoveNumberTo(RightNumber(order, difficulty-2), order+1, difficulty-2, order, order, order, difficulty-2);//不能直接多避1行，因为0可能在
				MoveZeroTo(order, difficulty-1, order, order, order, difficulty-2, order+1, difficulty-2);//避开那个数字
				MoveString("AS");
			}
			else
			{
				MoveZeroTo(order+1, difficulty-2, order+1, order, -1, -1, -1, -1);
				MoveString("WDSSAAWWDSDWAAS");
			}
		}
		//还原列
		if(order == difficulty-3)//最后2*3左列特殊处理
		{
			/*降阶在最后2*3区域，左列的还原可能卡住，需要将中上方块移入左下且不影响已还原方块。
			此时将空格置于中下位置，沿3*3区域顺时针旋转一圈，再上移再右移，再逆时针转一圈即可。*/
			//还原上方块
			MoveNumberTo(RightNumber(difficulty-2, order), difficulty-2, order, order+1, order, -1, -1);//可以多屏蔽1行
			if(board[difficulty-1][order] == 0 && board[difficulty-1][order+1] == RightNumber(difficulty-1, order))
			{
				MoveString("D");//0被堵角，先出来
			}
			if(board[difficulty-1][order] != RightNumber(difficulty-1, order))//下方块未自然还原
			{
				//下方块移到中上，0到中下
				MoveNumberTo(RightNumber(difficulty-1, order), difficulty-2, order+1, order+1, order, order+1, order);
				MoveZeroTo(difficulty-1, order+1, order+1, order, order+1, order, difficulty-2, order+1);
				MoveString("AWWDDSSAWDWAASSD");
			}
		}
		else
		{
			//大致对称逻辑，不过需避开上行
			for(r=order+1; r<difficulty-2; r++)//行时已还原一格
			{
				MoveNumberTo(RightNumber(r, order), r, order, order+1, order, r-1, order);
			}
			if(board[difficulty-2][order] == RightNumber(difficulty-2, order)
				&& board[difficulty-1][order] == RightNumber(difficulty-1, order));
			else
			{
				MoveNumberTo(RightNumber(difficulty-1, order), difficulty-2, order, order+1, order, difficulty-3, order);
				if(board[difficulty-1][order] == 0 && board[difficulty-1][order+1] == RightNumber(difficulty-2, order))
				{
					MoveString("D");//0被堵角，先出来
				}
				if(board[difficulty-1][order] != RightNumber(difficulty-2, order))
				{
					MoveNumberTo(RightNumber(difficulty-2, order), difficulty-2, order+1, order+1, order, difficulty-2, order);
					MoveZeroTo(difficulty-1, order, order+1, order, difficulty-2, order, difficulty-2, order+1);
					MoveString("WD");
				}
				else
				{
					MoveZeroTo(difficulty-2, order+1, order+1, order+1, -1, -1, -1, -1);
					MoveString("ASDDWWAASDSAWWD");
				}
			}
		}
	}
}

void ReducedOrderSolveStep()//降阶法降阶一次
{
	ReduceOrder(RestoredOrder());
}

void ReducedOrderSolve()//降阶法求解
{
	int restoredOrder = RestoredOrder();
	for(; restoredOrder < difficulty; restoredOrder++)
	{
		ReduceOrder(restoredOrder);
	}
}
/*
void RowFirstSolve()//层先法求解
{
	int r, c;
	for(r=0; r<difficulty-3; r++)//剩3行
	//for(r=0; r<difficulty-2; r++)//剩2行
	{
		for(c=0; c<difficulty-2; c++)
		{
			MoveNumberTo(RightNumber(r, c), r, c, r, 0, r, c-1);//避开还原格
		}
		if(board[r][difficulty-2] == RightNumber(r, difficulty-2)
			&& board[r][difficulty-1] == RightNumber(r, difficulty-1));//可能最后2格已自然还原，不多动
		else
		{
			MoveNumberTo(RightNumber(r, difficulty-1), r, difficulty-2, r, 0, r, difficulty-3);
			if(board[r][difficulty-1] == 0 && board[r+1][difficulty-1] == RightNumber(r, difficulty-2))
			{
				MoveString("S");//0被堵角，先下来
			}
			if(board[r][difficulty-1] != RightNumber(r, difficulty-2))
			{
				MoveNumberTo(RightNumber(r, difficulty-2), r+1, difficulty-2, r, 0, r, difficulty-2);//不能直接多避1行，因为0可能在
				MoveZeroTo(r, difficulty-1, r, 0, r, difficulty-2, r+1, difficulty-2);//避开那个数字
				MoveString("AS");
			}
			else
			{
				MoveZeroTo(r+1, difficulty-2, r+1, 0, -1, -1, -1, -1);
				MoveString("WDSSAAWWDSDWAAS");
			}
		}
	}
	ReducedOrderSolve();//最后3行降阶
	//最后2行串珠
}
*/
int main()
{
	int r, c, t0, t1;
	int isMoving = 0, isMoved = 0, isEnd = 0;
	int moveLock = CapsLk();
	mouse_msg mouseMsg;
	key_msg keyMsg;
	/*选择难度*/
	InitWindow(0);
	DrawSelection();
	difficulty = 0;
	while(difficulty == 0)
	{
		while(mousemsg())
		{
			mouseMsg = getmouse();
			if(mouseMsg.is_up())//选择难度
			{
				r = mouseMsg.y / sideLength;
				c = mouseMsg.x / sideLength;
				if(mouseMsg.y < 0) r--;
				if(mouseMsg.x < 0) c--;
				difficulty = 4*r+c+3;
				if(difficulty < 0) difficulty = 0;
				if(difficulty > 100) difficulty = 100;
			}
			if(mouseMsg.is_wheel() && keystate(key_control))//调整显示大小
			{
				Resize(mouseMsg.wheel > 0 ? '+' : '-');
				resizewindow(sideLength*4, sideLength*2);
				setfont(heightOfChar, 0, "Consolas");//更新字体大小
				DrawSelection();
			}
		}
		while(kbmsg())
		{
			keyMsg = getkey();
			if(keyMsg.msg == key_msg_down)
			{
				if(keyMsg.key >= '3' && keyMsg.key <= '9')//选择难度
				{
					difficulty = keyMsg.key-'3'+3;
				}
				else if(keyMsg.key >= key_num3 && keyMsg.key <= key_num9)//小键盘识别
				{
					difficulty = keyMsg.key-key_num3+3;
				}
				else if(keyMsg.key == '0' || keyMsg.key == '1' || keyMsg.key == key_num0 || keyMsg.key == key_num1)
				{
					difficulty = 10;
				}
				else if(keyMsg.key == '2' || keyMsg.key == key_num2)
				{
					difficulty = 3;
				}
				else if(keyMsg.key == key_capslock)
				{
					moveLock = !moveLock;
				}
			}
		}
		delay_ms(50);
	}
	/*游戏*/
	board =(int**) calloc(difficulty, sizeof(int*));
	for(r=0; r<difficulty; r++)
	{
		board[r] = (int*) calloc(difficulty, sizeof(int));
	}
	/*hidewindow();//测试求解start
	t0 = time(0);
	int t2 = 0;
	for(r=0, c=0; r<10000; r++)
	{
		InitBoard(r);
		ReducedOrderSolve();
		//RowFirstSolve();
		if(CheckEnd()) c++;
		t1 = time(0);
		if(t2 != t1)
		{
			printf("\r%d阶 %d局胜%d 步数%d 用时%d", difficulty, r+1, c, countStep, t1-t0);
			t2 = t1;
		}
	}
	printf("\r%d阶 %d局胜%d 步数%d 用时%d\n", difficulty, r, c, countStep, t1-t0);
	getchar();
	showwindow();//测试求解end*/
	InitBoard(time(0));
	InitWindow(1);
	DrawBoard();
	isMoving = moveLock;
	t0 = game_clock_ms();
	while(1)
	{
		while(mousemsg())
		{
			mouseMsg = getmouse();
			if(moveLock)
			{
				if(mouseMsg.is_down()) isMoving = 0;
				if(mouseMsg.is_up()) isMoving = 1;
			}
			else
			{
				if(mouseMsg.is_up()) isMoving = 0;
			}
			if((!moveLock && mouseMsg.is_down()) || (mouseMsg.is_move() && isMoving == 1))//移动
			{
				r = mouseMsg.y / sideLength;
				c = mouseMsg.x / sideLength;
				/*if(mouseMsg.is_move() && isMoving == 1 && IsRestored(r, c));
				else */Move(r, c);
				isMoving = 1;
				isMoved = 1;
			}
			if(mouseMsg.is_wheel() && keystate(key_control))//调整显示大小
			{
				Resize(mouseMsg.wheel > 0 ? '+' : '-');
				resizewindow(sideLength*difficulty, sideLength*difficulty);
				setfont(heightOfChar, 0, "Consolas");//更新字体大小
				DrawBoard();
			}
		}
		while(kbmsg())
		{
			keyMsg = getkey();
			if(keyMsg.msg == key_msg_down)
			{
				if(keyMsg.key == 'W' || keyMsg.key == 'A' || keyMsg.key == 'S' || keyMsg.key == 'D')//移动
				{
					MoveChar(keyMsg.key);
					isMoved = 1;
				}
				else if(keyMsg.key == 'R')
				{
					InitBoard(time(0));
					DrawBoard();
					t0 = game_clock_ms();
					isEnd = 0;
				}
				else if(keyMsg.key == key_capslock)
				{
					moveLock = !moveLock;
					isMoving = moveLock;
				}
				else if(keyMsg.key == 'C')
				{
					colorStyle = (colorStyle+1)%4;
					isMoved = 1;
				}
				else if(keyMsg.key == '\t')
				{
					ReducedOrderSolveStep();
					isMoved = 1;
				}
				else if(keyMsg.key == 'G')
				{
					ReducedOrderSolve();
					//RowFirstSolve();
					isMoved = 1;
				}
			}
		}
		if(isMoved == 1)
		{
			DrawBoard();
			isMoved = 0;
			if(isEnd == 1 || CheckEnd() == 1)
			{
				//游戏结束时显示用时，并且可以继续移动，归位时总显示第一次用时，调整显示大小后用时消失
				if(isEnd == 0)
				{
					t1 = game_clock_ms();
					isEnd = 1;
					delay_ms(1000);
				}
				if(CheckEnd() == 1)
				{
					setcolor(BLACK);
					setfont(heightOfChar/2, 0, "Consolas");
					//xyprintf(cZero*sideLength, rZero*sideLength, "Time", t1-t0);
					if((t1-t0)/1000 >= 1000) xyprintf(cZero*sideLength+xOfChar, rZero*sideLength+yOfChar+dxOfChar, "%d", (t1-t0+500)/1000);
					else if((t1-t0)/1000 >= 100) xyprintf(cZero*sideLength+xOfChar+dxOfChar/2, rZero*sideLength+yOfChar+dxOfChar, "%d", (t1-t0+500)/1000);
					else if((t1-t0)/1000 >= 10) xyprintf(cZero*sideLength+xOfChar, rZero*sideLength+yOfChar+dxOfChar, "%.1f", (float)(t1-t0)/1000);
					else xyprintf(cZero*sideLength+xOfChar, rZero*sideLength+yOfChar+dxOfChar, "%.2f", (float)(t1-t0)/1000);
					setfont(heightOfChar, 0, "Consolas");
				}
			}
			delay_ms(0);
		}
		else delay_ms(50);
	}
	closegraph();
	for(r=0; r<difficulty; r++)
	{
		free(board[r]);
	}
	free(board);
	return 0;
}

/*--------------------------------
更新日志：
HuaRongRoad 0.2
——新增 点击空白块的同行或同列方块时快速移动方块
——新增 根据屏幕分辨率调整显示大小
——新增 按WASD移动空白块
——新增 按数字键选择难度
——新增 Ctrl+滚轮调整显示大小
——优化 移动在鼠标任意键按下时触发
——优化 仅在移动后刷新界面
HuaRongRoad 0.3
——新增 滑动操作(鼠标按下过程中持续触发移动)
——新增 胜利时显示用时
——优化 调整紫色和粉色区分
HuaRongRoad 0.4
——新增 使用丢丢hamburger算法维持可解性
——新增 按R重置
——新增 使用动态内存分配
——优化 显示大小采用部分非线性调整
——优化 统一字体位置设计语言
——优化 默认显示大小不超过屏幕大小
——优化 移动后不再延时
HuaRongRoad 0.5
——优化 设置难度鼠标在界外松开时的3位数以上数字显示
——修复 不能正确的适配屏幕分辨率
HuaRongRoad 0.6
——新增 CapsLk键亮起时鼠标直接触发移动，按下时不触发
——新增 按C切换着色风格
——优化 默认显示大小
——修复 部分难度不显示用时
HuaRongRoad 0.7
——新增 统一着色
——优化 低难度的四分降阶着色
——优化 限制难度最大为100
——修复 设置难度鼠标在界外松开时可能闪退
HuaRongRoad 0.8
——优化 设置难度鼠标在界外松开与界内的统一性
——优化 更明显的区分深灰和浅灰
——优化 四分降阶着色对混淆层统一阶色
HuaRongRoad 0.9
——优化 简化部分代码
——优化 编译体积（使用新版EGE，自研EGE模块分离）
HuaRongRoad 0.10
——新增 按Tab降一阶，按G自动解完
HuaRongRoad 0.11
——优化 求解代码
//——新增 曼哈顿距离
//——新增 已还原方块的滑歪抵抗
//——新增 斜线滑动优化
--------------------------------*/
