#include "eva.c"
void print_q()
{
  int i; 
  struct sym* tmp;
  while(1)
    {
      tmp=dequeue();
      if(tmp!=NULL)
	{
	  switch(tmp->datatype)
	    {
	    case Int: printf("\n%d\t",(int)tmp->num);
	      break;
	    case Double: printf("\n%f\t",(double)tmp->num);
	      break;
	    case String: printf("\n%s\t",tmp->value);
	      break;
	    default: printf("\n");
	    }
	  printf("%d\t%d\t%s\n",tmp->tokentype,tmp->datatype,tmp->lexeme);
	}
      else { printf("End of Queue\n"); break;}
    }
}
void p()
{
  int i;
  for(i=16;i<=26;i++)
    printf("%f\t%d\t%d\t%s\n",sym_table[i].num,sym_table[i].tokentype,sym_table[i].datatype,sym_table[i].lexeme);
}
int main(int argc, char** argv)
{
  initialise_table();
  if(argc==1)
    {
      printf("You have to give a script file\n");
      exit(0);
    }
  src=fopen(argv[1],"r");
  buf=malloc(sizeof(char)*BUF_SIZE);
  int k=fread(buf,sizeof(char),BUF_SIZE / 2,src);
  int i;
  int t;
  
  /*initialise_table();
  if(src!=NULL)
    for(t=getNextToken();t!=EOF && t!=-100;t=getNextToken())
	printf("%d\t%s\n",t,lex);
  */
  for(t=stmt();t!=100;t=stmt());
  
  print_q();
  //p();

  //evaluator();
  
  free(buf);
 
}
