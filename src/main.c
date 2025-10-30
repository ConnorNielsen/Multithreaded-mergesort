#include <stdio.h>
#include <stdlib.h>
#include "lab.h"

#ifdef TEST
    #define main main_alt
#endif


int main(int argc, char **argv)
{

  if (argc < 3)
    {
      printf("usage: %s <array_size> <num_threads>", argv[0]);
      return 1;
    }
  double end = 0;
  double start = getMilliSeconds();
  myMain(argc, argv);
  end = getMilliSeconds();
  int t = atoi(argv[2]);
  
  //Format for script
  printf("%d %f\n", t, end - start);

  return 0;
}