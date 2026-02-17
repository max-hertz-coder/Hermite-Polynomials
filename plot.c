#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>

static void hlabel(char *s, size_t cap, long double h)
{
    size_t i;
    snprintf(s, cap, "%.5Lf", h);
    for(i=0;s[i];i++) if(s[i]=='.') s[i]='p';
}

static void gp_summary(const char *png, const char *tsv)
{
    FILE *gp=popen("gnuplot","w"); if(!gp) return;
    fprintf(gp,"set term pngcairo size 1000,700\nset output '%s'\nset grid\n",png);
    fprintf(gp,"set logscale x\nset logscale y\nset xlabel 'h'\nset ylabel 'max abs err'\n");
    fprintf(gp,"set datafile commentschars '#'\nplot '%s' u 1:2 w lp title 'max err'\n",tsv);
    pclose(gp);
}

static void gp_compare(const char *png, const char *tsv)
{
    FILE *gp=popen("gnuplot","w"); if(!gp) return;
    fprintf(gp,"set term pngcairo size 1000,700\nset output '%s'\nset grid\nset xlabel 'x'\n",png);
    fprintf(gp,"plot '%s' u 1:2 w l title 'rec', '' u 1:3 w l title 'diff'\n",tsv);
    pclose(gp);
}

static void gp_err(const char *png, const char *tsv)
{
    FILE *gp=popen("gnuplot","w"); if(!gp) return;
    fprintf(gp,"set term pngcairo size 1000,700\nset output '%s'\nset grid\nset xlabel 'x'\nset logscale y\n",png);
    fprintf(gp,"plot '%s' u 1:(($4<1e-18)?1e-18:$4) w l title 'abs err'\n",tsv);
    pclose(gp);
}

int main(int argc, char **argv)
{
    const char *outdir=(argc>1)?argv[1]:"out";
    int dummy; scanf(" %d",&dummy);

    char ptsv[256], psum[256];
    snprintf(ptsv,sizeof(ptsv),"%s/summary.tsv",outdir);
    snprintf(psum,sizeof(psum),"%s/summary.png",outdir);

    gp_summary(psum, ptsv);

    FILE *f=fopen(ptsv,"r"); if(!f) return 0;
    char line[512];

    while(fgets(line,sizeof(line),f)){
        long double h, me, xa;
        if(line[0]=='#') continue;
        if(sscanf(line," %Lf %Lf %Lf",&h,&me,&xa)!=3) continue;

        char hl[64], tsv[256], p1[256], p2[256];
        hlabel(hl,sizeof(hl),h);
        snprintf(tsv,sizeof(tsv),"%s/compare_h%s.tsv",outdir,hl);
        snprintf(p1,sizeof(p1),"%s/compare_h%s.png",outdir,hl);
        snprintf(p2,sizeof(p2),"%s/error_h%s.png",outdir,hl);

        gp_compare(p1, tsv);
        gp_err(p2, tsv);
        (void)me; (void)xa;
    }

    fclose(f);
    return 0;
}
