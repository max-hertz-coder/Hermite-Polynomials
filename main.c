#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static void diff1_5pt(long double *d, const long double *f, size_t m, long double h)
{
    size_t i; long double inv = 1.0L/(12.0L*h);
    d[0]=(-25*f[0]+48*f[1]-36*f[2]+16*f[3]-3*f[4])*inv;
    d[1]=(-3*f[0]-10*f[1]+18*f[2]-6*f[3]+f[4])*inv;
    for(i=2;i+2<m;i++) d[i]=(f[i-2]-8*f[i-1]+8*f[i+1]-f[i+2])*inv;
    d[m-2]=(-f[m-5]+6*f[m-4]-18*f[m-3]+10*f[m-2]+3*f[m-1])*inv;
    d[m-1]=(3*f[m-5]-16*f[m-4]+36*f[m-3]-48*f[m-2]+25*f[m-1])*inv;
}

static pid_t spawn_stdin(const char *prog, const char *arg1, int *wfd)
{
    int p[2]; pid_t pid;
    if (pipe(p) < 0) _exit(1);
    pid = fork(); if (pid < 0) _exit(1);
    if (pid == 0) {
        if (dup2(p[0], 0) < 0) _exit(1);
        close(p[0]); close(p[1]);
        execl(prog, prog, arg1, (char*)NULL);
        _exit(1);
    }
    close(p[0]); *wfd = p[1];
    return pid;
}

static void wait_one(void){ while(wait(NULL)<0 && errno==EINTR){} }

int main(int argc, char **argv)
{
    const char *outdir="out";
    int N=20, no_plot=0, hs_n=0, i;
    long double xmin=-3.0L, xmax=3.0L, hs[16];

    for(i=1;i<argc;i++){
        if(!strcmp(argv[i],"-O")) outdir=argv[++i];
        else if(!strcmp(argv[i],"-N")) N=atoi(argv[++i]);
        else if(!strcmp(argv[i],"-X")) { sscanf(argv[++i],"%Lf",&xmin); sscanf(argv[++i],"%Lf",&xmax); }
        else if(!strcmp(argv[i],"-S")) { if(hs_n<16) sscanf(argv[++i],"%Lf",&hs[hs_n++]); else exit(1); }
        else if(!strcmp(argv[i],"-NP")) no_plot=1;
        else exit(1);
    }
    if(hs_n==0){ hs[0]=0.2L; hs[1]=0.1L; hs[2]=0.05L; hs[3]=0.025L; hs_n=4; }

    /* table */
    {
        int wfd; spawn_stdin("./table", outdir, &wfd);

        /* header: N xmin xmax hs_n */
        dprintf(wfd, "%d %.20Lg %.20Lg %d\n", N, xmin, xmax, hs_n);

        for(int k=0;k<hs_n;k++){
            long double L=xmax-xmin, h_req=hs[k];
            size_t ngrid=(size_t)ceill(L/h_req); if(ngrid<4) ngrid=4;
            long double h=L/(long double)ngrid;
            size_t m=ngrid+1;

            long double *x=malloc(m*sizeof(*x));
            long double *Hrec=malloc(m*sizeof(*Hrec));
            long double *Hdiff=malloc(m*sizeof(*Hdiff));
            long double *a=malloc(m*sizeof(*a)), *b=malloc(m*sizeof(*b)), *c=malloc(m*sizeof(*c));
            if(!x||!Hrec||!Hdiff||!a||!b||!c) _exit(1);

            for(size_t j=0;j<m;j++) x[j]=xmin+(long double)j*h;

            /* Hrec = H_N по рекурсии */
            if(N==0) for(size_t j=0;j<m;j++) Hrec[j]=1.0L;
            else if(N==1) for(size_t j=0;j<m;j++) Hrec[j]=2.0L*x[j];
            else{
                for(size_t j=0;j<m;j++){ a[j]=1.0L; b[j]=2.0L*x[j]; }
                for(int n=2;n<=N;n++){
                    long double t=2.0L*(long double)(n-1);
                    for(size_t j=0;j<m;j++) c[j]=2.0L*x[j]*b[j]-t*a[j];
                    { long double *tmp=a; a=b; b=c; c=tmp; }
                }
                for(size_t j=0;j<m;j++) Hrec[j]=b[j];
            }

            /* Hdiff = (-1)^N e^{x^2} d^N/dx^N e^{-x^2} */
            for(size_t j=0;j<m;j++) a[j]=expl(-x[j]*x[j]);
            for(int n=1;n<=N;n++){ diff1_5pt(b,a,m,h); { long double *t=a; a=b; b=t; } }
            for(size_t j=0;j<m;j++){
                long double s=(N&1)?-1.0L:1.0L;
                Hdiff[j]=s*expl(x[j]*x[j])*a[j];
            }

            long double maxe=0.0L, xat=x[0];
            for(size_t j=0;j<m;j++){
                long double e=fabsl(Hdiff[j]-Hrec[j]);
                if(e>maxe){ maxe=e; xat=x[j]; }
            }

            /* block header: ngrid h m maxe xat */
            dprintf(wfd, "%zu %.20Lg %zu %.20Lg %.20Lg\n", ngrid, h, m, maxe, xat);

            /* m lines: x Hrec Hdiff abs_err */
            for(size_t j=0;j<m;j++)
                dprintf(wfd, "%.20Lg %.20Lg %.20Lg %.20Lg\n",
                        x[j], Hrec[j], Hdiff[j], fabsl(Hdiff[j]-Hrec[j]));

            free(x); free(Hrec); free(Hdiff); free(a); free(b); free(c);
        }

        close(wfd);
        wait_one();
    }

    /* plot */
    if(!no_plot){
        int wfd; spawn_stdin("./plot", outdir, &wfd);
        dprintf(wfd, "0\n");
        close(wfd);
        wait_one();
    }
    return 0;
}
