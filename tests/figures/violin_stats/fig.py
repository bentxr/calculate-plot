# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].violin([{'coords': [0, 1, 2, 3, 4], 'vals': [0.1, 0.5, 1, 0.4, 0.05], 'mean': 2, 'median': 1.9, 'min': 0, 'max': 4}, {'coords': [1, 2, 3, 4.5], 'vals': [1, 3, 2, 1], 'mean': 2.5, 'median': 2.4, 'min': 1, 'max': 4.5, 'quantiles': [1.5, 3.5]}])
axs[0, 1].violin([{'coords': [0, 1, 2, 3, 4], 'vals': [0.1, 0.5, 1, 0.4, 0.05], 'mean': 2, 'median': 1.9, 'min': 0, 'max': 4}, {'coords': [1, 2, 3, 4.5], 'vals': [1, 3, 2, 1], 'mean': 2.5, 'median': 2.4, 'min': 1, 'max': 4.5, 'quantiles': [1.5, 3.5]}], [1, 3], showmeans=True, showmedians=True, widths=[0.5, 1.5], orientation='horizontal')
axs[1, 0].violin([{'coords': [0, 1, 2, 3, 4], 'vals': [0.1, 0.5, 1, 0.4, 0.05], 'mean': 2, 'median': 1.9, 'min': 0, 'max': 4}, {'coords': [1, 2, 3, 4.5], 'vals': [1, 3, 2, 1], 'mean': 2.5, 'median': 2.4, 'min': 1, 'max': 4.5, 'quantiles': [1.5, 3.5]}], side='low', facecolor=['C1', 'C2'], linecolor='k')
axs[1, 0].violin([{'coords': [0, 1, 2, 3, 4], 'vals': [0.1, 0.5, 1, 0.4, 0.05], 'mean': 2, 'median': 1.9, 'min': 0, 'max': 4}, {'coords': [1, 2, 3, 4.5], 'vals': [1, 3, 2, 1], 'mean': 2.5, 'median': 2.4, 'min': 1, 'max': 4.5, 'quantiles': [1.5, 3.5]}], side='high', showextrema=False, showmedians=True)
axs[1, 1].violin([{'coords': [0, 1, 2, 3, 4], 'vals': [0.1, 0.5, 1, 0.4, 0.05], 'mean': 2, 'median': 1.9, 'min': 0, 'max': 4}, {'coords': [1, 2, 3, 4.5], 'vals': [1, 3, 2, 1], 'mean': 2.5, 'median': 2.4, 'min': 1, 'max': 4.5, 'quantiles': [1.5, 3.5]}], facecolor='C3')

if __name__ == "__main__":
    plt.show()
