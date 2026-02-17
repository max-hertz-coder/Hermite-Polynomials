#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>

static void hlabel(char *s, size_t cap, long double h)
{
    size_t i;
    snprintf(s, cap, "%.5Lf", h);
    for(i=0;s[i];i++) if(s[i]=='.') s[i]='p';
}

int main(int argc, char **argv)
{
    const char *outdir=(argc>1)?argv[1]:"out";
    int N, hs_n, k;
    long double xmin, xmax;

    char ptxt[256], ptsv[256];
    snprintf(ptxt,sizeof(ptxt),"%s/summary.txt",outdir);
    snprintf(ptsv,sizeof(ptsv),"%s/summary.tsv",outdir);

    FILE *ftxt=fopen(ptxt,"w"), *ftsv=fopen(ptsv,"w");
    if(!ftxt||!ftsv) exit(1);

    if(scanf(" %d %Lf %Lf %d",&N,&xmin,&xmax,&hs_n)!=4) exit(1);

    fprintf(ftxt,"Hermite (variant 1)\nN=%d, x in [%.6Lg, %.6Lg]\n\n", N, xmin, xmax);
    fprintf(ftsv,"# h_used\tmax_abs_err\tx_at_max\n");

    for(k=0;k<hs_n;k++){
        size_t ngrid, m, i;
        long double h, maxe, xat;

        if(scanf(" %zu %Lf %zu %Lf %Lf",&ngrid,&h,&m,&maxe,&xat)!=5) exit(1);

        char hl[64], pcmp[256];
        hlabel(hl,sizeof(hl),h);
        snprintf(pcmp,sizeof(pcmp),"%s/compare_h%s.tsv",outdir,hl);

        FILE *fc=fopen(pcmp,"w"); if(!fc) exit(1);
        fprintf(fc,"# x\tH_rec\tH_diff\tabs_err\n");

        for(i=0;i<m;i++){
            long double x,r,d,e;
            if(scanf(" %Lf %Lf %Lf %Lf",&x,&r,&d,&e)!=4) exit(1);
            fprintf(fc,"%.17Lg\t%.17Lg\t%.17Lg\t%.17Lg\n",x,r,d,e);
        }
        fclose(fc);

        fprintf(ftxt,"h=%.10Lg (Ngrid=%zu): max_err=%.6Le at x=%.6Lg\n", h, ngrid, maxe, xat);
        fprintf(ftsv,"%.17Lg\t%.17Lg\t%.17Lg\n", h, maxe, xat);
    }

    fclose(ftxt); fclose(ftsv);
    return 0;
}
