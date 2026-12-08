/* TMS320C6748 / CCS - CNN forward pass. Input is six GCC correlations,
   ordered: Roth, SCOT, Improved SCOT, PHAT, Param PHAT, ML.
   Each row has normalized values for delays -23,...,+23.
   Include output/cnn_weights.h from the actual Python training run.
*/
#include "cnn_weights.h"

/* Returns estimated integer delay in samples. */
int cnn_predict_delay(const float features[6][47], float scores[47])
{
    float hidden[8][47];
    int f,c,t,k,best=0;
    for(f=0;f<8;f++) {
        for(t=0;t<47;t++) {
            float z=cnn_conv_b[f];
            for(c=0;c<6;c++) {
                for(k=0;k<3;k++) {
                    int lag=t+k-1;
                    if(lag>=0 && lag<47)
                        z+=features[c][lag]*cnn_conv_w[f][c][k];
                }
            }
            hidden[f][t]=(z>0.0f)?z:0.0f;
        }
    }
    for(t=0;t<47;t++) {
        float z=cnn_head_b;
        for(f=0;f<8;f++)z+=hidden[f][t]*cnn_head_w[f];
        scores[t]=z;
        if(t==0 || z>scores[best])best=t;
    }
    return best-23;
}
