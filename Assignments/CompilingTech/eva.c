#include "parser.c"
#define STACK_SIZE 100
#define MEM_TABLE_SIZE 100
struct sym* stack[STACK_SIZE];
int top=-1;
struct sym* tmp_mem_table[MEM_TABLE_SIZE];

struct sym* sym_malloc()
{
  struct sym* tmp;
  int i;
  tmp=(struct sym*)malloc(sizeof(struct sym));
  if(tmp!=NULL)
    for(i=0;i<MEM_TABLE_SIZE;i++)
      {
	if(tmp_mem_table[i]==NULL)
	  return tmp_mem_table[i]=tmp;
      }
  else {
    printf("Can not allocate new space\n");
    exit(0);
  }
  printf("internal error\n");
  exit(0);
}

void sym_free(struct sym* p)
{
  int i;
  for(i=0;i<MEM_TABLE_SIZE;i++)
    if(p==tmp_mem_table[i])
      {
	free(p);
	tmp_mem_table[i]=NULL;
	break;
      }
}

int push(struct sym* entry)
{
  if(top < STACK_SIZE - 1)
    stack[++top]=entry;
  else
    {
      printf("Stack full\n");
      exit(0);
    }
  return 0;
}

struct sym* pop()
{
  if(top < 0)
    {
      printf("Stack empty\n");
      exit(0);
    }
  else
    return stack[top--];
}

int op(char operator)
{
  struct sym* t1,*t2,*tmp=sym_malloc();
  if(tmp==NULL)
    return -1;
  t2=pop();
  t1=pop();
  if(t1->datatype==Int && t2->datatype==Int)
    tmp->datatype=Int;
  else if((t1->datatype==Int && t2->datatype==Double) ||
	  (t1->datatype==Double && t2->datatype==Int) ||
	  (t1->datatype==Double && t2->datatype==Double))
    tmp->datatype=Double;
  else if(t1->datatype==String && t2->datatype==String)
    {
      tmp->datatype=String;
      switch(operator)
	{
	case '+':
	  strcpy(tmp->value,t1->value);
	  strcat(tmp->value,t2->value);
	  break;
	case '=':
	  free(tmp);
	  if(t1->tokentype=IDENT)
	    strcpy(t1->value,t2->value);
	  else {
	    printf("Left value in an assignment has to be a variable\n");
	    exit(0);
	  }
	  return 0;
	default:
	  printf("Incompatible Types\n");
	  exit(0);
	}
    }
  else 
    {
      printf("Incompatible Types\n");
      exit(0);
    }
  switch(operator)
    {
    case '+': 
      tmp->num=t1->num + t2->num;
      break;
    case '-':
      tmp->num=t1->num - t2->num;
      break;
    case '*':
      tmp->num=t1->num * t2->num;
      break;
    case '/':
      tmp->datatype=Double;
      if(t2->num!=0.0)
	tmp->num=t1->num / t2->num;
      else 
	{
	  printf("Divided by zero\n");
	  exit(0);
	}
      break;
    case '=':
      free(tmp);
      if(t1->tokentype==IDENT)
	if(t1->datatype==Int)
	  t1->num=(int)t2->num;
	else t1->num=t2->num;
      else 
	{
	  printf("Left value in an assignment has to be a variable\n");
	  exit(0);
	}
      push(t1);
      return 0;
    }
  sym_free(t1);
  sym_free(t2);
  tmp->tokentype=CONST;
  push(tmp);
  return 0;
}

int invert()
{
  struct sym* tmp=pop(),*t1=sym_malloc();
  switch(tmp->datatype)
    {
    case Int:
    case Double:
      t1->num=-1*tmp->num;
      t1->tokentype=CONST;
      break;
    default:
      printf("Incompatible Types\n");
      exit(0);
    }
  push(t1);
  sym_free(tmp);
  return 0;
}

int _print()
{
  struct sym* tmp=pop();
  switch(tmp->datatype)
    {
    case Int:
      printf("%d",(int)tmp->num);
      break;
    case Double:
      printf("%f",tmp->num);
      break;
    case String:printf("%s",tmp->value);
      break;
    default:return -1;
    }
  sym_free(tmp);
  return 0;
}

int eva_for()
{
  int start,end,start_code=head;
  struct sym* t1,*t2;
  t2=pop();
  t1=pop();
  if(t1->datatype!=Int || t2->datatype!=Int)
    {
      printf("Incompatible Types,the starting and ending value in a for loop must be integers\n");
      exit(0);
    }
  end=(int)t2->num;
  start=(int)t1->num;
  if(start>end)
    {
      printf("Error! The starting value is greater than the ending value in a for loop\n");
      exit(0);
    }
  for(start;start<=end;start++)
    {
      head=start_code;
      if(t1->tokentype==IDENT)
	t1->num=start;
      evaluator();
    }
  sym_free(t1);
  sym_free(t2);
  return 0;
}

int evaluator()
{
  struct sym* tmp=NULL;
  int err=0;
  while(1)
    {
      tmp=dequeue();
      if(tmp==NULL)
	return 0;
      switch(tmp->tokentype)
	{
	case IDENT:err=push(tmp);break;
	case CONST:push(tmp);break;
	case '+':
	case '/':
	case '*':
	case '=':
	  err=op(tmp->tokentype);
	  break;
	case '-':
	  if(tmp->datatype==-1)
	    err=op(tmp->tokentype);
	  else err=invert();
	  break;
	case FOR:
	case TO:
	  break;
	case '{':
	  err=eva_for();
	  break;
	case '}':
	  top=-1;
	  return 0;
	case PRINT: _print(); break;
	case PRINTLN: _print(); printf("\n");break;
	case ';': top=-1;
	  break;
	}
      if(err)
	return -1;
    }
}
