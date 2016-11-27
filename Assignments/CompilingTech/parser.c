#include "scanner.c"


void parse_id(int token,char* lexeme)
{
  struct sym* tmp=search_entry(lexeme);
  switch(token)
    {
    case IDENT:
      if(tmp==NULL)
	{
	  printf("Line: %d Variable %s Not Declared\n",lineno,lexeme);
	  exit(0);
	}
      else enqueue(tmp);
      break;
    case INT:
    case DOUBLE:
    case STRING:
      enqueue(add_entry(CONST,token,lexeme));
      break;
    default:
      exit(0);
    }
}
void r();
void expr();
void term();
void factor();
void a();
void _t();

void r()
{
  int t=getToken();
  char lexeme[2];
  if(t=='=')
    {
      strcpy(lexeme,lex);
      expr();
      enqueue(search_entry(lexeme));
    }
  else if(t=='-' || t=='+')
    {current_token=t; a();}
  else if(t=='/' || t=='*')
    {
      current_token=t; 
      _t();
      a();
    }
  else current_token=t; //token not used.
}

void expr()
{
  factor();
  r();
}

void term()
{
  factor();
   _t();
}
//<a>::=+|-<term> | empty
void a()
{
  int t=getToken();
  char lexeme[2];
  if(t=='-' || t=='+')
    {
      strcpy(lexeme,lex);
      term();
      enqueue(search_entry(lexeme)); //insert the operator.
      a();
    }
  else  current_token=t; //token not used at this stage. empty production.
   
  
}

void factor()
{
  int t=getToken();
  if(t=='-')
    {
      
      t=getToken();
      if(t!=INT && t!=DOUBLE && t!=IDENT &&t!=STRING)
	{
	  printf("Line:%d Expecting a idenfier or constants\n",lineno);
	  exit(0);
	}
      parse_id(t,lex);
      enqueue(&sym_table[15]);
    }
  else if(t==INT || t==DOUBLE || t== IDENT || t==STRING)
    parse_id(t,lex);
  else if(t=='(')
    {
      expr(); 
      t=getToken();
      if(t!=')')
	{
	  printf("Line: %d Missing right parenthesis\n",lineno);
	  exit(0);
	}
    }
  else 
    {
      printf("Line: %d Expecting a idenfier or constants %s\n",lineno);
      exit(0);
    }
}
//<_t>::=*|/<factor>|empty
void _t()
{
  int t=getToken();
  char lexeme[2];
  if(t=='/' || t=='*')
    {
      strcpy(lexeme,lex);
      factor();
      enqueue(search_entry(lexeme)); //insert the operator.
      _t(); 
    }
  else current_token=t; //empty production.
}

void print()
{
  int t=getToken();
  expr();
  enqueue(&sym_table[2]);
}

void println()
{
  int t=getToken();
  expr();
  enqueue(&sym_table[3]);
}

//parse declaration
//<varlist>::= IDENT [','<varlist>];

void varlist(int type)
{
  int t=getToken();
  struct sym* tmp;
  if(t!=IDENT)
    {
      printf("Line: %d Expecting identfiers in a declaration\n",lineno);
      exit(0);
    }
  tmp=add_entry(type,t,lex);
  if(tmp==NULL)
    {
      printf("Line: %d Variable %s has been declared before\n",lineno,lex);
      exit(0);
    }
  t=getToken();
  if(t=='=')
    { 
      enqueue(tmp);
      expr();
      enqueue(&sym_table[11]);
    }
  else if(t==',')
    { 
      switch(type)
	{
	case Int:
	  tmp->num=0;
	  break;
	case Double:
	  tmp->num=0.0;
	  break;
	case String:
	  tmp->value[0]='\0';
	  break;
	}
      varlist(type);
    }
  else current_token=t;
  t=getToken();
  if(t==',')
    {
      enqueue(&sym_table[14]);
      varlist(type);
    }
    else current_token=t;
}


void declaration()
{
  int t=getToken();
  varlist(t);
}

void for_body()
{
  int t=getToken();
  if(t=='{')
    {
      enqueue(search_entry(lex));
      while(1)
	{
	  t=getToken();
	  if(t!='}')
	    if(t!=EOF)
	      current_token=t;
	    else {  printf("Line: %d Missing }\n",lineno); exit(0); }
	  else {enqueue(&sym_table[13]); break;}
	  stmt();
	}
    }
  else 
    { 
      printf("Line: %d Missing {\n",lineno);  
      exit(0);
    }
}

void _for()
{
  int t=getToken();
  enqueue(search_entry(lex));
  expr();
  t=getToken();
  if(t==TO)
    enqueue(search_entry(lex));
  else 
    { printf("Line: %d Missing TO phase in a FOR statement\n",lineno); exit(0); }
  expr();
  for_body();
}

int stmt()
{
  int t=getToken();
  current_token=t;
  switch(t)
    {
    case PRINT:
      print();
      break;
    case PRINTLN:
      println();
      break;
    case FOR:
      _for();
      return 0;
    case Int:
    case Double:
    case String:
      declaration();
      break;
    case IDENT:
    case INT:
    case DOUBLE:
    case STRING:
    case '-':
    case '(':
      expr();
      break;
    case EOF:
      return 100;
    }
  //missing ';'
  t=getToken();
  if(t!=';')
    { 
      printf("Line: %d Missing ;\n",lineno);
      exit(0); 
    }
  else {enqueue(search_entry(lex));return 0;}
}
