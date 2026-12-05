//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;
static int player_nr;

//player status
static int player_credit[MAX_PLAYER];               //누적 학점
static int player_energy[MAX_PLAYER];               //현재 에너지
static int player_position[MAX_PLAYER];             //현재 위치 (노드 번호)
static int player_experiment[MAX_PLAYER];           //실험중 상태 (1 : 실험중)
static int player_expThreshold[MAX_PLAYER];         //실험 성공 기준값
static char player_name[MAX_PLAYER][MAX_CHARNAME];

//function prototypes
int isGraduated(void);                                  //check if any player is graduated
void generatePlayers(int n, int initEnergy);            //generate a new player
void goForward(int player, int step);                   //make player go "step" steps on the board (check if player is graduated)
void printPlayerStatus(void);                           //print all player status at the beginning of each turn
float calcAverageGrade(int player);                     //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName);         //find the grade from the player's grade history
void printGrades(int player);                           //print all the grade history of the player
int rolldie(int player);
void actionNode(int player);
void tryExperiment(int player);


//---------------------------------------------------------------------------------
// 입력 보조 함수
//---------------------------------------------------------------------------------

//입력 버퍼에 남은 내용을 줄 끝까지 비움 (fflush(stdin) 대신 사용)
static void flushLine(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

//키 하나를 입력받음 (엔터만 눌러도 됨)
static int readKey(void)
{
    int c = getchar();

    if (c == EOF)
    {
        printf("\n[INFO] input closed. Exit the game.\n");
        exit(0);
    }
    if (c != '\n')
        flushLine();

    return c;
}

//보드에서 특정 유형의 첫 번째 노드 번호를 찾음 (없으면 -1)
static int findNodeByType(int type)
{
    int i;
    for (i=0; i<board_nr; i++)
    {
        if (smmObj_getObjectType(smmdb_getData(LISTNO_NODE, i)) == type)
            return i;
    }
    return -1;
}


//---------------------------------------------------------------------------------
// 플레이어 관련 함수
//---------------------------------------------------------------------------------

//GRADUATE_CREDIT 이상 이수하고 집에 도착한 플레이어 번호를 반환 (없으면 -1)
int isGraduated(void)
{
    int i;
    for (i=0; i<player_nr; i++)
    {
        if (player_credit[i] >= GRADUATE_CREDIT && player_position[i] == 0)
            return i;
    }
    return -1;
}

void generatePlayers(int n, int initEnergy)
{
    int i;

    for (i=0; i<n; i++)
    {
        printf("Input %i'th player name : ", i+1);
        while (scanf("%199s", player_name[i]) != 1)
        {
            if (feof(stdin))
            {
                printf("\n[INFO] input closed. Exit the game.\n");
                exit(0);
            }
            flushLine();
        }
        flushLine();

        player_credit[i] = 0;
        player_energy[i] = initEnergy;
        player_position[i] = 0;
        player_experiment[i] = 0;
        player_expThreshold[i] = 0;
    }
}

void printPlayerStatus(void)
{
    int i;

    printf("\n========================== PLAYER STATUS ==========================\n");
    for (i=0; i<player_nr; i++)
    {
        void* nodePtr = smmdb_getData(LISTNO_NODE, player_position[i]);

        printf("%-12s : position %2i (%s), credit %3i, energy %3i",
               player_name[i],
               player_position[i], smmObj_getObjectName(nodePtr),
               player_credit[i], player_energy[i]);
        if (player_experiment[i])
            printf(", [EXPERIMENTING : success >= %i]", player_expThreshold[i]);
        printf("\n");
    }
    printf("===================================================================\n");
}

//학점 가중 평균 평점
float calcAverageGrade(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    int creditSum = 0;
    float pointSum = 0.0f;

    for (i=0; i<len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        int credit = smmObj_getObjectCredit(gradePtr);

        creditSum += credit;
        pointSum += smmObj_getGradePoint(smmObj_getObjectGrade(gradePtr)) * credit;
    }

    if (creditSum == 0)
        return 0.0f;
    return pointSum / creditSum;
}

void printGrades(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    printf("\n------------ %s's grade history ------------\n", player_name[player]);
    if (len == 0)
    {
        printf("  (no lecture taken yet)\n");
    }
    for (i=0; i<len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf("  %-20s credit %2i, grade %s\n",
               smmObj_getObjectName(gradePtr),
               smmObj_getObjectCredit(gradePtr),
               smmObj_getGradeName(smmObj_getObjectGrade(gradePtr)));
    }
    printf("  total credit : %i, average grade : %.2f\n", player_credit[player], calcAverageGrade(player));
    printf("---------------------------------------------\n");
}

//수강 이력에서 강의를 찾음 (없으면 NULL)
void* findGrade(int player, char *lectureName)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    for (i=0; i<len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (strcmp(smmObj_getObjectName(gradePtr), lectureName) == 0)
            return gradePtr;
    }
    return NULL;
}

//강의 수강 : 랜덤 성적을 만들어 수강 이력에 저장
smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand() % SMMGRADE_MAX);
    void* gradePtr = smmObj_genObject(lectureName, SMMOBJ_TYPE_GRADE, SMMNODE_TYPE_LECTURE, credit, 0, grade);

    smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr);
    player_credit[player] += credit;

    return grade;
}


//---------------------------------------------------------------------------------
// 게임 진행 함수
//---------------------------------------------------------------------------------

int rolldie(int player)
{
    int c;
    printf(" Press any key to roll a die (press g to see grade): ");
    c = readKey();

    if (c == 'g' || c == 'G')
    {
        printGrades(player);
        printf(" Press any key to roll a die : ");
        readKey();
    }

    return (rand()%MAX_DIE + 1);
}

//step 칸만큼 이동하면서 거치는 노드 이름을 출력
//집을 지날 때마다 에너지 보충, 졸업 학점을 채운 상태로 집에 도착하면 그 자리에서 멈춤
void goForward(int player, int step)
{
    int i;

    printf(" %s moves : %s", player_name[player],
           smmObj_getObjectName(smmdb_getData(LISTNO_NODE, player_position[player])));

    for (i=0; i<step; i++)
    {
        void* nodePtr;

        player_position[player] = (player_position[player] + 1) % board_nr;
        nodePtr = smmdb_getData(LISTNO_NODE, player_position[player]);
        printf(" -> %s", smmObj_getObjectName(nodePtr));

        if (smmObj_getObjectType(nodePtr) == SMMNODE_TYPE_HOME)
        {
            int energy = smmObj_getObjectEnergy(nodePtr);
            player_energy[player] += energy;
            printf(" (home! energy +%i)", energy);

            if (player_credit[player] >= GRADUATE_CREDIT)
                break;      //졸업 : 즉시 게임 종료
        }
    }
    printf("\n");
}

//실험중 상태인 플레이어의 실험 시도
void tryExperiment(int player)
{
    void* labPtr = smmdb_getData(LISTNO_NODE, player_position[player]);
    int energy = smmObj_getObjectEnergy(labPtr);
    int die;

    printf(" %s is experimenting at %s. (success if die >= %i, energy -%i per try)\n",
           player_name[player], smmObj_getObjectName(labPtr), player_expThreshold[player], energy);
    die = rolldie(player);
    player_energy[player] -= energy;        //에너지는 음수가 될 수 있음
    printf(" --> die result : %i (energy : %i)\n", die, player_energy[player]);

    if (die >= player_expThreshold[player])
    {
        player_experiment[player] = 0;
        printf(" --> Experiment SUCCESS! %s can move now.\n", player_name[player]);
    }
    else
    {
        printf(" --> Experiment FAILED... %s stays in the lab.\n", player_name[player]);
    }
}

//action code when a player stays at a node
void actionNode(int player)
{
    void* nodePtr = smmdb_getData(LISTNO_NODE, player_position[player]);
    int type = smmObj_getObjectType(nodePtr);
    char* name = smmObj_getObjectName(nodePtr);
    int credit = smmObj_getObjectCredit(nodePtr);
    int energy = smmObj_getObjectEnergy(nodePtr);

    printf(" %s arrived at node %i : %s (%s)\n", player_name[player], player_position[player], name, smmObj_getTypeName(type));

    switch(type)
    {
        case SMMNODE_TYPE_LECTURE:
        {
            if (findGrade(player, name) != NULL)
            {
                printf(" --> %s has already taken %s.\n", player_name[player], name);
            }
            else if (player_energy[player] < energy)
            {
                printf(" --> Not enough energy to take %s (need %i, have %i).\n", name, energy, player_energy[player]);
            }
            else
            {
                int c;
                do
                {
                    printf(" Take lecture %s (credit %i, energy -%i)? take(y) / drop(n) : ", name, credit, energy);
                    c = readKey();
                } while (c != 'y' && c != 'Y' && c != 'n' && c != 'N');

                if (c == 'y' || c == 'Y')
                {
                    smmGrade_e grade;
                    player_energy[player] -= energy;
                    grade = takeLecture(player, name, credit);
                    printf(" --> %s took %s : grade %s (credit %i, energy %i)\n",
                           player_name[player], name, smmObj_getGradeName(grade), player_credit[player], player_energy[player]);
                }
                else
                {
                    printf(" --> %s dropped %s.\n", player_name[player], name);
                }
            }
            break;
        }

        case SMMNODE_TYPE_RESTAURANT:
            player_energy[player] += energy;
            printf(" --> %s ate at %s. energy +%i (energy %i)\n", player_name[player], name, energy, player_energy[player]);
            break;

        case SMMNODE_TYPE_LABORATORY:
            //실험 노드를 통해 온 것이 아니면 아무 일도 일어나지 않음
            printf(" --> Just visiting the lab.\n");
            break;

        case SMMNODE_TYPE_HOME:
            //에너지 보충은 goForward()에서 집을 지나는 순간 처리됨
            printf(" --> %s is at home.\n", player_name[player]);
            break;

        case SMMNODE_TYPE_GOTOLAB:
        {
            int labPos = findNodeByType(SMMNODE_TYPE_LABORATORY);
            if (labPos < 0)
            {
                printf(" --> There is no laboratory on the board.\n");
                break;
            }
            player_experiment[player] = 1;
            player_expThreshold[player] = rand()%MAX_DIE + 1;
            player_position[player] = labPos;
            printf(" --> Experiment time! %s moves to %s. (success threshold : %i)\n",
                   player_name[player], smmObj_getObjectName(smmdb_getData(LISTNO_NODE, labPos)), player_expThreshold[player]);
            break;
        }

        case SMMNODE_TYPE_FOODCHANCE:
        {
            void* foodPtr;
            if (food_nr <= 0)
            {
                printf(" --> There is no food card.\n");
                break;
            }
            printf(" Food chance! Press any key to pick a food card : ");
            readKey();
            foodPtr = smmdb_getData(LISTNO_FOODCARD, rand()%food_nr);
            player_energy[player] += smmObj_getObjectEnergy(foodPtr);
            printf(" --> %s picked [%s] : energy %+i (energy %i)\n", player_name[player],
                   smmObj_getObjectName(foodPtr), smmObj_getObjectEnergy(foodPtr), player_energy[player]);
            break;
        }

        case SMMNODE_TYPE_FESTIVAL:
        {
            void* festPtr;
            if (festival_nr <= 0)
            {
                printf(" --> There is no festival card.\n");
                break;
            }
            printf(" Festival! Press any key to pick a festival card : ");
            readKey();
            festPtr = smmdb_getData(LISTNO_FESTCARD, rand()%festival_nr);
            printf(" --> MISSION : %s\n", smmObj_getObjectName(festPtr));
            printf(" Press any key when the mission is completed : ");
            readKey();
            break;
        }

        default:
            break;
    }
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn;
    int winner;
    int i;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    srand((unsigned int)time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (4 == fscanf(fp, "%199s %i %i %i", name, &type, &credit, &energy)) //read a node parameter set
    {
        //store the parameter set
        void* nodePtr = smmObj_genObject(name, SMMOBJ_TYPE_NODE, type, credit, energy, 0);
        smmdb_addTail(LISTNO_NODE, nodePtr);
    }
    fclose(fp);
    board_nr = smmdb_len(LISTNO_NODE);

    for (i=0; i<board_nr; i++)
    {
        void* nodePtr = smmdb_getData(LISTNO_NODE, i);
        printf("=> %2i. %-20s (%-10s) credit %2i, energy %2i\n", i,
               smmObj_getObjectName(nodePtr),
               smmObj_getTypeName(smmObj_getObjectType(nodePtr)),
               smmObj_getObjectCredit(nodePtr),
               smmObj_getObjectEnergy(nodePtr));
    }
    printf("Total number of board nodes : %i\n", board_nr);

    if (board_nr == 0 || smmObj_getObjectType(smmdb_getData(LISTNO_NODE, 0)) != SMMNODE_TYPE_HOME)
    {
        printf("[ERROR] the first node of the board should be 'home' type.\n");
        return -1;
    }


    //1-2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (2 == fscanf(fp, "%199s %i", name, &energy)) //read a food parameter set
    {
        //store the parameter set
        void* foodPtr = smmObj_genObject(name, SMMOBJ_TYPE_FOOD, 0, 0, energy, 0);
        smmdb_addTail(LISTNO_FOODCARD, foodPtr);
    }
    fclose(fp);
    food_nr = smmdb_len(LISTNO_FOODCARD);

    for (i=0; i<food_nr; i++)
    {
        void* foodPtr = smmdb_getData(LISTNO_FOODCARD, i);
        printf("=> %2i. %-20s energy %+i\n", i, smmObj_getObjectName(foodPtr), smmObj_getObjectEnergy(foodPtr));
    }
    printf("Total number of food cards : %i\n", food_nr);


    //1-3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (1 == fscanf(fp, "%199s", name)) //read a festival card string
    {
        //store the parameter set
        void* festPtr = smmObj_genObject(name, SMMOBJ_TYPE_FESTIVAL, 0, 0, 0, 0);
        smmdb_addTail(LISTNO_FESTCARD, festPtr);
    }
    fclose(fp);
    festival_nr = smmdb_len(LISTNO_FESTCARD);

    for (i=0; i<festival_nr; i++)
    {
        printf("=> %2i. %s\n", i, smmObj_getObjectName(smmdb_getData(LISTNO_FESTCARD, i)));
    }
    printf("Total number of festival cards : %i\n", festival_nr);


    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        //input player number to player_nr
        printf("\nInput player no. (1~%i) : ", MAX_PLAYER);
        if (scanf("%i", &player_nr) != 1)
        {
            if (feof(stdin))
                return 0;
            player_nr = 0;
        }
        flushLine();
    }
    while (player_nr <= 0 || player_nr > MAX_PLAYER);

    //시작 에너지 = 집 노드의 보충 에너지
    generatePlayers(player_nr, smmObj_getObjectEnergy(smmdb_getData(LISTNO_NODE, 0)));


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    turn = 0;
    while ((winner = isGraduated()) < 0) //is anybody graduated?
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();
        printf("\n[ %s's turn ]\n", player_name[turn]);

        //4-2. experiment (실험중이면 실험 시도, 실패하면 이동 불가)
        if (player_experiment[turn])
        {
            tryExperiment(turn);
            if (player_experiment[turn])
            {
                turn = (turn + 1) % player_nr;
                continue;
            }
        }

        //4-3. die rolling
        die_result = rolldie(turn);
        printf(" --> die result : %i\n", die_result);

        //4-4. go forward
        goForward(turn, die_result);

        //졸업 학점을 채우고 집에 도착하면 즉시 종료
        if (isGraduated() >= 0)
            continue;

        //4-5. take action at the destination node of the board
        actionNode(turn);

        //4-6. next turn
        turn = (turn + 1) % player_nr;
    }


    //4. game end ---------------------------------------------------------------------------------
    printf("\n\n*******************************************************************\n");
    printf("  GAME OVER! %s graduated with %i credits!\n", player_name[winner], player_credit[winner]);
    printf("*******************************************************************\n");
    printGrades(winner);

    return 0;
}
