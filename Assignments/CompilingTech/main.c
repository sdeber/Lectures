#include "eva.c"

int main(int argc, char** argv)
{
  initialise_table();
  if(argc==1)
    {
      printf("You have to give a script file\n");
      exit(0);
    }
  src=fopen(argv[1],"r");
  if(src==NULL)
    {
      printf("Can not read the script file\n");
      exit(0);
    }
  buf=malloc(sizeof(char)*BUF_SIZE);
  int k=fread(buf,sizeof(char),BUF_SIZE / 2,src);
  int t;
  for(t=stmt();t!=100;t=stmt());
  evaluator();  
  free(buf);
}
