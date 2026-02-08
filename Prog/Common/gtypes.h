#ifndef __GTYPES_BOARD__
#define __GTYPES_BOARD__

#ifndef __ASSEMBLY__

#ifndef __cplusplus
typedef unsigned char  bool;
#define true   1
#define false  0

#endif

typedef unsigned char  byte;
typedef unsigned short word;
typedef unsigned int   dword;
typedef const char *CSTR;

typedef struct
       {
         byte yr;         //1
         byte mt;         //1
         byte dy;         //1
         byte hr;         //1
         byte mn;         //1  8
         byte sc;         //1
         word ml;         //2
       } TDATE;


typedef union
{
    word Val;
    byte v[2];
    struct 
    {
      byte LB;
      byte HB;
    } B;
    struct 
    {
      byte b0:1;
      byte b1:1;
      byte b2:1;
      byte b3:1;
      byte b4:1;
      byte b5:1;
      byte b6:1;
      byte b7:1;
      byte b8:1;
      byte b9:1;
      byte b10:1;
      byte b11:1;
      byte b12:1;
      byte b13:1;
      byte b14:1;
      byte b15:1;
    } bits;
} WORD_VAL, WORD_BITS;

typedef union
{
    byte Val;
    struct 
    {
      byte b0:1;
      byte b1:1;
      byte b2:1;
      byte b3:1;
      byte b4:1;
      byte b5:1;
      byte b6:1;
      byte b7:1;
    } bits;
} BYTE_VAL, BYTE_BITS;


#endif

#define ABS(w)  ((w)>0?(w):-(w))


#endif
