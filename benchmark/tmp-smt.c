// turbores decode benchmark. Usage: bench THREADS BITS FILE.prores...  (BITS 12 for 4444/4444 XQ, else 10)
// Env: L = log2 downscale (0 full, 1 half, 2 quarter, 3 eighth), N = timed decodes (default 200).
#include <stdio.h>
#include <stdlib.h>
#include "turbores.h"
#ifdef _WIN32
#include <windows.h>
static double now(void){LARGE_INTEGER f,c;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&c);return (double)c.QuadPart/(double)f.QuadPart;}
#else
#include <time.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
#endif
int main(int argc,char**argv){
  if(argc<4){fprintf(stderr,"usage: bench THREADS BITS FILE.prores...\n");return 2;}
  int threads=atoi(argv[1]); int bits=atoi(argv[2]);
  int L=getenv("L")?atoi(getenv("L")):0;
  int N=getenv("N")?atoi(getenv("N")):200;
  for(int a=3;a<argc;a++){
    FILE*f=fopen(argv[a],"rb"); if(!f){fprintf(stderr,"cannot open %s\n",argv[a]);return 1;}
    fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);
    unsigned char*p=malloc(n); if(fread(p,1,n,f)!=(size_t)n){fprintf(stderr,"short read\n");return 1;} fclose(f);
    TurboresDecoder*d=turbores_decoder_create(threads,bits,TURBORES_ALL_PIXEL_FORMATS);
    if(turbores_decoder_set_downscale(d,(uint32_t)L)){fprintf(stderr,"set_downscale(%d) refused\n",L);return 1;}
    TurboresFrame*fr=turbores_frame_create();
    for(int i=0;i<3;i++) if(turbores_decode(d,fr,p,n)){fprintf(stderr,"decode error %s\n",argv[a]);return 1;}
    double best=1e9;
    for(int i=0;i<N;i++){double t0=now(); if(turbores_decode(d,fr,p,n)){fprintf(stderr,"decode error\n");return 1;} double e=now()-t0; if(e<best)best=e;}
    double dt=best*N;
    printf("%-40s L=%d threads=%d %8.1f fps\n",argv[a],L,threads,N/dt);
    turbores_frame_destroy(fr);turbores_decoder_destroy(d);free(p);
  }
  return 0;
}
