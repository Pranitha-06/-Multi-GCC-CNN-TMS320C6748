/* Beginner-friendly Multi-GCC time delay estimation
   For Code Composer Studio / TMS320C6748 (standard C only).
   No microphones, ML, or bitwise operators.
   Direct DFT/IDFT is used for clarity, rather than FFT.
   Adds peak-quality-based adaptive fusion while retaining fixed fusion.
*/
#include <stdio.h>
#include <math.h>
#include <stdlib.h>

#define N 64
#define FFT_N 128
#define FRAMES 4
#define TRIALS 5
#define MAX_DELAY 20
#define PI 3.14159265358979323846
#define EPS 0.000001

typedef struct { float real; float imag; } Complex;

static float signal1[N], signal2[N], window[N];
static float cosineTable[FFT_N], sineTable[FFT_N];
static Complex spectrum1[FFT_N], spectrum2[FFT_N];
static Complex crossPower[FFT_N];
static float power1[FFT_N], power2[FFT_N];
static float resultGCC[FFT_N], resultPHAT[FFT_N];
static float resultSCOT[FFT_N], resultFusion[FFT_N];
static float resultAdaptive[FFT_N];
static float resultConfidence[FFT_N];
static int usedFallback = 0;
static float adaptiveWeights[3];

/* Fixed-seed pseudorandom noise using ordinary arithmetic. */
static float randomValue(void) {
    return (float)rand() / (float)RAND_MAX;
}

/* Approximate zero-mean noise; no bit manipulation. */
static float noiseValue(void) {
    int i;
    float sum = 0.0;
    for (i = 0; i < 12; i++) sum += randomValue();
    return sum - 6.0;
}

void makeWindow(void) {
    int i;
    for (i = 0; i < N; i++)
        window[i] = 0.54f - 0.46f * cosf(2.0f * PI * i / (N - 1));
    for (i = 0; i < FFT_N; i++) {
        cosineTable[i] = cosf(2.0f * PI * i / FFT_N);
        sineTable[i] = sinf(2.0f * PI * i / FFT_N);
    }
}

/* Generate paired broadband signals with a known delay and noise. */
void generateSignals(int delay, float snrDB) {
    float clean[N], power = 0.0, noiseAmplitude;
    int i;
    for (i = 0; i < N; i++) {
        clean[i] = noiseValue();
        power += clean[i] * clean[i];
    }
    power /= N;
    noiseAmplitude = sqrtf(power / powf(10.0, snrDB / 10.0));
    for (i = 0; i < N; i++) {
        signal1[i] = clean[i] + noiseAmplitude * noiseValue();
        signal2[i] = (i >= delay ? clean[i - delay] : 0.0)
                     + noiseAmplitude * noiseValue();
    }
}

/* Basic preprocessing: removes DC offset (not broadband noise). */
void removeDC(float signal[]) {
    float mean = 0.0;
    int i;
    for (i = 0; i < N; i++) mean += signal[i];
    mean /= N;
    for (i = 0; i < N; i++) signal[i] -= mean;
}

/* DFT written with simple loops to avoid FFT bit-reversal logic. */
void dft(float signal[], Complex output[]) {
    int k, n;
    for (k = 0; k < FFT_N; k++) {
        output[k].real = 0.0;
        output[k].imag = 0.0;
        for (n = 0; n < N; n++) {
            int index = (k * n) % FFT_N;
            float value = signal[n] * window[n];
            output[k].real += value * cosineTable[index];
            output[k].imag -= value * sineTable[index];
        }
    }
}

/* Real-valued IDFT of cross spectrum. */
void idft(Complex input[], float output[]) {
    int lag, k;
    for (lag = 0; lag < FFT_N; lag++) {
        float sum = 0.0;
        for (k = 0; k < FFT_N; k++) {
            int index = (k * lag) % FFT_N;
            sum += input[k].real * cosineTable[index]
                 - input[k].imag * sineTable[index];
        }
        output[lag] = sum / FFT_N;
    }
}

/* Average cross spectra over multiple independently generated frames. */
void calculateSpectra(int delay, float snrDB) {
    int frame, k;
    for (k = 0; k < FFT_N; k++) {
        crossPower[k].real = crossPower[k].imag = 0.0;
        power1[k] = power2[k] = 0.0;
    }
    for (frame = 0; frame < FRAMES; frame++) {
        generateSignals(delay, snrDB);
        removeDC(signal1);
        removeDC(signal2);
        dft(signal1, spectrum1);
        dft(signal2, spectrum2);
        for (k = 0; k < FFT_N; k++) {
            float a = spectrum1[k].real;
            float b = spectrum1[k].imag;
            float c = spectrum2[k].real;
            float d = spectrum2[k].imag;
            /* spectrum2 * conjugate(spectrum1): delayed signal -> positive lag */
            crossPower[k].real += c*a + d*b;
            crossPower[k].imag += d*a - c*b;
            power1[k] += a*a + b*b;
            power2[k] += c*c + d*d;
        }
    }
    for (k = 0; k < FFT_N; k++) {
        crossPower[k].real /= FRAMES;
        crossPower[k].imag /= FRAMES;
        power1[k] /= FRAMES;
        power2[k] /= FRAMES;
    }
}

void gcc(float output[]) {
    idft(crossPower, output);
}

void gccPHAT(float output[]) {
    Complex weighted[FFT_N];
    int k;
    for (k = 0; k < FFT_N; k++) {
        float re = crossPower[k].real;
        float im = crossPower[k].imag;
        float magnitude = sqrtf(re*re + im*im) + EPS;
        weighted[k].real = re / magnitude;
        weighted[k].imag = im / magnitude;
    }
    idft(weighted, output);
}

void gccSCOT(float output[]) {
    Complex weighted[FFT_N];
    int k;
    for (k = 0; k < FFT_N; k++) {
        float scale = sqrtf(power1[k] * power2[k]) + EPS;
        weighted[k].real = crossPower[k].real / scale;
        weighted[k].imag = crossPower[k].imag / scale;
    }
    idft(weighted, output);
}

int indexForLag(int lag) {
    return lag >= 0 ? lag : FFT_N + lag;
}

/* Give all methods a comparable numerical range before fusion. */
void normalize(float output[]) {
    float largest = 0.0;
    int lag;
    for (lag = -MAX_DELAY; lag <= MAX_DELAY; lag++) {
        float value = fabsf(output[indexForLag(lag)]);
        if (value > largest) largest = value;
    }
    if (largest < EPS) return;
    for (lag = -MAX_DELAY; lag <= MAX_DELAY; lag++)
        output[indexForLag(lag)] /= largest;
}

void multiGCCFusion(void) {
    int lag;
    for (lag = -MAX_DELAY; lag <= MAX_DELAY; lag++) {
        int i = indexForLag(lag);
        resultFusion[i] = 0.2 * resultGCC[i]
                        + 0.5 * resultPHAT[i]
                        + 0.3 * resultSCOT[i];
    }
}

/* Peak contrast: measure how clearly one peak stands above other lags.
   Exclude the peak and its immediate two neighbours from the noise estimate.
   This is a heuristic, not proof that the peak is at the correct delay. */
float peakQuality(float output[]) {
    int lag, bestLag = 0, count = 0;
    float peak = -1.0e30f;
    float mean = 0.0f, variance = 0.0f;
    for (lag = -MAX_DELAY; lag <= MAX_DELAY; lag++) {
        float v = output[indexForLag(lag)];
        if (v > peak) { peak = v; bestLag = lag; }
    }
    for (lag = -MAX_DELAY; lag <= MAX_DELAY; lag++) {
        if (abs(lag - bestLag) <= 2) continue;
        mean += output[indexForLag(lag)];
        count++;
    }
    if (count == 0) return 0.0f;
    mean /= (float)count;
    for (lag = -MAX_DELAY; lag <= MAX_DELAY; lag++) {
        float difference;
        if (abs(lag - bestLag) <= 2) continue;
        difference = output[indexForLag(lag)] - mean;
        variance += difference * difference;
    }
    variance /= (float)count;
    if (peak <= mean) return 0.0f;
    return (peak - mean) / (sqrtf(variance) + 0.01f);
}

/* Use signal-dependent peak quality to weight the three GCC functions.
   0.1 minimum unnormalised weight prevents completely dropping a method.
   Scores are capped to prevent one very sharp peak from dominating. */
void adaptiveGCCFusion(void) {
    float quality[3];
    float sum;
    float *outputs[3] = { resultGCC, resultPHAT, resultSCOT };
    int m, lag;
    for (m = 0; m < 3; m++) {
        quality[m] = peakQuality(outputs[m]);
        if (quality[m] > 10.0f) quality[m] = 10.0f;
        quality[m] += 0.1f;
    }
    sum = quality[0] + quality[1] + quality[2];
    for (m = 0; m < 3; m++) adaptiveWeights[m] = quality[m] / sum;
    for (lag = -MAX_DELAY; lag <= MAX_DELAY; lag++) {
        int i = indexForLag(lag);
        resultAdaptive[i] = adaptiveWeights[0] * resultGCC[i]
                          + adaptiveWeights[1] * resultPHAT[i]
                          + adaptiveWeights[2] * resultSCOT[i];
    }
}

/* Simple confidence-based fusion: if all three peak positions agree
   within 1 sample, combine them; otherwise use the conventional GCC.
   This is a conservative DSP heuristic, NOT a guaranteed improvement. */
int integerPeak(float output[]) {
    int lag, bestLag = 0;
    float bestValue = -1.0e30f;
    for (lag = -MAX_DELAY; lag <= MAX_DELAY; lag++) {
        float value = output[indexForLag(lag)];
        if (value > bestValue) {
            bestValue = value;
            bestLag = lag;
        }
    }
    return bestLag;
}

void confidenceGCCFusion(void) {
    int a = integerPeak(resultGCC);
    int b = integerPeak(resultPHAT);
    int c = integerPeak(resultSCOT);
    int lag;
    usedFallback = (abs(a - b) > 1 || abs(a - c) > 1 || abs(b - c) > 1);
    for (lag = -MAX_DELAY; lag <= MAX_DELAY; lag++) {
        int i = indexForLag(lag);
        if (usedFallback)
            resultConfidence[i] = resultGCC[i];
        else
            resultConfidence[i] = resultAdaptive[i];
    }
}

/* Find strongest positive correlation peak and refine via parabola. */
float estimateDelay(float output[]) {
    int lag, bestLag = 0;
    float bestValue = -1.0e30;
    for (lag = -MAX_DELAY; lag <= MAX_DELAY; lag++) {
        float value = output[indexForLag(lag)];
        if (value > bestValue) {
            bestValue = value;
            bestLag = lag;
        }
    }
    if (bestLag > -MAX_DELAY && bestLag < MAX_DELAY) {
        float left = output[indexForLag(bestLag - 1)];
        float center = output[indexForLag(bestLag)];
        float right = output[indexForLag(bestLag + 1)];
        float denominator = left - 2.0 * center + right;
        if (fabsf(denominator) > EPS) {
            float offset = 0.5 * (left - right) / denominator;
            if (offset > 0.5) offset = 0.5;
            if (offset < -0.5) offset = -0.5;
            return bestLag + offset;
        }
    }
    return bestLag;
}

void runAllMethods(int delay, float snrDB, float estimates[]) {
    calculateSpectra(delay, snrDB);
    gcc(resultGCC);
    gccPHAT(resultPHAT);
    gccSCOT(resultSCOT);
    normalize(resultGCC);
    normalize(resultPHAT);
    normalize(resultSCOT);
    multiGCCFusion();
    adaptiveGCCFusion();
    confidenceGCCFusion();
    estimates[0] = estimateDelay(resultGCC);
    estimates[1] = estimateDelay(resultPHAT);
    estimates[2] = estimateDelay(resultSCOT);
    estimates[3] = estimateDelay(resultFusion);
    estimates[4] = estimateDelay(resultAdaptive);
    estimates[5] = estimateDelay(resultConfidence);
}

int main(void) {
    const char *names[6] = {"GCC", "GCC-PHAT", "GCC-SCOT", "FIXED FUSION", "ADAPTIVE FUSION", "CONFIDENCE FUSION"};
    const int delays[3] = {4, 9, 15};
    const float snrs[3] = {20.0, 5.0, -5.0};
    float estimates[6];
    int i, s, d, trial;

    srand(1234); /* Same experiment can be repeated. */
    makeWindow();
    printf("MULTI-GCC PROJECT - SIMULATED SIGNALS\n");
    printf("Sampling rate = 8000 Hz | samples = %d\n", N);
    runAllMethods(9, 5.0, estimates);
    printf("\nSingle example: actual delay = 9 samples, SNR = 5 dB\n");
    for (i = 0; i < 6; i++)
        printf("%-11s estimated delay = %.3f samples\n", names[i], estimates[i]);

    printf("Confidence decision: %s\n", usedFallback ? "GCC fallback" : "adaptive fusion");
    printf("Adaptive weights (GCC, PHAT, SCOT): %.3f, %.3f, %.3f\n",
        adaptiveWeights[0], adaptiveWeights[1], adaptiveWeights[2]);
    printf("\nMean absolute error (samples) over %d trials x 3 delays:\n", TRIALS);
    printf("SNR      GCC      PHAT     SCOT      FIXED    ADAPTIVE  CONFIDENCE\n");
    fflush(stdout);
    for (s = 0; s < 3; s++) {
        float totalError[6] = {0, 0, 0, 0, 0, 0};
        for (d = 0; d < 3; d++) {
            for (trial = 0; trial < TRIALS; trial++) {
                runAllMethods(delays[d], snrs[s], estimates);
                for (i = 0; i < 6; i++)
                    totalError[i] += fabsf(estimates[i] - delays[d]);
            }
        }
        printf("%5.0f dB  %7.3f  %7.3f  %7.3f  %7.3f  %7.3f  %7.3f\n",
            snrs[s], totalError[0] / (3 * TRIALS),
            totalError[1] / (3 * TRIALS),
            totalError[2] / (3 * TRIALS),
            totalError[3] / (3 * TRIALS),
            totalError[4] / (3 * TRIALS),
            totalError[5] / (3 * TRIALS));
        fflush(stdout);
    }
    printf("\nAll tests completed.\n");
    fflush(stdout);
    return 0;
}
