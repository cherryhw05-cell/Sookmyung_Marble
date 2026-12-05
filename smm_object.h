//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type (보드 노드 유형) */
#define SMMNODE_TYPE_LECTURE         0   //강의
#define SMMNODE_TYPE_RESTAURANT      1   //식당
#define SMMNODE_TYPE_LABORATORY      2   //실험실
#define SMMNODE_TYPE_HOME            3   //집
#define SMMNODE_TYPE_GOTOLAB         4   //실험 (실험실로 이동)
#define SMMNODE_TYPE_FOODCHANCE      5   //보충 찬스
#define SMMNODE_TYPE_FESTIVAL        6   //축제
#define SMMNODE_TYPE_MAX             7

/* object type (하나의 구조체로 표현하는 객체의 종류) */
#define SMMOBJ_TYPE_NODE             0   //보드 노드
#define SMMOBJ_TYPE_FOOD             1   //음식 카드
#define SMMOBJ_TYPE_FESTIVAL         2   //축제 카드
#define SMMOBJ_TYPE_GRADE            3   //수강 이력

/* grade */
typedef enum smmGrade {
    SMMGRADE_APLUS = 0,
    SMMGRADE_AZERO,
    SMMGRADE_AMINUS,
    SMMGRADE_BPLUS,
    SMMGRADE_BZERO,
    SMMGRADE_BMINUS,
    SMMGRADE_CPLUS,
    SMMGRADE_CZERO,
    SMMGRADE_CMINUS,
    SMMGRADE_MAX
} smmGrade_e;


//object generation
void* smmObj_genObject(char* name, int objType, int type, int credit, int energy, int grade);

//member retrieving
char* smmObj_getObjectName(void* obj);
int smmObj_getObjectObjType(void* obj);
int smmObj_getObjectType(void* obj);
int smmObj_getObjectCredit(void* obj);
int smmObj_getObjectEnergy(void* obj);
int smmObj_getObjectGrade(void* obj);

//element to string / value
char* smmObj_getTypeName(int type);
char* smmObj_getGradeName(int grade);
float smmObj_getGradePoint(int grade);


#endif /* smm_object_h */
