//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

static char smmNodeName[SMMNODE_TYPE_MAX][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "gotolab",
    "foodchance",
    "festival"
};

static char smmGradeName[SMMGRADE_MAX][MAX_CHARNAME] = {
    "A+",
    "A0",
    "A-",
    "B+",
    "B0",
    "B-",
    "C+",
    "C0",
    "C-"
};

//평점 (4.3 만점 기준)
static float smmGradePoint[SMMGRADE_MAX] = {
    4.3f, 4.0f, 3.7f,
    3.3f, 3.0f, 2.7f,
    2.3f, 2.0f, 1.7f
};

// 구조체 선언 : 노드, 음식카드, 축제카드, 수강 이력을 모두 이 한 형태로 표현
// (이 파일 안에서만 사용 가능)
typedef struct smmObject {
    char name[MAX_CHARNAME];    //노드 이름 / 음식 이름 / 축제 미션 / 강의 이름
    int objType;                //객체 종류 (SMMOBJ_TYPE_xxx)
    int type;                   //노드 유형 (SMMNODE_TYPE_xxx)
    int credit;                 //학점
    int energy;                 //소요/보충 에너지
    int grade;                  //성적 (수강 이력에서만 사용)
} smmObject_t;


//object generation
void* smmObj_genObject(char* name, int objType, int type, int credit, int energy, int grade)
{
    smmObject_t* ptr = (smmObject_t*)malloc(sizeof(smmObject_t));
    if (ptr == NULL)
        return NULL;

    strncpy(ptr->name, name, MAX_CHARNAME - 1);
    ptr->name[MAX_CHARNAME - 1] = '\0';
    ptr->objType = objType;
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return ptr;
}


//member retrieving
char* smmObj_getObjectName(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->name;
}

int smmObj_getObjectObjType(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->objType;
}

int smmObj_getObjectType(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->type;
}

int smmObj_getObjectCredit(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->credit;
}

int smmObj_getObjectEnergy(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->energy;
}

int smmObj_getObjectGrade(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->grade;
}


//element to string / value
char* smmObj_getTypeName(int type)
{
    if (type < 0 || type >= SMMNODE_TYPE_MAX)
        return "unknown";
    return smmNodeName[type];
}

char* smmObj_getGradeName(int grade)
{
    if (grade < 0 || grade >= SMMGRADE_MAX)
        return "?";
    return smmGradeName[grade];
}

float smmObj_getGradePoint(int grade)
{
    if (grade < 0 || grade >= SMMGRADE_MAX)
        return 0.0f;
    return smmGradePoint[grade];
}
