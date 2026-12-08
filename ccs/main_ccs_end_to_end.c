/* Beginner-friendly first FULL six-GCC feature + CNN demo for TMS320C6748.
 * It uses FOUR PRE-SAVED synthetic signal pairs in dsp_signal_fixture.h.
 * It performs no live microphone acquisition; results are not a DSP-board
 * measurement until run in CCS on a physical TMS320C6748.
 *
 * Compile this main with cnn_inference.c and cnn_weights.h.
 * IMPORTANT: DO NOT compile verify_cnn_main.c in this project (two mains).
 *
 * Pipeline and feature weighting/normalization adapted to exactly match
 * the train_export.py provided with the training package; NOT an exact
 * reproduction of the larger CNN in the cited paper.
 */
#include <stdio.h>
#include <math.h>
#include "dsp_signal_fixture.h"

#define N 64
#define BINS 128
#define FRAMES 4
#define NLAGS 47
#define METHODS 6
#define PI 3.14159265358979323846f
#define EPS 1.0e-7f

typedef struct { float re, im; } Complex;
static float sineTable[BINS], cosineTable[BINS], window[N];
static float p1[BINS],p2[BINS];
/* cross = FFT(y)*conj(FFT(x)), so positive index denotes y delayed */
static Complex cross[BINS];
static Complex X[BINS],Y[BINS];
static float feat[METHODS][NLAGS];
static float cnnScores[NLAGS];
int cnn_predict_delay(const float features[6][47], float scores[47]);

static void initialize_tables(void) {
    int i;
    for(i=0;i<N;i++) window[i]=0.54f-0.46f*cosf(2.0f*PI*i/(N-1));
    for(i=0;i<BINS;i++) {
        cosineTable[i]=cosf(2.0f*PI*i/BINS);
        sineTable[i]=sinf(2.0f*PI*i/BINS);
    }
}

static void dft_64(const float input[N],Complex output[BINS]) {
    int k,n;
    float mean=0.0f;
    for(n=0;n<N;n++) mean+=input[n];
    mean/=N;
    for(k=0;k<BINS;k++) {
        float re=0.0f, im=0.0f;
        for(n=0;n<N;n++) {
            int index=(k*n)%BINS;
            float a=(input[n]-mean)*window[n];
            re+=a*cosineTable[index];
            im-=a*sineTable[index];
        }
        output[k].re=re;output[k].im=im;
    }
}

static void accumulate_spectra(void) {
    int f,k;
    for(k=0;k<BINS;k++) {
        p1[k]=0.0f; p2[k]=0.0f;
        cross[k].re=0.0f;cross[k].im=0.0f;
    }
    for(f=0;f<FRAMES;f++) {
        dft_64(fixture_signal1[f],X);
        dft_64(fixture_signal2[f],Y);
        for(k=0;k<BINS;k++) {
            float xr=X[k].re, xi=X[k].im;
            float yr=Y[k].re, yi=Y[k].im;
            p1[k]+=xr*xr+xi*xi;
            p2[k]+=yr*yr+yi*yi;
            cross[k].re+=yr*xr+yi*xi;
            cross[k].im+=yi*xr-yr*xi;
        }
    }
    for(k=0;k<BINS;k++) {
        p1[k]/=FRAMES; p2[k]/=FRAMES;
        cross[k].re/=FRAMES; cross[k].im/=FRAMES;
    }
}

static void extract_features(void) {
    int k,m,j,lag;
    float temp[NLAGS], scale[METHODS][BINS];
    /* The order must equal Python: Roth, SCOT, Improved SCOT,
     * PHAT, Parameterized PHAT, Maximum Likelihood. */
    for(k=0;k<BINS;k++) {
        float s1=p1[k],s2=p2[k];
        float mag=sqrtf(cross[k].re*cross[k].re+cross[k].im*cross[k].im);
        float coh=mag/(sqrtf(s1*s2)+EPS);
        float g=s1*s2+EPS;
        scale[0][k]=1.0f/(s1+EPS);
        scale[1][k]=1.0f/(sqrtf(s1*s2)+EPS);
        scale[2][k]=1.0f/powf(g,0.75f);
        scale[3][k]=1.0f/(mag+EPS);
        scale[4][k]=1.0f/powf(mag+EPS,0.55f);
        scale[5][k]=(coh*coh)/(mag*(1.0f-coh*coh)+EPS);
    }
    for(m=0;m<METHODS;m++) {
        float biggest=0.0f;
        /* IDFT only over 47 required lags. */
        for(j=0;j<NLAGS;j++) {
            float sum=0.0f;
            lag=j-23;
            for(k=0;k<BINS;k++) {
                int index=(k*(lag+BINS))%BINS;
                float re=cross[k].re*scale[m][k];
                float im=cross[k].im*scale[m][k];
                sum+=re*cosineTable[index]-im*sineTable[index];
            }
            temp[j]=sum/BINS;
            if(fabsf(temp[j])>biggest)biggest=fabsf(temp[j]);
        }
        if(biggest<EPS)biggest=EPS;
        for(j=0;j<NLAGS;j++)feat[m][j]=temp[j]/biggest;
    }
}

int main(void) {
    int m,j,delay, largestMethod=0;
    float biggest=0.0f, diffMax=0.0f;
    initialize_tables();
    accumulate_spectra();
    extract_features();
    for(m=0;m<METHODS;m++) {
        for(j=0;j<NLAGS;j++) {
            float d=fabsf(feat[m][j]-fixture_features[m][j]);
            if(d>diffMax)diffMax=d;
        }
    }
    delay=cnn_predict_delay(feat,cnnScores);
    for(j=0;j<NLAGS;j++) {
        if(j==0 || cnnScores[j]>biggest) {
            biggest=cnnScores[j];largestMethod=j;
        }
    }
    printf("FULL SIX-GCC + CNN TEST\n");
    printf("Known delay from fixture = %d samples\n",fixture_true_delay);
    printf("Predicted CNN delay      = %d samples\n",delay);
    printf("Max feature diff vs Python = %.9g\n",diffMax);
    printf("Feature parity: %s (tolerance 0.001)\n",diffMax<0.001f?"PASS":"FAIL");
    printf("CNN output index %d, delay %d, score %.6f\n",largestMethod,largestMethod-23,biggest);
    printf("NOTICE: One fixture is not a reliable measure of CNN accuracy.\n");
    return diffMax<0.001f ? 0:1;
}
