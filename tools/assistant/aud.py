# SPDX-License-Identifier: GPL-3.0-only
import math, numpy as np
fs = 44100
def spec(x):
    m = x.mean(1)[int(.3 * fs):int(1.1 * fs)]; X = np.abs(np.fft.rfft(m * np.hanning(len(m)))); fr = np.fft.rfftfreq(len(m), 1 / fs)
    X = X[(fr > 40) & (fr < 12000)]; return X / (np.sqrt((X ** 2).sum()) + 1e-12)      # level-normalised
def aud(a, b):
    """how different two renders sound: relative spectral error in dB after level matching (-20 same, -10 subtle, -5 clear, 0 very different)"""
    A, B = spec(a), spec(b); return 10 * math.log10(((A - B) ** 2).sum() + 1e-9)
_edges = [50 * 2 ** (i / 3) for i in range(25)]      # third-octave bands 50 Hz .. ~12.7 kHz
def tob(x):
    m = x.mean(1)[int(.3 * fs):int(1.1 * fs)]; S = np.abs(np.fft.rfft(m * np.hanning(len(m)))) ** 2; fr = np.fft.rfftfreq(len(m), 1 / fs)
    b = np.array([S[(fr >= _edges[i]) & (fr < _edges[i + 1])].sum() for i in range(24)]) + 1e-18; return b / b.sum()
def ld(a, b):
    """loudness-weighted spectral difference in dB between two renders, level matched: RMS of the third-octave band differences over the bands within 40 dB of the peak (0.5 dB ~ nothing, 3 dB ~ clear)"""
    A, B = tob(a), tob(b); pk = max(A.max(), B.max()); w = np.sqrt(A * B) ** 0.5     # weight by loudness: a band counts by (its energy)^0.5 (partial excitation)
    d = 10 * np.log10(A / B); return float(math.sqrt((w * d * d).sum() / w.sum()))
