#include "common.c"
int begin=0,end=0,current_token=-1;
FILE *src=NULL;
int isalpha_(int c)
{
  if (isalpha(c) || c == '_')
    return 1;
  else
    return 0;
}

int isoperator(int c)
{
  switch (c)
    {
    case '+':
    case '-':
    case '*':
    case '/':
    case '=':
      return 1;
    default:
      return 0;
    }
}

int getNextChar()
{
  int tmp=begin;
  int count;
  if(begin >= (BUF_SIZE / 2))
    {
      count=fread(&((char*)buf)[BUF_SIZE / 2],sizeof(char),BUF_SIZE / 2,src);
      if(count<BUF_SIZE / 2)
	((char*)buf)[begin+count-1]='\0';
    }
  else if(begin >= (BUF_SIZE - 1))
    {
      count=fread(buf,sizeof(char),BUF_SIZE / 2,src);
      if(count<BUF_SIZE / 2)
	((char*)buf)[begin+count-1]='\0';
    }
  begin = (begin+1) % BUF_SIZE;
  return ((char*)buf)[tmp];
}

void unread()
{
  begin=(begin + (BUF_SIZE - 1)) % BUF_SIZE;
}

void update_end()
{
  end=begin;
}

int isdelimitor(int c)
{
  if(c==' ' || c=='\t' || c=='\n' || c==13)
    return 1;
  else
    return 0;
}

void copy_str(int begin,int end)
{
  int i=0,count=end,tmp=(begin + (BUF_SIZE -1))%BUF_SIZE;
  for(;count!=tmp;count=(count+1)%BUF_SIZE)
    lex[i++]=((char*)buf)[count];
  lex[i]='\0';
}

int getNextToken()
{
 
  char tmp;
  int state=0;
  while(1)
    {
      switch(state)
	{
	case 0: //identifiers.
	  tmp=getNextChar();
	  if(isalpha_(tmp))
	    state=1;
	  else 
	    state=10;//failed
	  break;
	case 1:
	  tmp=getNextChar();
	  if(isalpha_(tmp) || isdigit(tmp))
	    ;
	  else if(isoperator(tmp) || tmp == ')' || tmp == '}' || tmp == ';' || tmp==','|| isdelimitor(tmp) || tmp=='\0' || tmp=='(' || tmp=='{') 
	    state=2;
	  else 
	    {
	      printf("Illegal identfier at line %d\n",lineno);
	      state=100;
	    }
	  break;
	case 2:
	  {
	    int t;
	    copy_str(begin,end);
	    unread();
	    update_end();
	    t=iskeyword();
	    if(t)
	      return t;
	    else
	      return IDENT;
	  }
	case 10: //numbers
	  if(isdigit(tmp))
	    state=11;
	  else
	    state=20; //fail
	  break;
	case 11:
	  tmp=getNextChar();
	  if(isdigit(tmp))
	    ;
	  else if(tmp=='.')
	    state=12;
	  else if(isoperator(tmp) || tmp == ')' || tmp == '}' || tmp == ';' || tmp==','|| isdelimitor(tmp) || tmp=='\0') 
	    state=15;
	  else 
	    {
	      printf("Illegal number at line %d\n",lineno);
	      state=100;
	    }
	  break;
	case 12:
	  tmp=getNextChar();
	  if(isdigit(tmp))
	    state=13;
	  else 
	    {
	      printf("Illegal number at line %d\n",lineno);
	      state=100; //error,there must be a digit following a dot(.).
	    }
	  break;
	case 13:
	  tmp=getNextChar();
	  if(!isdigit(tmp))
	    if(isoperator(tmp) || tmp == ')' || tmp == '}' || tmp == ';' || tmp==','|| isdelimitor(tmp) || tmp=='\0') 
	      state=14;
	    else
	      {
		printf("Illegal number at line %d\n",lineno);
		state=100;
	      }
	  break;
	case 14:
	  copy_str(begin,end);
	  if(!isdelimitor(tmp))
	    unread();
	  update_end();
	  return DOUBLE;

	case 15:
	  copy_str(begin,end);
	  if(!isdelimitor(tmp))
	    unread();
	  update_end();
	  return INT;
	case 20: //strings
	  if(tmp=='\"')
	    {
	      state=21;
	      end=(end + 1)%BUF_SIZE;
	    }
	  else
	    state=30; //fail
	  break;
	case 21:
	  tmp=getNextChar();
	  if(tmp=='\0')
	    {
	      state=100; //missing \"
	      printf("missing \" in a string\n");
	    }
	  else if(tmp=='\"')
	    state=22;
	  else if(tmp=='\n')
	    lineno++;
	  break;
	
	case 22:
	  copy_str(begin,end);
	  update_end();
	  return STRING;
	case 30: //operators
	  if(tmp=='-')
	    state=31;
	  else if(tmp=='+'||tmp=='*'||tmp=='/' || tmp=='=')
	    {
	      lex[0]=tmp;
	      lex[1]='\0';
	      update_end();
	      return tmp;
	    }
	  else state=40;  //fail
	  break;
	case 31:
	  tmp=getNextChar();
	  if(tmp=='-')
	    state=32;  //comments
	  else
	    {
	      lex[0]='-';
	      lex[1]='\0';
	      unread();
	      update_end();
	      return '-';
	    }
	  break;
	case 32:
	  tmp=getNextChar();
	  if(tmp=='\n')
	    {update_end(); lineno++;state=0;}
	  else if(tmp=='\0')
	    state=51;
	  break;
	case 40:
	  if(tmp == '(' || tmp == ')' || tmp == '}' || tmp == '{'|| tmp == ';' || tmp==',')
	    {
	      lex[0]=tmp;
	      lex[1]='\0';
	      update_end();
	      return tmp;
	    }
	  else state=50; //fail
	  break;
	case 50:
	  if(isdelimitor(tmp))
	    {
	      if(tmp=='\n')
		lineno++;
	      update_end();
	      state=0;
	    }
	  else state=51;
	  break;	
	case 51:
	  if(tmp=='\0')
	    return EOF;
	  else state=100;
	  break;  
	case 100: 
	  exit(0); //error handlers.
	}
    }
}

int getToken()
{
  int tmp;
  if(current_token==-1) //no token left.
    return getNextToken();
  else 
    {
      tmp=current_token;current_token=-1;
      return tmp;
    }
}

