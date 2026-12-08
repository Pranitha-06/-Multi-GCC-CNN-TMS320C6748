/* Tiny initial CCS project: verifies CNN weights and C forward pass
 * using EXACT reference features and logits from training ZIP.
 * Compile WITH cnn_inference.c; do not compile main_ccs_end_to_end.c here.
 */
#include <stdio.h>
#include <math.h>
#include "verify_input.h"
int cnn_predict_delay(const float features[6][47], float scores[47]);
int main(void) {
    float scores[47]; float largest=0.0f;
    int i,delay=cnn_predict_delay(reference_input,scores);
    for (i=0;i<47;i++) {
        float d=fabsf(scores[i]-reference_logits[i]);
        if(d>largest) largest=d;
    }
    printf("CNN CHECK predicted delay: %d samples\n",delay);
    printf("Maximum score difference: %.9g\n",largest);
    printf("CNN CHECK: %s\n",largest<0.001f ? "PASS" : "FAIL");
    return largest<0.001f ? 0 : 1;
}
