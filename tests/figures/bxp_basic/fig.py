# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].bxp([{'med': 5, 'q1': 3, 'q3': 7, 'whislo': 1, 'whishi': 10, 'cilo': 4, 'cihi': 6, 'mean': 5.5, 'fliers': [0, 12, 13], 'label': 'first'}, {'med': 4.5, 'q1': 3.5, 'q3': 6, 'whislo': 2, 'whishi': 8.5, 'cilo': 4.1, 'cihi': 4.9, 'mean': 4.75, 'fliers': []}])
axs[0, 1].bxp([{'med': 5, 'q1': 3, 'q3': 7, 'whislo': 1, 'whishi': 10, 'cilo': 4, 'cihi': 6, 'mean': 5.5, 'fliers': [0, 12, 13], 'label': 'first'}, {'med': 4.5, 'q1': 3.5, 'q3': 6, 'whislo': 2, 'whishi': 8.5, 'cilo': 4.1, 'cihi': 4.9, 'mean': 4.75, 'fliers': []}], shownotches=True, showmeans=True, meanline=True, patch_artist=True, positions=[1, 2.5], widths=[0.4, 0.8], capwidths=0.3, boxprops={'facecolor': 'C1', 'lw': 2, 'ls': '--'}, medianprops={'color': 'k', 'linewidth': 2}, whiskerprops={'ls': ':', 'c': 'C3'}, capprops={'color': 'C2'}, flierprops={'marker': 'x', 'mec': 'C4', 'ms': 8}, meanprops={'color': 'm', 'linestyle': '-.'})
axs[1, 0].bxp([{'med': 2, 'q1': 1, 'q3': 4, 'whislo': 0, 'whishi': 5}, {'med': 3, 'q1': 2, 'q3': 5, 'whislo': 1, 'whishi': 6, 'label': 2020}], orientation='horizontal', showfliers=False, showcaps=False, label=['a', 'b'])
axs[1, 0].legend()
axs[1, 1].bxp([{'med': 5, 'q1': 3, 'q3': 7, 'whislo': 1, 'whishi': 10, 'cilo': 4, 'cihi': 6, 'mean': 5.5, 'fliers': [0, 12, 13], 'label': 'first'}, {'med': 4.5, 'q1': 3.5, 'q3': 6, 'whislo': 2, 'whishi': 8.5, 'cilo': 4.1, 'cihi': 4.9, 'mean': 4.75, 'fliers': []}], [2, 4], showbox=False, showmeans=True, manage_ticks=False, zorder=4, meanprops={'marker': 'D', 'mfc': 'r'}, label='box')
axs[1, 1].legend()

if __name__ == "__main__":
    plt.show()
