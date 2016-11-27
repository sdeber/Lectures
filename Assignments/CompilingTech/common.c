#define IDENT  300
#define INT    301
#define DOUBLE 302
#define STRING 303
#define FOR    304
#define TO     305
#define PRINT  306
#define PRINTLN 307
#define Int    308
#define Double 309
#define String 310
#define BUF_SIZE 16000
#define CONST  311
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

struct sym {
  int datatype; //data type of variables and constants.
  int tokentype;//what kind of token is it.
  char lexeme[50];
  double num;
  char value[100]; //the place where the value of a variable or a constant is stored. 
};
struct sym sym_table[100]; 
struct sym* queue[500];
int head=0,tail=0,lineno=1;
char lex[BUF_SIZE/2];
void* buf=NULL;

struct sym* search_entry(char* lex)
{
  int i;
  for(i=0;i<100;i++)
    if(!strcmp(lex,sym_table[i].lexeme))
       return &sym_table[i];
  return NULL;
}

void set_entry(int datatype,int tokentype,char* lex,int count)
{
  sym_table[count].datatype=datatype; //use -1 to denote the type is unspecified.
  sym_table[count].tokentype=tokentype;
  strcpy(sym_table[count].lexeme,lex);
  if(tokentype==CONST)
    switch(datatype)
      {//constants
      case Int: 
	sym_table[count].num=atoi(lex);
	break;
      case Double:
	sym_table[count].num=atof(lex);
	break;
      case String:
	strcpy(sym_table[count].value,lex);
	break;
    }
}

struct sym* add_entry(int datatype,int token,char* lex)
{
  static count=16;
  struct sym* entry=search_entry(lex);
  if(entry==NULL)
    switch(token)
      {
      case IDENT:
	set_entry(datatype,IDENT,lex,count);
	break;
      case INT: 
	set_entry(Int,CONST,lex,count);
	break;
      case DOUBLE:
	set_entry(Double,CONST,lex,count);
	break;
      case STRING:
	set_entry(String,CONST,lex,count);
	break;
      }
  else if(token!=IDENT)
    return entry;
  else return NULL;
  return &sym_table[count++];    
}

void initialise_table()
{
  set_entry(-1,FOR,"for",0);
  set_entry(-1,TO,"to",1);
  set_entry(-1,PRINT,"print",2);
  set_entry(-1,PRINTLN,"println",3);
  set_entry(-1,Int,"int",4);
  set_entry(-1,Double,"double",5);
  set_entry(-1,String,"string",6);
  set_entry(-1,'+',"+",7);
  set_entry(-1,'-',"-",8);
  set_entry(-1,'*',"*",9);
  set_entry(-1,'/',"/",10);
  set_entry(-1,'=',"=",11);
  set_entry(-1,'{',"{",12);
  set_entry(-1,'}',"}",13);
  set_entry(-1,';',";",14);
  set_entry(0,'-',"-",15);
}

int iskeyword()
{
  int tmp,i;
  char* keywords[15]={"for","to","print","println","int","double",
		      "string","+","-","*","/","=","{","}",";"};
  for(i=0;i<11;i++)
    if(!(tmp=strcmp(lex,keywords[i])))
      return sym_table[i].tokentype;
  return 0;
}

struct sym* enqueue(struct sym* t)
{
  if(tail<500)
    return queue[tail++]=t;
  else return NULL;
}

struct sym* dequeue()
{
  if(head<500)
    return queue[head++];
}
