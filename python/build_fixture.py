"""Create deterministic numerical reference fixture for CCS model and full signal path."""
from pathlib import Path
import numpy as np
N, FFT_N, F = 64, 128, 4
LAGS = 47
EPS = 1e-7
rng = np.random.default_rng(20261030)
ref_delay = 9
ref_snr = 5
noise_x,noise_y=[],[]
for k in range(F):
    xc = rng.normal(size=N)
    yc = np.zeros(N)
    yc[ref_delay:] = xc[:-ref_delay]
    # Model a small shared echo to stress spectral weighting.
    echo_lag,echo_gain=6,0.25
    xx=np.zeros(N); yy=np.zeros(N)
    xx[echo_lag:]=xc[:-echo_lag]; yy[echo_lag:]=yc[:-echo_lag]
    xc += echo_gain*xx; yc += echo_gain*yy
    noise_sd = np.sqrt(max(np.mean(xc**2),EPS)/(10**(ref_snr/10)))
    noise_x.append(xc+noise_sd*rng.normal(size=N))
    noise_y.append(yc+noise_sd*rng.normal(size=N))
noise_x=np.array(noise_x,dtype=np.float32)
noise_y=np.array(noise_y,dtype=np.float32)
window=np.hamming(N)
g11=np.zeros(FFT_N,dtype=np.float64); g22=np.zeros(FFT_N,dtype=np.float64); g12=np.zeros(FFT_N,dtype=np.complex128)
for x,y in zip(noise_x,noise_y):
    X=np.fft.fft((x.astype(np.float64)-np.mean(x))*window,n=FFT_N)
    Y=np.fft.fft((y.astype(np.float64)-np.mean(y))*window,n=FFT_N)
    g11+=np.abs(X)**2; g22+=np.abs(Y)**2; g12+=X*np.conj(Y)
g11/=F; g22/=F;g12/=F
mag=np.abs(g12); coher=mag/(np.sqrt(g11*g22)+EPS)
weights=[1/(g11+EPS),1/(np.sqrt(g11*g22)+EPS),1/(np.power(g11*g22+EPS,0.75)),1/(mag+EPS),1/np.power(mag+EPS,0.55), coher**2/(mag*(1-coher**2)+EPS)]
indices=(-np.arange(-23,24))%FFT_N
features=np.array([np.fft.ifft(w*g12).real[indices] for w in weights],dtype=np.float64)
features/=np.maximum(np.max(np.abs(features),axis=1,keepdims=True),EPS)
features=features.astype(np.float32)
# CNN reference first from saved test input and expected scores.
folder=Path(__file__).parent
saved=folder
test_input=np.loadtxt(saved/'verify_input.csv',delimiter=',',dtype=np.float32)
test_scores=np.loadtxt(saved/'verify_logits.csv',delimiter=',',dtype=np.float32)
def arow(v):
    vals=[]
    for i in v:
        s=f'{float(i):.9g}'
        if '.' not in s and 'e' not in s: s+='.0'
        vals.append(s+'f')
    return '{'+', '.join(vals)+'}'
def arows(a):
    return '{\n'+',\n'.join('  '+arow(row) for row in a)+'\n}'
with (folder/'verify_input.h').open('w') as f:
    f.write('#ifndef VERIFY_INPUT_H\n#define VERIFY_INPUT_H\n')
    f.write('static const float reference_input[6][47] = '+arows(test_input)+';\n')
    f.write('static const float reference_logits[47] = '+arow(test_scores)+';\n#endif\n')
with (folder/'dsp_signal_fixture.h').open('w') as f:
    f.write('#ifndef DSP_SIGNAL_FIXTURE_H\n#define DSP_SIGNAL_FIXTURE_H\n')
    f.write('static const float fixture_signal1[4][64] = '+arows(noise_x)+';\n')
    f.write('static const float fixture_signal2[4][64] = '+arows(noise_y)+';\n')
    f.write('static const float fixture_features[6][47] = '+arows(features)+';\n')
    f.write('static const int fixture_true_delay = 9;\n#endif\n')
print('Wrote deterministic fixtures', folder)
